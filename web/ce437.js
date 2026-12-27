/* Theme UI and preference are presentation-only; never modify telemetry state. */
(() => {
'use strict';
const root=document.documentElement, toggle=document.getElementById('themeToggle'), state=document.getElementById('themeState'), media=matchMedia('(prefers-color-scheme: dark)'), key='ce437.theme';
function stored(){try{const v=localStorage.getItem(key);return v==='light'||v==='dark'?v:null;}catch(_){return null;}}
let choice=stored();
function apply(){
 const theme=choice||(media.matches?'dark':'light');
 root.dataset.theme=theme;
 document.querySelector('meta[name="theme-color"]')?.setAttribute('content',theme==='dark'?'#101915':'#F2F3EE');
 if(toggle){toggle.setAttribute('aria-pressed',String(theme==='dark'));toggle.hidden=false;}
 if(state)state.textContent=theme==='dark'?'Bật':'Tắt';
 document.dispatchEvent(new Event('ce437:themechange'));
}
toggle?.addEventListener('click',()=>{
 choice=root.dataset.theme==='dark'?'light':'dark';
 try{localStorage.setItem(key,choice);}catch(_){}
 apply();
});
media.addEventListener('change',()=>{if(!choice)apply();});
window.addEventListener('storage',e=>{if(e.key===key||e.key===null){choice=stored();apply();}});
apply();
})();
/* CE437 / 2026. Read-only observer; replay is local synthetic data. */
(() => {
'use strict';
const by=id=>document.getElementById(id), chart=by('surveyCanvas');
if(!chart)return;
const g=chart.getContext('2d'), now=()=>performance.now(), finite=Number.isFinite;
const TOPIC='greenyb/ce437/23521100/telemetry', URL='wss://broker.hivemq.com:8884/mqtt';
const modes=['WAIT_FIX','GPS_TRACK','OUTAGE','RECOVERY'];
const set=(id,v)=>{const n=by(id);if(n)n.textContent=v;};
const f=(n,d=0)=>finite(n)?n.toFixed(d):'--';
let p=null,pending=null,kind='OFFLINE',last=-Infinity,paused=false,route=[],events=[],lastMode='',prevT=null,prevBranch=null,replay=null,done=false,dirty=true,ann='',status='Đang chờ kết nối MQTT.',broker=null,delay=2000,retryTimer=0,leaving=false,connected=false,hiddenAt=0;
function log(title,detail,t){
events.unshift({title,detail,t});events=events.slice(0,8);
const list=by('signalEvents');if(!list)return;
list.replaceChildren(...events.map(e=>{const li=document.createElement('li'),time=document.createElement('time'),sp=document.createElement('span'),b=document.createElement('strong'),s=document.createElement('small');time.textContent=finite(e.t)?f(e.t/1000,2)+' s':'--';b.textContent=e.title;s.textContent=e.detail;sp.append(b,s);li.append(time,sp);return li;}));
}
function clear(keep=false){route=[];lastMode='';prevT=null;prevBranch=null;dirty=true;if(!keep){events=[];by('signalEvents')?.replaceChildren();}}
const bounds={t_ms:[0,4294967295],seq:[0,255],x_mm:[-2147483648,2147483647],y_mm:[-2147483648,2147483647],yaw_mrad:[-32768,32767],speed_mm_s:[-32768,32767],enc_count:[-2147483648,2147483647],gps_age_ms:[0,4294967295],unc_cm:[0,1e8],flags:[0,255]};
function decode(data){
let raw;try{const s=typeof data==='string'?data:new TextDecoder().decode(data);if(s.length>16384)return null;raw=JSON.parse(s);}catch(e){return null;}
if(!raw||Array.isArray(raw)||typeof raw!=='object'||raw.schema!=='ce437.m3.v1'||raw.src!=='esp32')return null;
const out=Object.create(null);
for(const [k,[a,b]] of Object.entries(bounds)){const v=raw[k];if(v==null)continue;if(!finite(v)||v<a||v>b||(k!=='unc_cm'&&!Number.isInteger(v)))return null;out[k]=v;}
for(const k of ['gps_fix','can_ok','wheel_valid']){if(raw[k]==null)continue;if(typeof raw[k]!=='boolean')return null;out[k]=raw[k];}
if(raw.mode!=null){if(!modes.includes(raw.mode))return null;out.mode=raw.mode;}
if(raw.branch!=null){if(!['Hall','hall','noHall'].includes(raw.branch))return null;out.branch=raw.branch==='hall'?'Hall':raw.branch;}
// M3 always sends this envelope, even when the CAN peer is absent.
if(!out.branch||!Number.isInteger(out.t_ms)||!Number.isInteger(out.seq)||
   typeof out.can_ok!=='boolean'||typeof out.wheel_valid!=='boolean')return null;
if(out.mode&&!Number.isInteger(out.flags))return null;
if(out.can_ok&&!Number.isInteger(out.flags))return null;
return out;
}
const explanation=['Chờ fix hợp lệ; chưa xác lập vị trí.','GPS neo vị trí.','GPS gián đoạn; tích phân xung và gyro.','GPS trở lại; hiệu chỉnh vị trí.'];
// Live nav_flags are nullable: zero is a fresh byte, null/absent is not.
function navBits(v,mask){return Number.isInteger(v?.flags)&&(v.flags&mask)===mask;}
function positioned(v){return modes.includes(v?.mode)&&v.mode!=='WAIT_FIX'&&v.can_ok===true&&
 (kind==='DEMO'||navBits(v,1))&&finite(v.x_mm)&&finite(v.y_mm);}
function gpsReading(v){
 if(typeof v?.gps_fix!=='boolean')return '--';
 if(kind!=='DEMO'&&(!Number.isInteger(v.flags)||v.gps_fix!==navBits(v,4)))return '--';
 // Raw-fix=false does not establish that the receiver previously had a fix.
 return (v.gps_fix?'FIX':'NO FIX')+' · '+(finite(v.gps_age_ms)?f(v.gps_age_ms/1000,1)+' s':'--');
}
function receive(v){
pending=v;if(paused)return;
if((prevBranch&&v.branch&&prevBranch!==v.branch)||(finite(prevT)&&finite(v.t_ms)&&v.t_ms<prevT)){clear(true);log('Đồng bộ lại','Mốc thời gian hoặc nguồn đổi.',v.t_ms);}
if(v.branch)prevBranch=v.branch;if(finite(v.t_ms))prevT=v.t_ms;p=v;
if(v.mode&&v.mode!==lastMode){log(v.mode,explanation[modes.indexOf(v.mode)],v.t_ms);lastMode=v.mode;}
if(positioned(v)){route.push({x:v.x_mm/1000,y:v.y_mm/1000,m:v.mode||''});}
else if(route.length&&route[route.length-1]!==null)route.push(null);
if(route.length>2000)route.shift();dirty=true;
}
function offline(reason){status=reason;if(kind==='LIVE'){kind='OFFLINE';p=pending=null;paused=false;clear(true);log('OFFLINE',reason);}}
function renderUI(){
if(kind==='LIVE'&&now()-last>5000)offline('Quá 5 giây chưa nhận gói hợp lệ.');
const v=kind==='OFFLINE'?null:p, label=by('connectionLabel');
if(label){label.textContent=kind;label.dataset.state=kind.toLowerCase();}
set('packetAge',kind==='LIVE'?f((now()-last)/1000,1)+' s trước':kind==='DEMO'?(done?'Phát lại đã xong':'Bản ghi synthetic'):'Chưa nhận gói mới');
set('sampleClock',finite(v?.t_ms)?'t '+f(v.t_ms/1000,2)+' s':'t --');
set('signalStatus',kind==='DEMO'?'DEMO / REPLAY — không phải số đo thực địa.':status);
set('trackState',paused?'Đang tạm dừng':done&&kind==='DEMO'?'Replay hoàn tất':kind==='LIVE'?'Đang nhận telemetry':kind==='DEMO'?'Đang phát lại':'Chờ tín hiệu mới');
if(by('replayWarning'))by('replayWarning').hidden=kind!=='DEMO';
if(by('runReplay')){by('runReplay').textContent=kind==='DEMO'?(done?'Phát lại demo':'Dừng demo'):'Chạy demo';by('runReplay').disabled=kind==='LIVE';}
if(by('freezeView')){by('freezeView').textContent=paused?'Tiếp tục':'Tạm dừng';by('freezeView').setAttribute('aria-pressed',String(paused));}
set('feedSource',kind==='LIVE'?'MQTT · public':kind==='DEMO'?'REPLAY · tổng hợp':'Chưa có gói');
set('modeInterpret',v?.mode?explanation[modes.indexOf(v.mode)]:'Số liệu để trống khi chưa có mẫu hợp lệ.');
set('readingMode',v?.mode||'--');set('readingSpeed',finite(v?.speed_mm_s)&&v?.wheel_valid===true?f(v.speed_mm_s/10,1)+' cm/s':'--');set('readingYaw',finite(v?.yaw_mrad)&&modes.includes(v?.mode)&&(kind==='DEMO'||navBits(v,2))?f(v.yaw_mrad*180/(Math.PI*1000),1)+'°':'--');
const xy=positioned(v)?f(v.x_mm/1000,2)+', '+f(v.y_mm/1000,2)+' m':'--';
set('readingXY',xy);set('readingGPS',gpsReading(v));set('readingCAN',typeof v?.can_ok==='boolean'?(v.can_ok?'OK':'STALE'):'--');
set('readingCount',v?.wheel_valid===true?f(v.enc_count)+' / '+f(v.seq):'--');set('readingUncertainty',finite(v?.unc_cm)?f(v.unc_cm,1)+' cm':'--');set('readingInput',v?.branch==='noHall'?'PWM NoHall':v?.branch==='Hall'?'Hall':'--');
const count=route.filter(Boolean).length;set('recordCount',count+' điểm');if(by('chartEmpty'))by('chartEmpty').hidden=count>0;
set('chartEmptyTitle',kind==='DEMO'?'Chờ fix mô phỏng':kind==='LIVE'?'Chưa xác lập vị trí':'Chưa có quỹ đạo');set('chartEmptyHint',kind==='DEMO'?'Kịch bản đang chạy.':kind==='LIVE'?'Chờ vị trí hợp lệ từ ECU.':'Chạy demo hoặc bật ECU ESP32.');
set('canvasDescription',kind+' | '+count+' điểm | x/y '+xy+' | mode '+(v?.mode||'--')+'.');
const next=kind+' · '+(v?.mode||'chưa có mode');if(next!==ann){set('screenAnnouncement',next);ann=next;}
}
function start(){if(kind==='LIVE')return;const n=Number(by('gapSelect')?.value);kind='DEMO';paused=done=false;p=pending=null;replay={gap:[5,10,20].includes(n)?n:5,start:now(),i:0,stop:0};clear();log('DEMO','Bản ghi synthetic minh họa, không phải đo phần cứng.',0);renderUI();}
function stop(){replay=null;done=false;kind='OFFLINE';p=pending=null;paused=false;clear();log('OFFLINE','Đã dừng phát lại; chờ gói mới.');renderUI();}
function elapsed(i,d){return i<=40?i*50:i<=140?2000+Math.round((i-40)*d*10):2000+d*1000+(i-140)*50;}
function sample(i,d){const t=elapsed(i,d),r=2000+d*1000,m=t<500?'WAIT_FIX':i<40?'GPS_TRACK':i<140?'OUTAGE':i===140?'RECOVERY':'GPS_TRACK';return{branch:'noHall',mode:m,t_ms:t,seq:i&255,enc_count:Math.round(Math.max(0,t-500)/25),speed_mm_s:t<500?0:1000,x_mm:t<500?undefined:Math.round((t<r?t/1000:r/1000+.4945)*1000),y_mm:t<500?undefined:Math.round((t<r?.12*t/r:.12+(t-r)/1000)*1000),yaw_mrad:t<r?0:1571,gps_fix:t>=500&&m!=='OUTAGE',gps_age_ms:t<500?undefined:m==='OUTAGE'?t-2000:0,can_ok:true,wheel_valid:true,unc_cm:m==='OUTAGE'?20+(t-2000)*.007:20,flags:0};}
by('runReplay')?.addEventListener('click',()=>kind==='DEMO'&&!done?stop():start());
by('freezeView')?.addEventListener('click',()=>{paused=!paused;if(replay&&!done){if(paused)replay.stop=now();else if(replay.stop){replay.start+=now()-replay.stop;replay.stop=0;}}if(!paused&&kind==='LIVE'&&pending){if(route.length&&route[route.length-1]!==null)route.push(null);receive(pending);}renderUI();});
by('clearTrace')?.addEventListener('click',()=>{clear();if(p&&!paused)receive(p);renderUI();});
function packet(topic,data,info){if(topic!==TOPIC||info?.retain)return;const v=decode(data);if(!v)return;if(kind!=='LIVE'){kind='LIVE';paused=false;replay=null;done=false;clear();log('LIVE','Gói MQTT mới; topic public, nguồn chưa xác thực.',v.t_ms);}last=now();status='Đã nhận MQTT; topic công khai, nguồn chưa xác thực.';receive(v);renderUI();}
function retry(){if(leaving||retryTimer||!broker||typeof broker.reconnect!=='function')return;retryTimer=setTimeout(()=>{retryTimer=0;if(leaving)return;status='Đang kết nối lại…';renderUI();try{broker.reconnect();}catch(e){retry();}},delay);delay=Math.min(delay*2,30000);}
function connect(){if(leaving||broker)return;if(typeof window.mqtt?.connect!=='function'){status='Đang chờ MQTT.js; demo vẫn dùng được.';renderUI();return;}
try{broker=window.mqtt.connect(URL,{protocolVersion:5,clean:true,keepalive:25,reconnectPeriod:0,connectTimeout:7500,clientId:'ce437-atlas-'+Math.random().toString(36).slice(2,14)});
const b=broker;b.on('connect',()=>{if(b!==broker)return;connected=true;delay=2000;status='Đã kết nối broker — chờ gói mới.';b.subscribe(TOPIC,{qos:0,rh:2},err=>{if(err&&b===broker){status='Không đăng ký được topic; demo vẫn dùng được.';renderUI();}});renderUI();});
b.on('message',(topic,data,info)=>{if(b===broker)packet(topic,data,info);});
b.on('error',()=>{if(b===broker){status='Lỗi MQTT; demo vẫn dùng được.';renderUI();}});
b.on('close',()=>{if(b===broker){offline('Broker đã ngắt kết nối.');renderUI();retry();}});
}catch(e){status='Không mở được MQTT. Có thể phát replay.';renderUI();}}
by('mqtt-script')?.addEventListener('load',connect);by('mqtt-script')?.addEventListener('error',()=>{status='Không tải được MQTT.js; demo ngoại tuyến vẫn dùng được.';renderUI();});
setTimeout(()=>{if(!connected&&kind==='OFFLINE'){status='Chưa kết nối trong 8 giây; demo vẫn dùng được.';renderUI();}},8000);
window.addEventListener('pagehide',()=>{leaving=true;clearTimeout(retryTimer);retryTimer=0;offline('Đã rời trang.');const b=broker;broker=null;b?.end(true);});
window.addEventListener('pageshow',e=>{if(e.persisted){leaving=false;connected=false;connect();}});
function nice(v){const a=10**Math.floor(Math.log10(Math.max(.001,v)));return [1,2,5,10].map(x=>x*a).find(x=>x>=v)||a*10;}
function label(v){return Math.abs(v)<1e-8?'0':Math.abs(v)>=1e4?v.toExponential(0):String(Number(v.toFixed(3)));}
const reducedMotion=matchMedia('(prefers-reduced-motion: reduce)');
let beam=null,drawRequest=0,chartFocused=false;
function paintSoon(){dirty=true;if(!drawRequest){drawRequest=requestAnimationFrame(()=>{drawRequest=0;if(dirty)draw();});}}
chart.addEventListener('pointermove',e=>{
 if(e.pointerType==='touch'||reducedMotion.matches)return;
 const r=chart.getBoundingClientRect();
 beam={x:e.clientX-r.left,y:e.clientY-r.top};paintSoon();
});
for(const event of ['pointerleave','pointercancel'])chart.addEventListener(event,()=>{beam=null;paintSoon();});
chart.addEventListener('focus',()=>{chartFocused=true;paintSoon();});
chart.addEventListener('blur',()=>{chartFocused=false;paintSoon();});
reducedMotion.addEventListener('change',()=>{beam=null;paintSoon();});
document.fonts?.ready.then(paintSoon);
function draw(){
if(!g||document.hidden)return;const w=chart.clientWidth,h=chart.clientHeight;if(w<1||h<1)return;const d=Math.min(3,window.devicePixelRatio||1);
if(chart.width!==Math.round(w*d)||chart.height!==Math.round(h*d)){chart.width=Math.round(w*d);chart.height=Math.round(h*d);}
const css=getComputedStyle(chart), clr=name=>css.getPropertyValue('--'+name).trim();
g.setTransform(d,0,0,d,0,0);g.fillStyle=clr('white');g.fillRect(0,0,w,h);
const L=w<450?46:58,R=20,T=30,B=35,W=Math.max(1,w-L-R),H=Math.max(1,h-T-B);
const ps=route.filter(Boolean);let a=ps.length?0:-5,b=ps.length?1:5,c=ps.length?0:-3,e=ps.length?1:3;
for(const q of ps){a=Math.min(a,q.x);b=Math.max(b,q.x);c=Math.min(c,q.y);e=Math.max(e,q.y);}
const sx=(a+b)/2,sy=(c+e)/2,S=Math.min(W/Math.max(5,b-a)*.82,H/Math.max(3,e-c)*.82,160);
const x0=sx-W/(2*S),x1=sx+W/(2*S),y0=sy-H/(2*S),y1=sy+H/(2*S);const X=x=>L+(x-x0)*S,Y=y=>T+(y1-y)*S,step=nice(Math.max((x1-x0)/(w<450?5:8),(y1-y0)/6));
// Ambient illumination is purely local decoration, never a sample in route.
const head=route[route.length-1];
let spot=null;
if(!reducedMotion.matches&&beam)spot=beam;
else if(head)spot={x:X(head.x),y:Y(head.y)};
else if(chartFocused&&!reducedMotion.matches)spot={x:L+W/2,y:T+H/2};
if(spot&&document.documentElement.dataset.theme==='dark'){
 const cx=Math.max(L,Math.min(L+W,spot.x)),cy=Math.max(T,Math.min(T+H,spot.y));
 const r=Math.min(125,Math.max(54,Math.min(W,H)*.43));
 const glow=g.createRadialGradient(cx,cy,0,cx,cy,r);
 glow.addColorStop(0,'rgba(174,222,118,.16)');glow.addColorStop(.55,'rgba(126,190,101,.08)');glow.addColorStop(1,'rgba(126,190,101,0)');
 g.save();g.beginPath();g.rect(L,T,W,H);g.clip();g.fillStyle=glow;g.fillRect(L,T,W,H);g.restore();
}
g.font='12px "JetBrains Mono", monospace';g.lineWidth=1;g.textBaseline='middle';
for(let x=Math.ceil(x0/step)*step;x<=x1;x+=step){const z=X(x);g.strokeStyle=Math.abs(x)<step*1e-7?clr('chart-axis'):clr('chart-grid');g.beginPath();g.moveTo(z,T);g.lineTo(z,T+H);g.stroke();g.fillStyle=clr('ink');g.textAlign='center';g.fillText(label(x),z,h-17);}
for(let y=Math.ceil(y0/step)*step;y<=y1;y+=step){const z=Y(y);g.strokeStyle=Math.abs(y)<step*1e-7?clr('chart-axis'):clr('chart-grid');g.beginPath();g.moveTo(L,z);g.lineTo(L+W,z);g.stroke();g.fillStyle=clr('ink');g.textAlign='right';g.fillText(label(y),L-8,z);}
g.strokeStyle=clr('ink');g.strokeRect(L,T,W,H);g.fillStyle=clr('ink');g.textAlign='left';g.fillText('y (m)',L,15);g.textAlign='right';g.fillText('x (m)',w-R,15);
g.save();g.beginPath();g.rect(L,T,W,H);g.clip();let prev=null,dashed=null,open=false;const close=()=>{if(open){g.stroke();open=false;}};
g.strokeStyle=clr('blue');g.lineWidth=2.5;g.lineCap='round';g.lineJoin='round';
for(const q of route){if(!q){close();prev=null;continue;}if(!prev){prev=q;continue;}const next=q.m==='OUTAGE';if(!open||next!==dashed){close();dashed=next;g.setLineDash(next?[6,5]:[]);g.beginPath();g.moveTo(X(prev.x),Y(prev.y));open=true;}g.lineTo(X(q.x),Y(q.y));prev=q;}close();g.setLineDash([]);prev=null;
for(const q of route){if(!q){prev=null;continue;}if(!prev||q.m!==prev.m){const x=X(q.x),y=Y(q.y);g.fillStyle=clr('acid');g.strokeStyle=clr('ink');g.lineWidth=1.6;g.beginPath();if(q.m==='RECOVERY'){g.moveTo(x,y-6);g.lineTo(x+6,y);g.lineTo(x,y+6);g.lineTo(x-6,y);g.closePath();}else if(q.m==='OUTAGE')g.rect(x-4,y-4,8,8);else g.arc(x,y,4,0,2*Math.PI);g.fill();g.stroke();if(prev&&['OUTAGE','RECOVERY'].includes(q.m)){g.fillStyle=clr('ink');g.textAlign='left';const tw=g.measureText(q.m).width;g.fillText(q.m,Math.max(L+3,Math.min(x+8,L+W-tw-3)),Math.max(T+8,y-10));}}prev=q;}
const tail=route[route.length-1];if(tail){const x=X(tail.x),y=Y(tail.y);g.strokeStyle=clr('ink');g.lineWidth=1.2;g.beginPath();g.moveTo(x-10,y);g.lineTo(x+10,y);g.moveTo(x,y-10);g.lineTo(x,y+10);g.stroke();g.fillStyle=clr('acid');g.fillRect(x-2,y-2,4,4);g.strokeRect(x-2,y-2,4,4);}g.restore();dirty=false;
}
if(window.ResizeObserver)new ResizeObserver(()=>{dirty=true;draw();}).observe(chart.parentElement);else window.addEventListener('resize',()=>dirty=true);
setInterval(()=>{if(replay&&!paused&&!done&&!document.hidden){const t=now()-replay.start;while(replay.i<=200&&elapsed(replay.i,replay.gap)<=t){const q=sample(replay.i++,replay.gap);receive(q);if(q.mode==='RECOVERY'&&replay.gap===5)log('M2 · đối chiếu','Replay synthetic 201 mẫu: pre_x≈7,0008m → x≈7,4945m; innovation≈0,4938m.',7000);}if(replay.i>200)done=true;}renderUI();if(dirty&&!document.hidden)draw();},100);
document.addEventListener('visibilitychange',()=>{if(document.hidden)hiddenAt=now();else{if(replay&&!paused&&hiddenAt)replay.start+=now()-hiddenAt;dirty=true;}});
document.addEventListener('ce437:themechange',()=>{dirty=true;draw();});
renderUI();draw();connect();
})();
(() => {
'use strict';
const controls=[...document.querySelectorAll('[data-map-mode]')], plates=[...document.querySelectorAll('[data-map-plate]')], dialog=document.querySelector('#plateDialog');
if(!controls.length||!dialog)return;
const large=document.getElementById('plateLarge'), viewport=dialog.querySelector('.atlas-plate-viewport'), close=document.getElementById('plateClose'), magnify=document.getElementById('plateZoom');
const catalogue={
 noHall:{index:'A',label:'NoHall',pulse:'LEDC PWM',pin:'GPIO27 → jumper GPIO32 · 20 Hz · duty 50%',hint:'A · Xung điện GPIO27 → GPIO32; không đo từ trường. Chọn bản đồ không thay đổi nguồn LIVE.',scale:'25 mm/xung trong demo, không phải quãng đường đo.',khoi:'ESP32 phát và đếm xung PWM, gửi CAN tốc độ sang STM32 xử lý GPS, IMU và DR2D; STM32 trả vị trí và trạng thái.',hoat_dong:'ESP32 tạo và đếm PWM, gửi CAN tốc độ; STM32 đọc CAN, IMU và GPS, cập nhật DR2D; kết quả qua CAN trở lại ESP32 để publish MQTT và hiển thị bằng TFT gắn STM32.'},
 Hall:{index:'B',label:'Hall + nam châm',pulse:'Hall OUT',pin:'OUT Hall → GPIO32; pull-up 4,7 kΩ lên 3V3. VCC 3V3 (DRV5033) hoặc 5V (A3144); GND chung.',hint:'B · Hall và nam châm, cần cơ cấu quay và hiệu chuẩn. Chọn bản đồ không thay đổi nguồn LIVE.', scale:'25 mm/xung vẫn là quy ước cho demo; phải hiệu chuẩn nếu dùng bánh quay thật.',khoi:'ESP32 nhận xung Hall và nam châm, gửi CAN tốc độ sang STM32 xử lý GPS, IMU và DR2D; STM32 trả vị trí và trạng thái.',hoat_dong:'ESP32 đếm cạnh xuống từ Hall, gửi CAN tốc độ; STM32 xử lý CAN, IMU, GPS và DR2D, trả kết quả qua CAN, log UART, bộ hiển thị TFT và MQTT qua ESP32.'}
};
let active='noHall', focusReturn,dialogPlate=null;
function variant(type,branch,dark){return './assets/ce437_M3_so_do_'+type+'_'+branch+(dark?'_dark':'')+'.png?v=atlas-v5.1.1';}
function isDark(){return document.documentElement.dataset.theme==='dark';}
function syncImage(p){
 const img=p.querySelector('img'),src=p.querySelector('source'),type=p.dataset.mapPlate,dark=isDark();
 const url=variant(type,active,dark), current=new URL(url,document.baseURI).href;
 if(src){src.media=dark?'all':'not all';src.srcset=variant(type,active,true);}
 if(img.src!==current){
  img.loading='eager';img.hidden=false;p.querySelector('.plate-missing').hidden=true;
  p.querySelector('.plate-view').hidden=true;p.querySelector('button').disabled=true;
  img.src=url;
 }
 if(img.complete)state(p,!!img.naturalWidth);
}
function syncTheme(){
 plates.forEach(syncImage);
 if(dialog.open&&dialogPlate){large.src=variant(dialogPlate.dataset.mapPlate,active,isDark());large.alt=dialogPlate.querySelector('img').alt;}
}

function state(p,ok){p.querySelector('img').hidden=!ok;p.querySelector('.plate-missing').hidden=ok;p.querySelector('.plate-view').hidden=!ok;p.querySelector('button').disabled=!ok;}
for(const p of plates){
 const img=p.querySelector('img'), btn=p.querySelector('button');
 img.addEventListener('load',()=>state(p,true));img.addEventListener('error',()=>state(p,false));
 if(img.complete&&!img.naturalWidth)state(p,false);
 btn.addEventListener('click',()=>{
  if(!img.naturalWidth)return;
  focusReturn=btn;dialogPlate=p;large.src=variant(p.dataset.mapPlate,active,isDark());large.alt=img.alt;
  document.getElementById('plateTitle').textContent=p.querySelector('figcaption strong').textContent;
  viewport.classList.remove('is-magnified');magnify.setAttribute('aria-pressed','false');magnify.textContent='Phóng 200%';
  if(typeof dialog.showModal==='function'){if(!dialog.open)dialog.showModal();close.focus();}else window.open(large.src,'_blank','noopener,noreferrer');
 });
}
function selectMap(mode){
 const rec=catalogue[mode];if(!rec||mode===active)return;active=mode;
 controls.forEach(el=>el.setAttribute('aria-pressed',String(el.dataset.mapMode===mode)));
 document.getElementById('atlas-branch-note').textContent=rec.hint;document.getElementById('atlas-pulse-title').textContent=rec.pulse;document.getElementById('atlas-scale').textContent=rec.scale;document.getElementById('atlas-pulse-map').textContent=rec.pin;
 for(const p of plates){
  const type=p.dataset.mapPlate,img=p.querySelector('img'),name=type==='khoi'?'khối':'hoạt động',number=type==='khoi'?'01':'02';
  p.querySelector('.plate-register span:last-child').textContent=number+' : '+rec.index;
  p.querySelector('figcaption strong').textContent='HÌNH '+number+' — Sơ đồ '+name+' / '+rec.label;
  p.querySelector('button').setAttribute('aria-label','Mở sơ đồ '+name+' '+rec.label);
  img.alt=rec[type];syncImage(p);
 }
}
controls.forEach((el,i)=>{el.addEventListener('click',()=>selectMap(el.dataset.mapMode));el.addEventListener('keydown',e=>{let n;if(e.key==='Escape'||e.key==='Home')n=0;else if(e.key==='End')n=controls.length-1;else if(e.key==='ArrowLeft'||e.key==='ArrowRight')n=(i+(e.key==='ArrowLeft'?-1:1)+controls.length)%controls.length;else return;e.preventDefault();controls[n].focus();selectMap(controls[n].dataset.mapMode);});});
magnify.addEventListener('click',()=>{const on=viewport.classList.toggle('is-magnified');magnify.setAttribute('aria-pressed',String(on));magnify.textContent=on?'Vừa khung':'Phóng 200%';viewport.scrollTo(0,0);});
close.addEventListener('click',()=>dialog.close());dialog.addEventListener('click',e=>{if(e.target===dialog)dialog.close();});dialog.addEventListener('close',()=>{dialogPlate=null;focusReturn?.focus();});
document.addEventListener('ce437:themechange',syncTheme);syncTheme();
})();


