#include "dr2d.h"
#include <math.h>
#include <stddef.h>

static double radians(double deg) {return deg * DR_PI/180.0;}
static double wrap(double rad) {
    double w=fmod(rad+DR_PI,2.0*DR_PI);
    if(w<0)w+=2.0*DR_PI;
    return w-DR_PI;
}
static bool positive(double v){return isfinite(v)&&v>0;}
static bool nonnegative(double v){return isfinite(v)&&v>=0;}
static bool sign_ok(int s){return s==1||s==-1;}
DrConfig dr_config_defaults(void) {
    return (DrConfig){
        .meters_per_count=0,.bias_dps=NAN,.heading0_deg=NAN,
        .gyro_sign=1,.wheel_sign=1,.quadrature=false,.calibration_confirmed=false,
        .max_speed_mps=3,.max_dt_ms=150,.fresh_ms=2500,.apply_age_ms=250,
        .gps_nominal_m=3,.wheel_frac=.02,.yaw0_unc_deg=2,.bias_unc_dps=.2
    };
}
bool dr_init(DrState *s,const DrConfig *c) {
    if(!s||!c||!positive(c->meters_per_count)||!isfinite(c->bias_dps)||
       fabs(c->bias_dps)>250||!isfinite(c->heading0_deg)||fabs(c->heading0_deg)>360||
       !sign_ok(c->gyro_sign)||!sign_ok(c->wheel_sign)||(!c->quadrature&&c->wheel_sign!=1)||
       c->meters_per_count>10||!positive(c->max_speed_mps)||c->max_speed_mps>100||!c->max_dt_ms||c->max_dt_ms>10000||
       !c->fresh_ms||c->fresh_ms>60000||c->apply_age_ms>c->fresh_ms||
       !nonnegative(c->gps_nominal_m)||c->gps_nominal_m>10000||!nonnegative(c->wheel_frac)||c->wheel_frac>1||
       !nonnegative(c->yaw0_unc_deg)||c->yaw0_unc_deg>180||!nonnegative(c->bias_unc_dps)||
       c->bias_unc_dps>250) return false;
    *s=(DrState){.cfg=*c,.mode=DR_WAIT_FIX,.yaw=wrap(radians(c->heading0_deg)),
                 .yaw_unc_deg=c->yaw0_unc_deg,.heading_ok=true};
    return true;
}
static bool coord_ok(const DrInput *in){
    return in->lat_e7>=-850000000&&in->lat_e7<=850000000&&
           in->lon_e7>=-1800000000&&in->lon_e7<=1800000000;
}
static bool local_xy(const DrState *s,const DrInput *in,double *x,double *y){
    if(!coord_ok(in))return false;
    double dl=in->lon_e7*1e-7-s->lon0_deg;
    if(dl>180)dl-=360;
    if(dl< -180)dl+=360;
    const double radius=6371000.0;
    *x=radius*s->cos_lat0*radians(dl);
    *y=radius*radians(in->lat_e7*1e-7-s->lat0_deg);
    /* Local model intended for <=10 km, not global navigation. */
    return hypot(*x,*y)<=10000.0;
}
static bool imu_valid(const DrInput *i) {
    return i->imu_ok && i->gz_mdps>=-250138 && i->gz_mdps<=250138;
}
bool dr_step(DrState *s,const DrInput *in,DrOutput *out) {
    if(!s||!in||!out||!positive(s->cfg.meters_per_count))return false;
    uint32_t dt=0,seq_delta=0;
    if(s->have_input){
        dt=in->t_ms-s->prev.t_ms;seq_delta=in->seq-s->prev.seq;
        /* modulo subtraction supports wrap of t_ms and seq, but refuses reset/backward data. */
        if(!dt||dt>INT32_MAX||!seq_delta||seq_delta>INT32_MAX)return false;
    }
    *out=(DrOutput){0};
    const DrConfig *c=&s->cfg;
    out->dt_s=dt*.001;
    if(!c->calibration_confirmed)out->flags|=DR_F_UNCALIBRATED;
    if(!c->quadrature)out->flags|=DR_F_FWD_ONLY;
    bool good_coord=coord_ok(in);
    out->gps_fresh=in->gps_valid&&in->gps_age_ms!=DR_GPS_AGE_UNKNOWN&&
                   in->gps_age_ms<=c->fresh_ms&&good_coord;
    if(!in->gps_valid)out->flags|=DR_F_NO_FIX;
    else if(!good_coord)out->flags|=DR_F_GPS_REJECT;
    if((in->gps_age_ms!=DR_GPS_AGE_UNKNOWN&&in->gps_age_ms>c->fresh_ms)||
       (in->gps_valid&&in->gps_age_ms==DR_GPS_AGE_UNKNOWN))out->flags|=DR_F_GPS_STALE;
    if(in->mask)out->flags|=DR_F_MASKED;

    uint32_t fix_tick=in->t_ms-in->gps_age_ms;
    /* Track fix identity by MCU arrival timestamp, *also while masked*.
       Never interpret repeated 20 Hz rows as 20 independent GPS fixes. */
    bool projectable=false;
    if(out->gps_fresh){
        if(!s->have_seen_fix ||
           ((uint32_t)(fix_tick-s->last_seen_fix)>0u &&
            (uint32_t)(fix_tick-s->last_seen_fix)<=INT32_MAX)){
            out->gps_new=true;s->last_seen_fix=fix_tick;s->have_seen_fix=true;
        }
        projectable=!s->positioned||local_xy(s,in,&out->gps_x_m,&out->gps_y_m);
        out->gps_xy_known=s->positioned&&projectable;
        if(!projectable)out->flags|=DR_F_GPS_REJECT;
    }
    bool eligible=out->gps_fresh&&!in->mask&&projectable;
    /* On leaving a mask, do not accept a fix that predates the last masked sample,
       even if it first became visible on this row. The next new applicable fix
       may be accepted on the unmask row if its arrival was in the intervening interval. */
    if(in->mask)s->wait_new=true;
    bool after_mask_ok=!(s->have_input&&s->prev.mask)||
        (fix_tick-s->prev.t_ms<=INT32_MAX&&fix_tick!=s->prev.t_ms);
    bool accept=eligible&&out->gps_new&&in->gps_age_ms<=c->apply_age_ms&&
                after_mask_ok;
    if(s->wait_new&&!accept)out->flags|=DR_F_WAIT_NEW_GPS;

    bool timing_ok=!s->have_input||(dt<=c->max_dt_ms&&seq_delta==1u);
    bool gyro_ok=imu_valid(in) && (!s->have_input||imu_valid(&s->prev));
    if(!timing_ok)out->flags|=DR_F_TIME_GAP;
    if(!imu_valid(in)||(s->have_input&&!imu_valid(&s->prev)))out->flags|=DR_F_IMU_BAD;
    if(s->have_input){
        int64_t counts=(int64_t)in->enc_count-s->prev.enc_count;
        bool not_saturated=in->enc_count!=INT32_MIN&&in->enc_count!=INT32_MAX&&
                          s->prev.enc_count!=INT32_MIN&&s->prev.enc_count!=INT32_MAX;
        double ds=(double)counts*c->meters_per_count*c->wheel_sign;
        /* One-count quantization allowance prevents benign low-speed quantization
           from looking like an impossible speed. */
        out->wheel_delta_ok=not_saturated&&(c->quadrature||counts>=0)&&isfinite(ds)&&
            fabs(ds)<=c->max_speed_mps*out->dt_s+c->meters_per_count;
        if(out->wheel_delta_ok)out->ds_m=ds;
        else out->flags|=DR_F_WHEEL_BAD;
        if(s->positioned){
            if(!timing_ok||!gyro_ok)s->heading_ok=false;
            if(timing_ok&&gyro_ok&&s->heading_ok){
                /* Trapezoidal gyro, corrected bias in raw-axis coordinates, midpoint yaw. */
                double gz=((double)in->gz_mdps+s->prev.gz_mdps)*.0005-c->bias_dps;
                double turn=radians(c->gyro_sign*gz)*out->dt_s;
                if(out->wheel_delta_ok){
                    s->x+=out->ds_m*cos(s->yaw+turn/2.0);
                    s->y+=out->ds_m*sin(s->yaw+turn/2.0);
                    out->propagated=true;
                    /* Heuristic additive budget, not covariance or coverage bound. */
                    double unc=s->yaw_unc_deg+c->bias_unc_dps*out->dt_s;
                    double a=fmin(unc,90.0);
                    s->uncertainty+=fabs(out->ds_m)*(c->wheel_frac+sin(radians(a)));
                }else s->chain_ok=false;
                s->yaw=wrap(s->yaw+turn);
                s->yaw_unc_deg=fmin(180.0,s->yaw_unc_deg+c->bias_unc_dps*out->dt_s);
            }else s->chain_ok=false;
        }
    }

    if(!s->positioned){
        if(accept){
            /* Heading is assumed known NOW, not when file began. */
            s->lat0_deg=in->lat_e7*1e-7;s->lon0_deg=in->lon_e7*1e-7;
            s->cos_lat0=cos(radians(s->lat0_deg));
            s->x=s->y=0;s->positioned=true;s->heading_ok=true;s->chain_ok=true;
            s->yaw=wrap(radians(c->heading0_deg));s->yaw_unc_deg=c->yaw0_unc_deg;
            s->mode=DR_GPS_TRACK;
            s->uncertainty=c->gps_nominal_m;
            s->anchor_tick=in->t_ms;s->last_used_fix=fix_tick;s->have_used_fix=true;
            s->wait_new=false;out->gps_used=true;out->gps_xy_known=true;out->gps_x_m=out->gps_y_m=0;
        }
    }else{
        bool anchor_recent=s->have_used_fix&&in->t_ms-s->last_used_fix<=c->fresh_ms;
        bool usable_stream=eligible&&!s->wait_new&&anchor_recent;
        if(!accept&&!usable_stream&&s->mode!=DR_OUTAGE){
            s->mode=DR_OUTAGE;s->outage_start=in->t_ms;s->wait_new=true;
        }
        if(accept){
            if(s->mode==DR_OUTAGE){
                out->recovery=true;out->pre_x_m=s->x;out->pre_y_m=s->y;
                out->pre_chain_ok=s->chain_ok&&s->heading_ok;
                out->pre_uncertainty_known=out->pre_chain_ok;
                out->pre_uncertainty_m=s->uncertainty;
                out->recovery_innovation_m=hypot(out->gps_x_m-s->x,out->gps_y_m-s->y);
                out->outage_ms=in->t_ms-s->outage_start;
                out->since_anchor_ms=in->t_ms-s->anchor_tick;
                s->mode=DR_RECOVERY;
            }else s->mode=DR_GPS_TRACK;
            /* Order matters: propagate to sample, save BEFORE correction, then snap once. */
            s->x=out->gps_x_m;s->y=out->gps_y_m;
            s->chain_ok=true;s->uncertainty=c->gps_nominal_m;
            s->last_used_fix=fix_tick;s->anchor_tick=in->t_ms;s->have_used_fix=true;
            s->wait_new=false;out->gps_used=true;
        }else if(s->mode==DR_RECOVERY)s->mode=DR_GPS_TRACK;
    }
    if(!s->wait_new)out->flags&=~DR_F_WAIT_NEW_GPS;
    if(s->positioned&&!s->heading_ok)out->flags|=DR_F_HEADING_LOST;
    if(s->positioned&&!s->chain_ok)out->flags|=DR_F_PATH_LOST;
    out->mode=s->mode;out->positioned=s->positioned;out->heading_ok=s->positioned&&s->heading_ok;
    out->chain_ok=s->positioned&&s->chain_ok&&s->heading_ok;
    out->x_m=s->x;out->y_m=s->y;out->yaw_rad=s->yaw;out->yaw_unc_deg=s->yaw_unc_deg;
    out->uncertainty_known=s->positioned&&(out->gps_used||out->chain_ok);
    if(out->uncertainty_known)out->uncertainty_m=s->uncertainty;
    out->quality=!s->positioned?DR_NO_POSITION:out->gps_used?DR_GPS_ANCHOR:
        out->chain_ok&&c->calibration_confirmed?DR_HEURISTIC:DR_DEGRADED;
    s->prev=*in;s->have_input=true;
    return true;
}
const char *dr_mode_name(DrMode m){switch(m){case DR_WAIT_FIX:return "WAIT_FIX";case DR_GPS_TRACK:return "GPS_TRACK";case DR_OUTAGE:return "OUTAGE";case DR_RECOVERY:return "RECOVERY";}return "?";}
const char *dr_quality_name(DrQuality q){switch(q){case DR_NO_POSITION:return "NO_POSITION";case DR_GPS_ANCHOR:return "GPS_ANCHOR";case DR_HEURISTIC:return "DR_HEURISTIC";case DR_DEGRADED:return "DEGRADED";}return "?";}