/* INDEX / scrollspy. The hash stays native, while the active chapter follows the viewport. */
(() => {
'use strict';
const nav=document.querySelector('.chapter-rail nav');
if(!nav)return;
const sections=[...nav.querySelectorAll('a[href^="#"]')].map(link=>{
 const hash=link.getAttribute('href');
 return {link,hash,target:document.getElementById(hash.slice(1))};
}).filter(entry=>entry.target);
if(!sections.length)return;
const root=document.documentElement;
let active=null,pending=null,pinned=null,frame=0,timer=0;
const readY=()=>window.scrollY||root.scrollTop||0;
const maxY=()=>Math.max(0,(document.scrollingElement||root).scrollHeight-window.innerHeight);
const px=s=>Number.parseFloat(s)||0;
function mark(entry){
 if(entry===active)return;
 active=entry;
 for(const item of sections){
  if(item===entry)item.link.setAttribute('aria-current','location');
  else item.link.removeAttribute('aria-current');
 }
}
function targetY(entry){
 const top=readY()+entry.target.getBoundingClientRect().top;
 const offset=px(getComputedStyle(root).scrollPaddingTop)+px(getComputedStyle(entry.target).scrollMarginTop);
 return Math.max(0,Math.min(maxY(),top-offset));
}
function currentFromViewport(){
 // A short footer cannot always cross the reading line. At the real document
 // bottom, mark it; not while the user is just passing through a large section.
 const end=maxY();
 if(end>0&&readY()>=end-4)return sections[sections.length-1];
 const line=Math.max(120,Math.min(240,window.innerHeight*.28));
 let found=sections[0];
 for(const item of sections){
  if(item.target.getBoundingClientRect().top<=line)found=item;
  else break;
 }
 return found;
}
function stopTimer(){clearTimeout(timer);timer=0;}
function update(){
 frame=0;
 if(pending){
  // Keep the selected section throughout native smooth navigation, even if
  // intermediate sections enter the viewport. Preserve explicit clicks whose
  // target is clamped to the same bottom position as another short section.
  if(Math.abs(readY()-targetY(pending))<=4){
   pinned={entry:pending,y:readY()};mark(pending);pending=null;stopTimer();
  }
  return;
 }
 if(pinned&&Math.abs(readY()-pinned.y)<=4){mark(pinned.entry);return;}
 pinned=null;mark(currentFromViewport());
}
function schedule(){if(!frame)frame=requestAnimationFrame(update);}
function begin(entry){
 pending=entry;pinned=null;mark(entry);stopTimer();
 // If a native jump gets interrupted without a user input event, recover to
 // the actual visible section rather than leaving a stale navigation lock.
 timer=setTimeout(()=>{
  if(pending){pending=null;pinned=null;schedule();}
  timer=0;
 },2200);
 schedule();
}
function cancel(){
 if(!pending&&!pinned)return;
 pending=null;pinned=null;stopTimer();schedule();
}
function fromHash(){
 const entry=sections.find(item=>item.hash===location.hash);
 if(entry)begin(entry);else{cancel();schedule();}
}
for(const entry of sections){
 entry.link.addEventListener('click',event=>{
  // Keep modified clicks/new-tab navigation native and do not change this view.
  if(event.defaultPrevented||event.button!==0||event.metaKey||event.ctrlKey||event.shiftKey||event.altKey)return;
  begin(entry); // aria-current changes synchronously, before anchor scrolling.
 });
}
window.addEventListener('hashchange',fromHash);
window.addEventListener('scroll',schedule,{passive:true});
window.addEventListener('wheel',cancel,{passive:true});
window.addEventListener('touchstart',cancel,{passive:true});
window.addEventListener('pointerdown',event=>{if(!nav.contains(event.target))cancel();},{passive:true});
window.addEventListener('keydown',event=>{
 const el=event.target;
 if(event.defaultPrevented||el?.closest?.('input,select,textarea,button,[contenteditable],dialog[open]'))return;
 if(['ArrowUp','ArrowDown','PageUp','PageDown','Home','End',' '].includes(event.key))cancel();
});
window.addEventListener('resize',()=>{if(!pending)pinned=null;schedule();},{passive:true});
window.addEventListener('load',schedule,{once:true});
if('ResizeObserver' in window)new ResizeObserver(schedule).observe(document.body);
fromHash();
})();
