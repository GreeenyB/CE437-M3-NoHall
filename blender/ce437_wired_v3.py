#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""CE437 M3 | Harness atlas. Run via: blender -b --python ce437_wired_v3.py
Creates a NEW scene in the current process. Use a fresh Blender process.
All measurements and positions below use millimetres. No external resources required.
"""
import argparse, json, math, sys
from pathlib import Path
import bpy
from mathutils import Vector

P=argparse.ArgumentParser(description=__doc__)
P.add_argument('--branch',choices=['A','B'],default='B')
P.add_argument('--out',type=Path,default=Path.cwd()/'CE437_output_v3')
P.add_argument('--samples',type=int,default=64)
P.add_argument('--scale',type=int,choices=range(1,101),metavar='1..100',default=100)
P.add_argument('--no-render',action='store_true')
P.add_argument('--hide-tft',action='store_true',help='Hide the illustrated TFT shield to inspect JL-32 wiring')
args=P.parse_args(sys.argv[sys.argv.index('--')+1:] if '--' in sys.argv else [])
out=args.out.resolve()
out.mkdir(parents=True,exist_ok=True)
basename='CE437_M3_wired_'+args.branch+'_v3'+('_bare' if args.hide_tft else '')
bpy.ops.wm.read_factory_settings(use_empty=True)
sc=bpy.context.scene
sc.name='CE437 · M3 / bàn thử'
sc.unit_settings.system='METRIC';sc.unit_settings.scale_length=0.001
sc.unit_settings.length_unit='MILLIMETERS'
coll={}
def collection(n,parent=None):
    c=bpy.data.collections.new(n); (coll[parent] if parent else sc.collection).children.link(c);coll[n]=c
for n in ['Boards','Modules','Wires','Labels','Environment','Optional_Branch_A','Branch_B_Hall','TFT_ILI9341']:
    collection(n)
for n,parent in [('F407 • navigation','Boards'),('ESP32 • acquisition','Boards'),('GNSS','Modules'),
                 ('IMU','Modules'),('CAN • node 1','Modules'),('CAN • node 2','Modules'),('Serial adapter','Modules'),
                 ('SWD probe','Modules'),('Local harness F','Wires'),('Local harness E','Wires'),
                 ('Differential bus','Wires'),('Return reference','Wires')]:collection(n,parent)

def linear(x): return x/12.92 if x<=0.04045 else ((x+0.055)/1.055)**2.4
def color(s):return tuple(linear(int(s[i:i+2],16)/255) for i in (0,2,4))+(1,)
M={}
def material(n,s,metal=0,rough=.42,glow=0):
    m=bpy.data.materials.new(n);m.diffuse_color=color(s); m.use_nodes=True
    b=m.node_tree.nodes.get('Principled BSDF');b.inputs['Base Color'].default_value=color(s)
    b.inputs['Roughness'].default_value=rough;b.inputs['Metallic'].default_value=metal
    if glow and 'Emission Color' in b.inputs: b.inputs['Emission Color'].default_value=color(s);b.inputs['Emission Strength'].default_value=glow
    M[n]=m
for vals in [
('desk','E8E7DF',0,.82),('paper','F9F9F2',0,.78),('soft','CFD8CD',0,.7),('ink','17382E',0,.69),
('muted','405B51',0,.65),('white','F8F9EB',0,.66),('pcb','105343',.15,.41),('bluepcb','175068',.12,.44),
('esp','263638',.13,.39),('edge','203733',.2,.47),('black','1D282A',.08,.38),('ceramic','DDD1A1',.06,.58),
('cer2','B78F63',.1,.55),('silver','B5C3C5',.8,.27),('nickel','E0E4E0',.84,.23),('gold','C49A4C',.6,.32),
('brass','AF8645',.65,.35),('trace','428069',.28,.42),('glass','101D28',.4,.23),('lit','8AEBF7',.04,.38,1),
('term','217F77',.04,.45),('rbody','D6C090',.15,.5),('3V3','CC3A37',.02,.39),('GND','2A3032',.02,.39),
('CANH','E2AC13',.03,.35),('CANL','2E974D',.03,.35),('UART','DF722A',.03,.34),('I2C','018F9E',.03,.35),
('violet','7452A1',.03,.36),('HALL','C54B83',.03,.36),('CANIO','37679D',.03,.36),('SWD','987954',.03,.36),
('PWM','DB5BA4',.03,.36)]:material(*vals)
# Existing system font, embedded in the .blend; falls back to Blender's built-in Bfont.
def font(paths):
    for s in paths:
        if Path(s).is_file():
            try:
                b=bpy.data.fonts.load(str(s),check_existing=True);b.pack()
                b.filepath='//packed-fonts/'+Path(s).name;return b
            except (OSError,RuntimeError):pass
    return None
reg=font(['/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf','C:/Windows/Fonts/arial.ttf','/System/Library/Fonts/Supplemental/Arial.ttf'])
bold=font(['/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf','C:/Windows/Fonts/arialbd.ttf','/System/Library/Fonts/Supplemental/Arial Bold.ttf']) or reg
mono=font(['/usr/share/fonts/truetype/dejavu/DejaVuSansMono.ttf','C:/Windows/Fonts/consola.ttf','/System/Library/Fonts/Monaco.ttf']) or reg
def obj(n,d,C,loc=None,mat=None):
    o=bpy.data.objects.new(n,d);coll[C].objects.link(o)
    if loc is not None:o.location=loc
    if mat:d.materials.append(M[mat])
    return o
corners=[(-1,-1,-1),(1,-1,-1),(1,1,-1),(-1,1,-1),(-1,-1,1),(1,-1,1),(1,1,1),(-1,1,1)]
faces=[(0,3,2,1),(4,5,6,7),(0,1,5,4),(1,2,6,5),(2,3,7,6),(3,0,4,7)]
def mesh(n,v,f,C,p,m):
    d=bpy.data.meshes.new(n);d.from_pydata(v,[],f);d.update()
    return obj(n,d,C,p,m)
def box(n,x,y,z,w,h,d,m,C='Modules',r=.0):
    o=mesh(n,[(a*w/2,b*h/2,c*d/2) for a,b,c in corners],faces,C,(x,y,z),m)
    if r:
        mod=o.modifiers.new('Radius','BEVEL');mod.width=r;mod.segments=3
        mod=o.modifiers.new('Flat face normals','WEIGHTED_NORMAL');mod.keep_sharp=True
    return o
def cyl(n,x,y,z,r,h,m,C,N=24):
    vs=[(r*math.cos(2*math.pi*i/N),r*math.sin(2*math.pi*i/N),t*h/2) for t in (-1,1) for i in range(N)]
    fs=[tuple(reversed(range(N))),tuple(range(N,2*N))]+[(i,(i+1)%N,N+(i+1)%N,N+i) for i in range(N)]
    o=mesh(n,vs,fs,C,(x,y,z),m)
    for face in o.data.polygons[2:]:face.use_smooth=True
    return o
def label(s,x,y,z,size,m='ink',C='Labels',f='normal',align='CENTER',angle=0,name=None):
    d=bpy.data.curves.new((name or s)[:55],'FONT');d.body=s;d.align_x=align;d.align_y='CENTER';d.size=size
    ft={'normal':reg,'bold':bold,'mono':mono}[f]
    if ft:d.font=ft
    o=obj((name or s)[:60],d,C,(x,y,z),m);o.rotation_euler.z=angle;return o
def line(n,pts,r,m,C,bezier=False):
    d=bpy.data.curves.new(n,'CURVE');d.dimensions='3D';d.resolution_u=8;d.bevel_resolution=3;d.bevel_depth=r;d.use_fill_caps=True
    if bezier:
        sp=d.splines.new('BEZIER');sp.bezier_points.add(len(pts)-1)
        for bp,p in zip(sp.bezier_points,pts):
            bp.co=p;bp.handle_left_type=bp.handle_right_type='AUTO'
    else:
        sp=d.splines.new('POLY');sp.points.add(len(pts)-1)
        for bp,p in zip(sp.points,pts):bp.co=(*p,1)
    return obj(n,d,C,None,m)
def trace(n,pts,C,m='trace',r=.22):return line(n,pts,r,m,C)
def mark(x,y,z,m,C,r=1.4):
    cyl('Plated hole',x,y,z,r,.14,m,C);cyl('Drill',x,y,z+.09,r*.56,.1,'black',C,16)
def base(n,x,y,w,h,m,C):
    box(n+' • solder mask',x,y,2.75,w,h,1.6,m,C,.7)
    for i in (-1,1):
        for j in (-1,1):
            xx=x+i*(w/2-2.75);yy=y+j*(h/2-2.75)
            cyl(n+' • spacer',xx,yy,1.24,1.6,2.45,'edge',C,16);mark(xx,yy,3.57,'gold',C,1.05)
def chip(n,x,y,z,w,h,d,count,m,C):
    box(n,x,y,z,w,h,d,m,C,.34)
    for i in range(count//4):
        t=(i+.5)/(count//4)-.5
        for sign in (-1,1):
            box('Lead',x+sign*(w/2+.7),y+t*(h-1.6),z-d/2+.13,1.7,.34,.26,'silver',C)
            box('Lead',x+t*(w-1.6),y+sign*(h/2+.7),z-d/2+.13,.34,1.7,.26,'silver',C)
    cyl('Pin 1',x-w*.34,y+h*.33,z+d*.5+.01,.45,.08,'muted',C,12)
def smd(x,y,z,w,h,m,C):
    box('Metal endcap',x,y,z,w,h,.59,'silver',C);box('SMD',x,y,z+.16,w*.63,h*1.02,.6,m,C,.08)
def usb(x,y,z,C):
    box('USB • shell',x,y,z,8,5.6,3.0,'nickel',C,.5);box('USB • receptacle',x,y-2.84,z,6.3,.25,1.8,'black',C,.25)
    box('USB • tongue',x,y-2.99,z-.1,4.5,.22,.49,'silver',C)
# Named keyed sockets, with real metal contact coordinates shared by all jumper endpoints.
pins={};records=[]
def pin(k,x,y,C,alias=None,side=0,z=6.6):
    assert k not in pins,k
    box('Socket '+k,x,y,5.12,2.9,2.9,3.13,'black',C,.18)
    o=cyl('PIN • '+k,x,y,z,.9,.44,'gold',C,16);o['pin']=k
    cyl('Socket bore',x,y,z+.23,.48,.06,'black',C,12)
    pins[k]=Vector((x,y,z+.18))
    if alias:
        if side==0:label(alias,x,y-2.28,3.67,1.58,'white',C,'mono')
        else:label(alias,x+side*2.08,y,3.67,1.62,'white',C,'mono','LEFT' if side>0 else 'RIGHT')
def bank(x,y,C):
    box('Spare header',x,y,4.35,2.4,2.4,1.55,'black',C,.14);box('Gold contact',x,y,5.48,.62,.62,1.35,'gold',C)
def plug(p,C,mat):
    x,y,z=p
    box('Crimp • '+mat,x,y,z+1.43,2.65,2.65,3.0,'black',C,.24)
    cyl('Insulation collar',x,y,z+3,1.15,.85,mat,C)
def wire(a,b,m,C,way=None,axis='x',radius=1.5,drop=.0):
    p=pins[a];q=pins[b]
    if way is None:
        dx=q.x-p.x;dy=q.y-p.y
        # Five waypoints with explicit vertical insertion at both ends.
        way=[(p.x+dx*.2,p.y+dy*.1,11.7+drop),(p.x+dx*.54,p.y+dy*.51,8.7+drop),(p.x+dx*.81,p.y+dy*.91,10.3+drop)] if axis=='x' else [(p.x+dx*.1,p.y+dy*.2,11.2+drop),(p.x+dx*.51,p.y+dy*.55,8.7+drop),(p.x+dx*.91,p.y+dy*.81,10.8+drop)]
    pts=[tuple(p),(p.x,p.y,p.z+3.5),*way,(q.x,q.y,q.z+3.5),tuple(q)]
    o=line(a+' → '+b,pts,radius,m,C,True);o['from_pin']=a;o['to_pin']=b;o['net_class']=m
    assert (o.data.splines[0].bezier_points[0].co-p).length<.0001 and (o.data.splines[0].bezier_points[-1].co-q).length<.0001
    records.append((a,b,m,C,o.name));plug(p,C,m);plug(q,C,m)
def tag(s,sub,x,y,w,C='Labels'):
    label(s,x,y,.09,4.65,'ink',C,'bold');label(sub,x,y-3.8,.09,2.65,'muted',C,'mono')



# 01 / Navigation domain: a stylized black JL-32 dev board, not a pad-accurate PCB.
# The net names are the M3 logical pin map. Unused header positions are decorative.
C='F407 • navigation'; fx=-85; fy=-1
material('jl_pcb','15191C',.09,.46)
material('jl_edge','303437',.12,.42)
material('jl_header','111719',.04,.35)
material('jl_pin','C9B16B',.7,.3)
material('jl_pad','9BA6A4',.74,.3)
material('jl_silk','F4F4ED',.0,.67)

def rounded_pcb(n,x,y,z,w,h,d,C,mat,holes,r=3.0):
    """Rounded XY footprint with actual through-holes (not drawn dots)."""
    p=[]
    for cx,cy,aa in [(w/2-r,h/2-r,0),(-w/2+r,h/2-r,90),(-w/2+r,-h/2+r,180),(w/2-r,-h/2+r,270)]:
        for i in range(9):
            a=math.radians(aa+90*i/8)
            p.append((cx+r*math.cos(a),cy+r*math.sin(a)))
    N=len(p)
    v=[(a,b,d/2*t) for t in (-1,1) for a,b in p]
    f=[tuple(reversed(range(N))),tuple(range(N,2*N))]
    f.extend((i,(i+1)%N,N+(i+1)%N,N+i) for i in range(N))
    o=mesh(n,v,f,C,(x,y,z),mat)
    for dx,dy in holes:
        cut=cyl('Temporary milling cutter',x+dx,y+dy,z,1.52,d+2.4,'jl_pad',C,48)
        mod=o.modifiers.new('Mounting hole','BOOLEAN');mod.operation='DIFFERENCE';mod.object=cut
        bpy.context.view_layer.objects.active=o
        bpy.ops.object.modifier_apply(modifier=mod.name)
        bpy.data.objects.remove(cut,do_unlink=True)
    # Actual metal annuli preserve the opening through the board.
    for dx,dy in holes:
        N=48
        v=[(rr*math.cos(2*math.pi*i/N),rr*math.sin(2*math.pi*i/N),zoff)
           for zoff in (-.055,.055) for rr in (1.52,2.23) for i in range(N)]
        f=[]
        for i in range(N):
            j=(i+1)%N
            f.extend([(i,j,N+j,N+i),(2*N+i,3*N+i,3*N+j,2*N+j),
                      (i,2*N+i,2*N+j,j),(N+i,N+j,3*N+j,3*N+i)])
        mesh('Plated mounting annulus',v,f,C,(x+dx,y+dy,z+d/2+.055),'jl_pad')
    return o

mounts=[(a*27.6,b*32.7) for a in (-1,1) for b in (-1,1)]
rounded_pcb('JL-32 black PCB',fx,fy,2.75,63.5,72.5,1.6,C,'jl_pcb',mounts)
# Under-board isolating feet (out of the screw path, to keep mounting holes genuinely open).
for dx in (-19,19):
    for dy in (-21,21):
        cyl('Rubber foot',fx+dx,fy+dy,.95,2.6,1.91,'jl_header',C,24)

# Rotated square LQFP100, 25 individually modeled gull-wing leads per edge.
mx,my=fx,fy+1.2
def rotated_point(dx,dy):
    a=math.pi/4
    return mx+math.cos(a)*dx-math.sin(a)*dy, my+math.sin(a)*dx+math.cos(a)*dy
body=box('STM32F407VET6 • LQFP100 rotated 45°',mx,my,4.85,14.4,14.4,2.34,'jl_header',C,.27)
body.rotation_euler.z=math.pi/4
for side in range(4):
    a=side*math.pi/2
    for i in range(25):
        y=(i-12)*.50
        dx,dy=math.cos(a)*7.78-math.sin(a)*y, math.sin(a)*7.78+math.cos(a)*y
        px,py=rotated_point(dx,dy)
        pad=box('LQFP100 solder pad',px,py,3.58,1.88,.31,.10,'jl_pad',C)
        pad.rotation_euler.z=a+math.pi/4
        # Distinct toe and raised leg give the visible metal QFP row.
        toe=box('LQFP100 gull-wing toe',px,py,3.83,1.5,.26,.33,'silver',C)
        toe.rotation_euler.z=a+math.pi/4
        ux,uy=rotated_point(dx-.58*math.cos(a),dy-.58*math.sin(a))
        rise=box('LQFP100 gull-wing rise',ux,uy,4.15,.55,.26,.70,'silver',C)
        rise.rotation_euler.z=a+math.pi/4
px,py=rotated_point(-5.4,5.4)
cyl('LQFP pin 1 dot',px,py,6.032,.5,.06,'muted',C,24)
for st,dy,size,ff in [('STM32',2.0,2.35,'bold'),('F407VET6',-.65,1.78,'mono'),('LQFP100',-3.15,1.23,'mono')]:
    x,y=rotated_point(0,dy);label(st,x,y,6.036,size,'jl_silk',C,ff,angle=math.pi/4)

# Metal 8 MHz crystal left of the MCU and nearby SPI NOR flash.
box('8 MHz crystal • metal can',fx-15.8,fy+4.5,4.76,4.35,8.7,2.25,'nickel',C,.8)
label('8.000',fx-15.8,fy+4.5,5.92,1.42,'jl_header',C,'mono',angle=math.pi/2)
for i in (-1,1):
    smd(fx-15.8+i*3.35,fy+4.9,3.98,1.86,1.08,'cer2',C)
xx,yy=fx-16.5,fy-11.0
box('W25Q16 FLASH • SOIC-8',xx,yy,4.63,5.3,5.6,1.8,'jl_header',C,.24)
for sd in (-1,1):
    for j in range(4):
        box('FLASH soldered leg',xx+sd*3.23,yy+(1.5-j)*1.27,3.87,1.56,.45,.50,'silver',C)
cyl('FLASH pin 1',xx-1.63,yy+1.85,5.56,.28,.07,'muted',C,16)
label('25Q16',xx,yy,5.55,1.49,'jl_silk',C,'mono')
label('FLASH',xx,yy-4.45,3.61,1.42,'jl_silk',C,'mono')
# White silkscreen accents and modest board population.
label('STM32F407VE',fx-3.5,fy+16.35,3.61,2.27,'jl_silk',C,'bold')
label('JL-32',fx+13.4,fy+7.8,3.61,2.15,'jl_silk',C,'bold')
for i in range(4):smd(fx+13.6+(i%2)*3.4,fy+4.2-(i//2)*3.4,3.99,2.45,1.25,'cer2',C)
for i in range(4):smd(fx+13.1+(i%2)*3.3,fy-5.4-(i//2)*2.7,3.95,2.1,1.1,'jl_header',C)
for i in range(4):smd(fx-10.6+(i%2)*2.8,fy+14.1+(i//2)*2.5,3.94,2.0,1.1,'cer2',C)
for i in range(5):smd(fx-20.8,fy-13.7+i*2.0,3.93,1.8,1.02,'cer2',C)
# Board-level copper routes are understated, not an asserted PCB netlist.

# Top edge: separate micro-USB and USB-C/OTG receptacles, with visible open mouths.
def jl_usb(n,x,y,w,h,depth,micro=False):
    z=3.55+depth/2
    box(n+' shell',x,y,z,w,h,depth,'nickel',C,.45)
    box(n+' mouth',x,y+h/2+.016,z,w-1.2,.30,depth-.82,'jl_header',C,.25)
    box(n+' tongue',x,y+h/2+.19,z-.17,w-2.65,.26,.52,'silver',C,.14)
    for sx in (-1,1):
        box(n+' shield tab',x+sx*(w/2+.54),y-.15,3.82,1.4,2.0,.44,'silver',C,.15)
    for sx in (-1,1):
        box(n+' top seam',x+sx*(w*.25),y-.5,z+depth/2+.04,.21,h*.58,.075,'jl_header',C,.025)
jl_usb('Micro-USB',fx-20.5,fy+34.7,8.25,6.2,3.21,True)
jl_usb('USB-C / OTG',fx+20.5,fy+34.7,9.1,6.0,3.25)
label('USB',fx-20.5,fy+30.2,3.61,1.36,'jl_silk',C,'mono')
label('OTG',fx+20.5,fy+30.2,3.61,1.36,'jl_silk',C,'mono')
# Black keyed IDC shroud between USB ports, as seen in the reference.
ix,iy=fx,fy+30.8
box('IDC header floor',ix,iy,4.42,27.0,8.4,1.74,'jl_header',C,.19)
for sd in (-1,1):
    box('IDC header side wall',ix+sd*12.95,iy,6.78,1.1,8.4,6.1,'jl_header',C,.12)
    box('IDC front/back wall',ix,iy+sd*3.65,6.78,27.0,1.1,6.1,'jl_header',C,.12)
for i in range(10):
    for d in (-1,1):
        box('IDC unassigned contact',ix+(i-4.5)*2.54,iy+d*1.27,6.46,.64,.64,3.98,'jl_pin',C,.07)
label('JTAG',ix,iy-5.35,3.61,1.3,'jl_silk',C,'mono')
# Yellow two-pin shunt, top near the USB ports.
box('Jumper base',fx-18.9,fy+25.4,4.5,5.0,2.5,1.85,'jl_header',C,.14)
for sx in (-1,1):box('Jumper contact',fx-18.9+sx*1.27,fy+25.4,6.65,.69,.69,3.1,'jl_pin',C)
box('Yellow 2-pin jumper',fx-18.9,fy+25.4,6.2,5.05,2.6,3.0,'CANH',C,.22)
box('Jumper removable grip',fx-18.9,fy+25.4,7.76,3.8,1.36,.38,'CANH',C,.16)
label('JP',fx-18.9,fy+22.96,3.61,1.25,'jl_silk',C,'mono')

# CR1220 coin cell in a low black hold-down and contact clip; positive face is visible.
cx,cy=fx+15.1,fy-19.65
cyl('CR1220 holder / base',cx,cy,4.17,7.15,1.24,'jl_header',C,64)
cyl('CR1220 rim',cx,cy,5.02,6.13,1.82,'silver',C,64)
cyl('CR1220 actual positive cap',cx,cy,6.04,5.79,.25,'nickel',C,64)
label('CR1220',cx,cy+.9,6.174,1.62,'jl_header',C,'mono')
label('3 V  +',cx,cy-1.4,6.174,1.50,'jl_header',C,'mono')
box('Battery contact clip',cx+5.7,cy,5.38,1.63,9.25,2.0,'silver',C,.55)
box('Battery clip bend',cx+4.8,cy,6.33,3.1,2.4,.37,'silver',C,.17)
label('VBAT',cx,cy+8.1,3.61,1.42,'jl_silk',C,'mono')

# TF microSD socket, metal cap and visible slot opening (no inserted card).
cx,cy=fx+15.4,fy+20.2
box('TF socket dark base',cx,cy,4.38,12.5,11.5,1.62,'jl_header',C,.4)
box('TF socket metal shield',cx,cy+.5,5.19,12.1,10.5,.47,'nickel',C,.36)
box('TF socket open mouth',cx,cy-5.75,4.43,10.05,.24,.72,'jl_header',C,.12)
for dx in (-3.5,0,3.5):box('TF shield stamp',cx+dx,cy+2.9,5.45,1.13,2.1,.08,'jl_header',C,.03)
label('TF',cx,cy+5.7,3.61,1.56,'jl_silk',C,'bold')

# Four user-facing tactile buttons on lower edge; no fake GPIO assignments.
for dx,n in [(-22.3,'RESET'),(-16.1,'WK_UP'),(16.1,'K0'),(22.3,'K1')]:
    x,y=fx+dx,fy-31.0
    for sx in (-1,1):
        for sy in (-1,1):box(n+' tack pad',x+sx*1.93,y+sy*1.32,3.83,.9,.91,.47,'silver',C,.06)
    box(n+' tactile housing',x,y,4.46,3.8,3.75,1.78,'silver',C,.33)
    box(n+' dark inset',x,y,5.18,2.86,2.8,.43,'jl_header',C,.27)
    cyl(n+' switch cap',x,y,5.74,1.05,.66,'jl_header',C,24)
    label(n,x,y-2.71,3.61,1.18,'jl_silk',C,'mono')

# Side headers: 2.54 mm pitch. Anchor points on the outer row near their v1 positions
# retain original logical identities. Unused contacts deliberately have no signal claim.
def jl_socket(x,y,k=None,alias=None,side=0):
    box('Header socket '+(k or 'unassigned'),x,y,5.11,2.49,2.49,3.12,'jl_header',C,.10)
    cyl('Contact '+(k or 'unassigned'),x,y,6.60,.78,.44,'jl_pin',C,16)
    cyl('Contact bore',x,y,6.83,.45,.065,'jl_header',C,12)
    if k:
        assert k not in pins
        pins[k]=Vector((x,y,6.78))
        # Same contact point as v1; naming remains the canonical wiring reference.
        o=bpy.data.objects.new('PIN • '+k,None)
        coll[C].objects.link(o);o.location=pins[k];o.empty_display_type='PLAIN_AXES';o.empty_display_size=.45
        o.hide_render=True;o.hide_viewport=True;o['pin']=k
        if alias:
            if side:
                label(alias,x+side*5.5,y,3.61,1.39,'jl_silk',C,'mono','LEFT' if side>0 else 'RIGHT')
            else:
                label(alias,x,y-2.0,3.61,1.25,'jl_silk',C,'mono')
left={8:('FV.GPS','3V3'),6:('FG.GPS','GND'),4:('F.PB11','PB11'),
       -2:('FV.IMU','3V3'),-4:('FG.IMU','GND'),-6:('F.PB6','PB6'),-8:('F.PB7','PB7')}
right={4:('FV.CAN','3V3'),2:('FG.CAN','GND'),0:('F.PB9','PB9'),
       -2:('F.PB8','PB8'),-6:('FG.BUS','GND'),-9:('F.PA2','PA2'),-11:('FG.UART','GND')}
for sd,assigned in [(-1,left),(1,right)]:
    for i in range(-11,12):
        y=fy+i*2.54
        entry=assigned.get(i,(None,None))
        jl_socket(fx+sd*27.5,y,*entry,-sd)
        jl_socket(fx+sd*24.96,y)
# Long bottom-edge TFT connector, two rows. No firmware pinout is inferred.
for row in (0,1):
    for i in range(-5,6):
        jl_socket(fx+i*2.54,fy-30.2+row*2.54)
label('TFT',fx,fy-33.1,3.61,1.42,'jl_silk',C,'bold')
# Dedicated compact SWD/USART breakout headers; keep PA13/14 and PA2 net names.
for j in range(3):
    jl_socket(fx-15.7+j*2.54,fy+19.9)
# Additional small unassigned connector next to the center; no fake pin labels.
for j in range(3):
    jl_socket(fx-16.3+j*2.54,fy+10.25)

tag('STM32F407VET6','JL-32   /   ECU 01   /   NAVIGATION',fx-15,-40.1,50)


# Fitted TFT shield: neutral glass is illustrative, not a capture of the running driver.
C='TFT_ILI9341'
tz=13.8; ty=fy-4.9
# The panel size is a stylized depiction of the 3.2-inch product so the side headers
# and probe connector remain legible. Mechanical fit/pin assignment is unverified.
rounded_pcb('TFT ILI9341 shield PCB',fx,ty,tz,49.5,61.2,1.6,C,'jl_pcb',[(a*22.05,b*27.5) for a in (-1,1) for b in (-1,1)],2.1)
box('TFT panel frame',fx,ty,tz+2.27,46.0,54.4,3.0,'jl_header',C,1.0)
box('ILI9341 inactive glass (3.2 inch nominal)',fx,ty,tz+3.89,43.7,52.1,.4,'glass',C,.60)
# Silver surround around an unlit glass rectangle.
for sd in (-1,1):
    box('LCD frame silver edge',fx+sd*22.3,ty,tz+3.72,.47,53.5,.38,'nickel',C,.12)
    box('LCD frame silver edge',fx,ty+sd*26.6,tz+3.72,44.6,.46,.38,'nickel',C,.12)
label('ILI9341  •  3.2 inch',fx,ty-28.35,tz+.86,1.58,'jl_silk',C,'bold')
box('Shield SD card socket',fx+12.95,ty-18.4,tz-2.0,13.1,13.4,2.3,'nickel',C,.42)
box('Shield SD mouth',fx+12.95,ty-25.1,tz-2.0,11.0,.22,1.03,'jl_header',C,.15)
# Short seating connector housings over the target header zone, no mapped signal nets.
for sd in (-1,1):
    box('Shield seating spacer (unassigned)',fx+sd*22.0,ty-1.2,tz-3.1,3.1,38.1,4.7,'jl_header',C,.21)
label('TFT ILI9341 3.2" (shield)',fx-14,-46.4,.10,3.35,'ink',C,'bold')
label('Kit: self-test đạt; HUD chờ thử',fx-14,-50.6,.10,2.58,'muted',C,'normal')
coll[C].hide_render=args.hide_tft
coll[C].hide_viewport=args.hide_tft


# GY-GPS6MV2: blue receiver card and separate ceramic patch connected by coax.
C='GNSS';gx=-158;gy=29
base('GY-GPS6MV2 receiver PCB',gx,gy,27,31,'bluepcb',C)
box('NEO-6M • metal module surround',gx-2.1,gy+1.45,4.95,16.8,14.4,2.25,'silver',C,.40)
box('GNSS module white printed label',gx-2.1,gy+1.45,6.12,14.8,12.4,.11,'white',C,.19)
label('u-blox',gx-2.1,gy+3.2,6.19,1.9,'jl_header',C,'bold')
label('NEO-6M',gx-2.1,gy+.7,6.19,1.7,'jl_header',C,'mono')
for j in range(8):
    for sd in (-1,1):
        box('Receiver castellated pad',gx-2.1+sd*8.5,gy+1.45+(j-3.5)*1.55,3.84,1.1,.72,.40,'jl_pad',C,.03)
cyl('GPS backup cell',gx-6.9,gy-9.6,4.82,2.35,1.95,'nickel',C,32)
for j in range(4):smd(gx+1.9+(j%2)*2.7,gy-8.9-(j//2)*2.3,3.98,1.9,.91,'cer2',C)
# Keep electrical anchors on the edge to the STM board, separate from the RF connector.
for j,(k,l) in enumerate([('GPS.V','VCC'),('GPS.G','GND'),('GPS.TX','TX'),('GPS.RX','RX')]):pin(k,gx+11.8,gy+7.3-j*4.6,C,l,-1)
label('GY-GPS6MV2',gx-11.5,gy,3.64,1.48,'white',C,'mono',angle=math.pi/2)
# Gold u.FL and the independent 25-mm ceramic patch.
ax,ay=gx-3.6,gy+31.8
cyl('u.FL connector',gx-1.5,gy+12.1,4.35,1.35,1.35,'gold',C,28)
cyl('u.FL cable plug',gx-1.5,gy+12.1,5.32,.91,.62,'gold',C,24)
box('GPS patch green substrate',ax,ay,1.02,25.4,25.4,1.63,'pcb',C,.61)
box('GPS ceramic patch gold border',ax,ay,3.24,24.5,24.5,3.0,'gold',C,.83)
box('GPS ceramic dielectric white center',ax,ay,4.72,19.8,19.8,.24,'white',C,.63)
cyl('Ceramic patch feed contact',ax,ay,4.91,.88,.18,'silver',C,32)
line('GPS antenna coax',[(gx-1.5,gy+12.1,5.59),(gx+1.1,gy+14.6,4.0),(gx+1.6,gy+16.6,1.65),
                         (ax+4.6,ay-14.0,1.43),(ax+1.4,ay-12.5,1.46)],.73,'GND',C,True)
label('Anten gốm 25 mm',ax+14.5,ay+5.8,.09,2.28,'muted','Labels','mono','LEFT')
tag('GPS NEO-6M','GY-GPS6MV2  /  UART3',gx,gy-20.3,48)

# GY-521: narrow blue module, eight-pin row and two genuine mounting holes.
C='IMU';ix=-157;iy=-30
rounded_pcb('GY-521 PCB blue',ix,iy,2.75,20.5,27.4,1.6,C,'bluepcb',[(-7.2,10.0),(-7.2,-10.0)],1.05)
for dy in (-5,5):cyl('IMU insulating support',ix-2,iy+dy,.95,1.5,1.9,'jl_header',C,20)
chip('MPU6050 MEMS',ix-2.2,iy+.8,4.55,5.3,5.3,1.8,24,'black',C)
label('6050',ix-2.2,iy+.8,5.47,1.32,'white',C,'mono')
for j in range(4):smd(ix-4.3+(j%2)*2.55,iy+6.2-(j//2)*1.85,3.96,1.9,.78,'cer2',C)
for j in range(3):smd(ix-3.7,iy-4.2-j*1.65,3.98,2.0,.84,'jl_header',C)
iy0=iy+8.89
imu_labels=[('IMU.V','VCC'),('IMU.G','GND'),('IMU.SCL','SCL'),('IMU.SDA','SDA'),(None,'XDA'),(None,'XCL'),('IMU.AD0','AD0'),(None,'INT')]
for j,(k,l) in enumerate(imu_labels):
    x,y=ix+8.0,iy0-j*2.54
    box('GY-521 2.54-mm header socket',x,y,5.11,2.4,2.4,3.12,'jl_header',C,.1)
    contact=cyl('GY-521 contact '+l,x,y,6.60,.75,.44,'gold',C,18)
    if k:
        contact['pin']=k;pins[k]=Vector((x,y,6.78))
    label(l,x-1.7,y,3.67,1.25,'white',C,'mono','RIGHT')
# Local AD0 ground strap remains visual PCB trace, address 0x68, no extra jumper offboard.
trace('AD0 local GND strap',[(ix+8,iy0-6*2.54,3.65),(ix+4.1,iy0-6*2.54,3.65),(ix+4.1,iy0-2.54,3.65),(ix+8,iy0-2.54,3.65)],C,'gold',.19)
label('AD0 = GND',ix-2.1,iy-11.45,3.66,1.20,'white',C,'mono')
tag('MPU6050','GY-521  /  I2C 0x68',ix,iy-19.2,40)


# Original-style ST-LINK/V2 white enclosure, Mini-USB, two black IDC cable ends.
# CN3 mapping below follows ST UM1075. Target board connector is logical only;
# verify its pinout/keying, or use a verified breakout, before attaching hardware.
C='SWD probe'; sx=-85; sy=57.6
material('probe_shell','E5E6DE',.0,.44);material('probe_logo','257BBD',.02,.37)
material('ribbon_gray','A9ADB1',.02,.54);material('ribbon_mid','888D92',.02,.50)
rounded_pcb('ST-LINK/V2 lower white enclosure',sx,sy,3.0,39.2,26.0,5.8,C,'probe_shell',[],4.5)
rounded_pcb('ST-LINK/V2 rounded top cap',sx,sy,6.08,38.6,25.4,2.4,C,'probe_shell',[],4.3)
box('Case seam',sx,sy,4.60,38.4,24.55,.21,'soft',C,.08)
box('Mini USB port at host edge',sx,sy+12.45,4.2,7.6,2.8,3.1,'silver',C,.40)
box('Mini USB dark mouth',sx,sy+13.93,4.18,5.9,.27,1.75,'jl_header',C,.23)
label('ST',sx,sy+5.0,7.33,6.0,'probe_logo',C,'bold')
label('ST-LINK/V2',sx,sy-0.15,7.33,2.55,'probe_logo',C,'bold')
label('20-PIN  /  SWD',sx,sy-3.9,7.33,1.75,'jl_header',C,'mono')
cyl('Probe status indicator',sx+13.3,sy+6.4,7.41,.87,.17,'soft',C,18)
# Plug and strain relief at probe and target. Both touch a physical receptacle.
pry=sy-10.8; try_=fy+30.8
box('Probe CN3 20-pin IDC housing',sx,pry,7.79,27.2,6.05,4.5,'jl_header',C,.32)
box('Probe gray strain relief',sx,pry-1.2,10.28,25.6,2.55,1.25,'ribbon_mid',C,.23)
box('Target keyed IDC cable plug',fx,try_,10.56,26.6,7.25,3.35,'jl_header',C,.23)
box('Target gray strain relief',fx,try_+1.25,12.51,23.5,2.60,1.16,'ribbon_mid',C,.20)
# Ten columns, two contacts per column. Cable's 20 actual grooves run between
# plug surfaces. Named electrical connections represent only required SWD nets.
# Other strands are visible but NO unverified extra assignments are made.
swdmap={1:('SWD.VAPP','FV.SWD','VTREF'),7:('SWD.IO','F.PA13','SWD'),9:('SWD.CLK','F.PA14','SWD'),
        15:('SWD.NRST','F.NRST','SWD'),20:('SWD.G','FG.SWD','GND')}
for n in range(1,21):
    idx=n-1; col=idx//2; row=idx%2
    xx=(col-4.5)*2.54
    off=(idx-9.5)*1.19
    start=Vector((sx+xx,pry+(.7 if row else -.7),9.86))
    end=Vector((fx+xx,try_+(1.15 if row else -1.15),11.95))
    # The entire flat ribbon is made of 20 adjacent conductors; the red edge
    # indicates the cable's pin-1 side, not a power conductor.
    pts=[tuple(start),(sx+off,pry-2.2,10.95),(sx+off,(pry+try_)/2+2.2,8.95),
         (fx+off,try_+3.1,12.85),tuple(end)]
    mm='3V3' if n==1 else ('ribbon_mid' if n%2==0 else 'ribbon_gray')
    o=line('IDC ribbon conductor %02d'%n,pts,.63,mm,C,True)
    if n in swdmap:
        a,b,m=swdmap[n]
        pins[a]=start;pins[b]=end
        o.name=a+' → '+b+' [IDC %d]'%n;o['from_pin']=a;o['to_pin']=b;o['net_class']=m
        assert (o.data.splines[0].bezier_points[0].co-pins[a]).length<.0001 and (o.data.splines[0].bezier_points[-1].co-pins[b]).length<.0001
        records.append((a,b,m,C,o.name))
label('ST-LINK/V2 20-pin',sx+22.6,sy+3.1,.08,3.3,'ink','Labels','bold','LEFT')
label('SWDIO / SWCLK / NRST',sx+22.6,sy-.7,.08,2.32,'muted','Labels','mono','LEFT')
label('VTref sense • GND',sx+22.6,sy-4.0,.08,2.32,'muted','Labels','mono','LEFT')
# PL2303HX blue USB-A dongle with 5-pin serial header; only RXD and GND wired.
C='Serial adapter';ux=-68;uy=-64
base('PL2303HX USB-UART blue PCB',ux,uy,36,15,'bluepcb',C)
box('USB-A metal connector',ux-23.6,uy,4.45,14.1,11.7,4.0,'silver',C,.42)
box('USB-A connector mouth',ux-30.65,uy,4.45,.24,9.0,2.12,'black',C,.23)
for j in (-1,1):box('USB-A top locking hole',ux-25.2,uy+j*3.1,6.49,2.18,1.88,.05,'jl_header',C,.05)
box('PL2303HX SSOP chip',ux-2.8,uy+1.65,4.5,9.3,5.2,1.8,'jl_header',C,.23)
for sd in (-1,1):
    for j in range(14):box('PL2303HX lead',ux-2.8+(j-6.5)*.59,uy+1.65+sd*3.03,3.82,.31,1.1,.28,'silver',C)
label('PL2303HX',ux-2.8,uy+1.65,5.44,1.52,'white',C,'mono')
box('PL2303 crystal',ux-2.4,uy-4.0,4.52,7.3,3.1,1.73,'nickel',C,.62)
for j in range(3):smd(ux+6.5,uy+3.2-j*2.55,3.91,2.2,1.1,'cer2',C)
for j,(k,l) in enumerate([('UART.RX','RXD'),('UART.G','GND'),(None,'TXD'),(None,'5V'),(None,'3V3')]):
    x,y=ux+15.4,uy+5.08-j*2.54
    box('PL2303 2.54-mm socket',x,y,5.12,2.47,2.47,3.13,'black',C,.12)
    o=cyl('PL2303 header '+l,x,y,6.60,.74,.44,'gold',C,16)
    label(l,x-1.65,y,3.64,1.26,'white',C,'mono','RIGHT')
    if k:o['pin']=k;pins[k]=Vector((x,y,6.78))
label('PL2303HX USB-UART  /  RX + GND',ux-2,uy-10.6,.08,3.15,'ink','Labels','bold')

# CAN transceivers: a split pluggable terminal, SOIC-8, resistor across H/L.
def trans(idx,xx,side):
    C='CAN • node '+str(idx);key='C'+str(idx);y0=1.7
    base('SN65HVD230 #'+str(idx),xx,y0,33,19,'bluepcb',C)
    # SOIC with four pins on each of two sides (not a QFP).
    box('SN65HVD230 SOIC-8',xx-1.5*side,y0,4.75,5.8,8.1,2.2,'black',C,.35)
    for side2 in (-1,1):
        for j in range(4):
            box('SOIC leg',xx-1.5*side+side2*3.43,y0+(1.5-j)*1.66,3.85,1.6,.7,.48,'silver',C)
    cyl('IC dot',xx-1.5*side-1.55,y0+2.7,5.89,.48,.05,'muted',C)
    label('230',xx-1.5*side,y0,5.91,1.7,'white',C,'mono')
    for j,(k,l) in enumerate([('V','V'),('G','G'),('D','D'),('R','R')]):pin(key+'.'+k,xx-side*14.0,8.6-j*4.15,C,l,side)
    # H and L physical receiving contacts, not visually unrelated objects.
    tx=xx+side*12
    for k,y in [('H',y0+3),('L',y0-3)]:
        box('Terminal '+key+k,tx,y,6.57,6.2,5.8,6,'term',C,.6)
        cyl('Screw',tx,y,9.68,1.68,.32,'silver',C);box('Screw slot',tx,y,9.87,2.13,.37,.09,'black',C)
        pos=Vector((tx+side*3.08,y,6.25))
        plug_face=box('Clamp entry '+key+k,pos.x,pos.y,pos.z,.38,3.15,2.7,'black',C,.15)
        plug_face['pin']=key+'.'+k;pins[key+'.'+k]=pos
        label(k,xx+side*8.1,y,3.66,2,'white',C,'bold')
    # Routed SMD termination: TWO pads electrically bridged by the 120-ohm component.
    rx=xx+side*5.1
    for yy,y2 in [(2.35,3),(-2.35,-3)]:trace('TERM trace '+key,[(rx,y0+yy,3.76),(rx+side*2.1,y0+y2,3.76),(tx,y0+y2,3.76)],C,'gold',.31)
    box('TERM pads',rx,y0,3.93,2,5.12,.65,'silver',C,.2);box('120 ohm '+key,rx,y0,4.32,2.03,3.57,.63,'black',C,.14)
    label('121',rx,y0,4.66,1.19,'white',C,'mono',angle=math.pi/2)
    # RS grounded and VREF unconnected on this adapter; silk convention.
    label('RS=0   VREF NC',xx,y0-7.8,3.65,1.45,'white',C,'mono')
    tag('SN65HVD230 #'+str(idx),'D / R   •   120 Ω',xx,y0+18.4,34)
trans(1,-27,1);trans(2,29,-1)


# ESP32 classic DevKit 38-pin as in the supplied photo: black PCB, two 19-pin rows,
# silver WROOM shield and micro-USB. Logical pin placement keeps bundles readable;
# repeated local rail labels are schematic fanout, not a hardware connector map.
C='ESP32 • acquisition';ex=84;ey=0
rounded_pcb('ESP32 DevKitC 38-pin black PCB',ex,ey,2.75,32.4,55.6,1.6,C,'jl_pcb',[],.9)
for dx in (-8,8):
    for dy in (-16,16):cyl('ESP DevKit isolation foot',ex+dx,dy,.95,1.45,1.9,'jl_header',C,20)
box('WROOM module black substrate',ex,7.4,4.16,19.15,27.0,1.12,'jl_header',C,.33)
# Castellated pads on the module edges.
for sd in (-1,1):
    for j in range(12):box('WROOM edge solder pad',ex+sd*9.38,7.6+(j-5.5)*1.7,3.85,.81,.62,.43,'silver',C)
box('RF shield • WROOM',ex,5.0,6.1,18.5,18.6,3.0,'nickel',C,.48)
box('WROOM shield edge',ex,5.0,4.73,19.05,19.15,.45,'silver',C,.17)
label('ESP32',ex,6.5,7.65,3.7,'jl_header',C,'bold');label('WROOM',ex,2.7,7.65,1.94,'jl_header',C,'mono')
pts=[(ex-8.1,17.0,4.75)]
for j in range(6):pts.extend([(ex-8.1+j*2.65,20.4 if j%2==0 else 17.0,4.75),(ex-8.1+(j+1)*2.65,20.4 if j%2==0 else 17.0,4.75)])
trace('WROOM printed RF antenna',pts,C,'gold',.38)
chip('USB bridge',ex,-13.3,4.48,6.4,5.6,1.5,24,'jl_header',C)
box('Regulator',ex+6.8,-12.3,4.42,4.6,4.0,1.68,'jl_header',C,.18)
box('Regulator tab',ex+6.8,-9.92,3.84,3.82,1.01,.50,'silver',C,.08)
for j in range(3):smd(ex-6.4,-10.1-j*2.24,3.99,2.2,1.06,'cer2',C)
for j in range(3):smd(ex+5.8,-17.6-j*2.16,3.99,2.05,1.12,'cer2',C)
usb(ex,-26.6,5.1,C)
for x,n in [(-6.9,'EN'),(6.9,'BOOT')]:
    box(n+' tactile base',ex+x,-23.2,4.57,3.8,3.75,1.75,'silver',C,.23)
    cyl(n+' tactile cap',ex+x,-23.2,5.65,1.08,.66,'jl_header',C)
    label(n,ex+x,-19.95,3.65,1.22,'white',C,'mono')
el={6:('EV.CAN','3V3'),4:('EG.CAN','GND'),2:('E.25','25'),0:('E.26','26'),-7:('EG.BUS','GND')}
er={2:('E.27','27'),-2:('EV.HALL','3V3'),-4:('EG.HALL','GND'),-6:('E.32','32')}
for sd,names in [(-1,el),(1,er)]:
    for i in range(-9,10):
        x,y=ex+sd*14.55,i*2.54
        k,l=names.get(i,(None,None))
        # 38 gold plated pins and black header strips, 2.54-mm pitch.
        box('DevKitC black pin header',x,y,4.93,2.43,2.43,2.7,'jl_header',C,.10)
        p=cyl('DevKitC contact '+(l or 'unused'),x,y,6.60,.66,.43,'jl_pin',C,16)
        box('DevKitC male stem',x,y,3.3,.63,.63,3.1,'silver',C,.02)
        if k:
            p['pin']=k;pins[k]=Vector((x,y,6.78))
            label(l,x-sd*1.78,y,3.65,1.34,'white',C,'mono','LEFT' if sd<0 else 'RIGHT')
tag('ESP32 DevKit 38-pin','ECU 02   /   ACQUISITION',ex,-34,43)

# Hall assembly and pull-up are a single mutually exclusive branch, including its wires.
C='Branch_B_Hall';hx=149.0;hy=-10
base('Hall sensor carrier • illustrative',hx,hy,32,20,'pcb',C)
for j,(k,l) in enumerate([('V','V'),('G','G'),('OUT','OUT')]):pin('H.'+k,hx-13.5,hy+4.5-j*4.5,C,l,1)
# TO-92-like flat-front body (package orientation / actual pinout must be verified).
vs=[];N=20
foot=[(-3,-1.4),(3,-1.4)]+[(3*math.cos(t*math.pi/N),-1.4+3.75*math.sin(t*math.pi/N)) for t in range(1,N+1)]
# last point repeats first, remove duplicate
foot=[(x*.73,y*.65) for x,y in foot[:-1]];N=len(foot)
vs=[(x,y,z) for z in (0,4.4) for x,y in foot]
fs=[tuple(reversed(range(N))),tuple(range(N,2*N))]+[(i,(i+1)%N,N+(i+1)%N,N+i) for i in range(N)]
mesh('DRV5033 • TO-92 flat face',vs,fs,C,(hx+3,hy,7.7),'black')
face=label('5033',hx+3,hy-.94,9.92,1.43,'white',C,'mono');face.rotation_euler.x=math.pi/2
for j,(net,port) in enumerate([('V','VCC'),('G','GND'),('OUT','OUT')]):
    px=hx+3+(j-1)*2.4;py=hy-3
    mark(px,py,3.67,'gold',C,.78)
    line('TO-92 leg '+port,[(px,py,3.72),(px,py,5.38),(hx+3+(j-1)*1.22,hy-.18,6.75),(hx+3+(j-1)*1.22,hy-.18,7.83)],.37,'silver',C)
# Board copper, deliberately separated into three logical nets / rails.
trace('Hall carrier VCC',[(hx-13.5,hy+4.5,3.72),(hx+.6,hy+4.5,3.72),(hx+.6,hy-3,3.72)],C,'gold',.24)
trace('Hall carrier GND',[(hx-13.5,hy,3.72),(hx-7.3,hy,3.72),(hx-7.3,hy-1.6,3.72),(hx+3,hy-1.6,3.72),(hx+3,hy-3,3.72)],C,'trace',.24)
trace('Hall carrier OUT',[(hx-13.5,hy-4.5,3.72),(hx+5.4,hy-4.5,3.72),(hx+5.4,hy-3,3.72)],C,'gold',.24)
# Axial pull-up bridges actual VCC/OUT traces. A miniature MLCC bridges V/G.
rx=hx-4.8
line('4k7 • leads',[(rx,hy-4.5,3.72),(rx,hy-4.5,5.7),(rx,hy+4.5,5.7),(rx,hy+4.5,3.72)],.24,'silver',C)
body=cyl('R pull-up • 4k7',rx,hy,5.7,1.05,5.1,'rbody',C);body.rotation_euler.x=math.pi/2
for j,m in enumerate(['CANH','violet','3V3','gold']):
    o=cyl('Band',rx,hy-1.62+j*.98,5.7,1.065,.36,m,C);o.rotation_euler.x=math.pi/2
# 100 nF decoupler mounted on local supply/ground.
cx=hx-9.5
trace('C1 supply',[(cx,hy+4.5,3.71),(cx,hy+3.3,3.71)],C,'gold',.27)
trace('C1 return',[(cx,hy+.8,3.71),(cx,hy,3.71)],C,'trace',.27)
box('C1 ends',cx,hy+2.1,3.99,1.35,2.86,.54,'silver',C)
box('100 nF',cx,hy+2.1,4.22,1.4,1.6,.5,'cer2',C,.1)
label('4k7',hx-3.5,hy+6.45,3.64,1.68,'white',C,'mono')
for j,(dx,dy) in enumerate([(22,0),(28,-3),(24,-7)]):
    cyl('NdFeB disk '+str(j+1),hx+dx,hy+dy,1.0,2.5,2.0,'nickel',C,40)
    cyl('Magnet polished face',hx+dx,hy+dy,2.0,2.38,.045,'silver',C,40)
    cyl('Magnet pole paint dot',hx+dx,hy+dy,2.043,.46,.045,'3V3',C,20)
tag('Hall + nam châm','DRV5033 3V3  /  4k7',hx,hy-16,43,C)
label('3× Ø5 × 2 mm',hx+24,hy-12,.09,2.48,'muted',C,'mono')

# Local wire bundles use lane order to keep crossings away from the headers.
F='Local harness F';E='Local harness E'
for a,b,m in [
 ('GPS.V','FV.GPS','3V3'),('GPS.G','FG.GPS','GND'),('GPS.TX','F.PB11','UART'),
 ('IMU.V','FV.IMU','3V3'),('IMU.G','FG.IMU','GND'),('IMU.SCL','F.PB6','I2C'),('IMU.SDA','F.PB7','I2C'),
 ('FV.CAN','C1.V','3V3'),('FG.CAN','C1.G','GND'),('F.PB9','C1.D','CANIO'),('C1.R','F.PB8','CANIO')]:
    wire(a,b,m,F,radius=1.05 if a.startswith('IMU.') else 1.45)
for a,b,m in [('F.PA2','UART.RX','UART'),('FG.UART','UART.G','GND')]:
    wire(a,b,m,F,axis='y',radius=1.35)
for a,b,m in [('EV.CAN','C2.V','3V3'),('EG.CAN','C2.G','GND'),('E.25','C2.D','CANIO'),('C2.R','E.26','CANIO')]:
    wire(a,b,m,E,radius=1.38)

for a,b,m in [('EV.HALL','H.V','3V3'),('EG.HALL','H.G','GND'),('H.OUT','E.32','HALL')]:
    wire(a,b,m,'Branch_B_Hall')
# Real jumper between the two local grounds (never join the two regulator outputs).
wire('FG.BUS','EG.BUS','GND','Return reference',
     [(-47,-20,9),(-41,-29.3,4.9),(-22,-31,3.5),(25,-31,3.5),(47,-29.3,4.9),(55,-21,8.9)],radius=1.44)
label('GND CHUNG   /   COMMON REFERENCE',3,-36,.1,2.71,'muted','Labels','mono')
# True differential helix including clamped contact on both transceivers.
for suffix,m in [('H','CANH'),('L','CANL')]:
    a,b='C1.'+suffix,'C2.'+suffix;p,q=pins[a],pins[b];pts=[];sgn=1 if suffix=='H' else -1
    for i in range(89):
        t=i/88;ph=t*math.tau*2
        pts.append((p.x+(q.x-p.x)*t,1.7+sgn*3*math.cos(ph),p.z+sgn*2.15*math.sin(ph)))
    o=line(a+' ↔ '+b,pts,1.52,m,'Differential bus',True)
    assert (o.data.splines[0].bezier_points[0].co-p).length<.0001 and (o.data.splines[0].bezier_points[-1].co-q).length<.0001
    o['from_pin']=a;o['to_pin']=b;o['net_class']=m;records.append((a,b,m,'Differential bus',o.name))
# A CLI or Outliner toggle hides B module + wires and substitutes only this jumper.
wire('E.27','E.32','PWM','Optional_Branch_A',[(106,5.5,10.2),(119,2.5,9),(119,-15.2,8),(108,-16,10)])
tag('PWM 20 Hz','GPIO27 > GPIO32   /   50%',149,-10,42,'Optional_Branch_A')
label('Xung giả lập; không đo từ trường',149,-18,.095,2.8,'muted','Optional_Branch_A')
for c,hidden in [('Optional_Branch_A',args.branch!='A'),('Branch_B_Hall',args.branch!='B')]:
    coll[c].hide_render=hidden;coll[c].hide_viewport=hidden

# Editorial layout; the picture is an explanatory plate, not a photograph or result.
box('Studio tabletop',0,0,-2.75,650,460,5.4,'desk','Environment',1.5)
box('Instrument mat',0,0,-.59,385,224,1.1,'paper','Environment',1.1)
# Floor labels / poster-like instrument typography, minimal not drawn on top of wires.
label('CE437    /    HỆ THỐNG NHÚNG    •    SƠ ĐỒ NỐI DÂY',-181,99,.08,3.5,'muted','Labels','mono','LEFT')
label('Hai ECU trên bàn thử nghiệm',-181,86,.08,11.2,'ink','Labels','bold','LEFT')
label('M3   /   CAN CLASSIC',178,95,.08,4.2,'ink','Labels','bold','RIGHT')
label('250 kbit/s    •    2 × 120 Ω',178,88,.08,3.35,'muted','Labels','mono','RIGHT')
box('Title ruler',0,77,.035,361,.32,.07,'muted','Labels')
# Central metadata; keep free of the twisted bus.
label('01  →  02',1,46,.10,3.65,'muted','Labels','mono')
label('CAN 250 kbit/s',1,37.7,.10,5.7,'ink','Labels','bold')
label('CANH ↔ CANH    /    CANL ↔ CANL',1,-16,.1,2.88,'muted','Labels','mono')
for j,(n,m) in enumerate([('3V3','3V3'),('GND','GND'),('CANH','CANH'),('CANL','CANL'),('CAN I/O','CANIO'),('UART','UART'),('I2C','I2C'),('Hall / PWM','HALL'),('SWD / IDC','ribbon_gray')]):
    xx=-180+j*40.0
    box('Legend swatch '+n,xx+2.1,-84,.43,5.3,2.17,.67,m,'Labels',.35)
    label(n,xx+6.2,-84,.08,3.25,'ink','Labels','bold','LEFT')
box('Legend rule',0,-76,.035,361,.23,.07,'soft','Labels')
label('CẤP USB RIÊNG   /   KHÔNG NỐI 3V3–3V3',-181,-96,.08,3.75,'ink','Labels','bold','LEFT')
label('≈ 60 Ω H–L khi tắt nguồn   •   Header minh họa, xem nhãn bo thật',178,-96,.08,2.96,'muted','Labels','normal','RIGHT')
# Dynamic branch labels live with their collections. Common graphics stay valid in both variants.
label('B  /  CẢM BIẾN TỪ',2,66,.1,3.32,'muted','Branch_B_Hall','mono')
label('A  /  XUNG GIẢ LẬP',2,66,.1,3.32,'muted','Optional_Branch_A','mono')

# Explicit camera/light context. Data-only modeling permits background execution.
def aim(o,target):o.rotation_euler=(Vector(target)-o.location).to_track_quat('-Z','Y').to_euler()
ca=bpy.data.cameras.new('Atlas / orthographic');cam=obj('Atlas / 3-4',ca,'Environment',(0,-185,450))
aim(cam,(0,0,0));ca.type='ORTHO';ca.ortho_scale=397;ca.clip_end=2000;sc.camera=cam
def area(n,pos,energy,size,tint):
    d=bpy.data.lights.new(n,'AREA');d.energy=energy;d.shape='DISK';d.size=size;d.color=tint
    o=obj(n,d,'Environment',pos);aim(o,(0,0,0))
area('Softbox / key',(-140,-105,235),570000,155,(1,.98,.94))
area('Softbox / fill',(150,80,190),360000,150,(.91,.97,1))
world=bpy.data.worlds.new('White studio');sc.world=world;world.use_nodes=True
world.node_tree.nodes['Background'].inputs['Color'].default_value=(.78,.84,.87,1)
world.node_tree.nodes['Background'].inputs['Strength'].default_value=.48
sc.render.engine='CYCLES';sc.cycles.device='CPU';sc.cycles.samples=max(args.samples,1);sc.cycles.use_denoising=False
sc.render.threads_mode='FIXED';sc.render.threads=8
sc.render.resolution_x=1920;sc.render.resolution_y=1080;sc.render.resolution_percentage=args.scale
sc.render.image_settings.file_format='PNG';sc.render.image_settings.color_mode='RGB'
sc.render.film_transparent=False
# Standard keeps resistor/wire color coding legible rather than pastel.
sc.view_settings.view_transform='AgX'
sc.render.filepath='//'+basename+'.png'
sc['Project']='CE437 M3 | JL-32 visual style based on the supplied photos; logical header positions, no hardware measurements.'
sc['Units']='Geometry 1 BU = 1 mm. Power pads repeated on each board depict local fanout.'
sc['Branch']=args.branch
sc['TFT shield illustrated']=not args.hide_tft
sc['TFT evidence']='FSMC16 self-test: operator-confirmed on 2026-12-27; live HUD on kit: not tested.'
# Pin-to-pin connectivity audit: all named harness segments were built from the same coordinates as physical sockets.
def pairs(m=None):return {frozenset((a,b)) for a,b,t,c,n in records if m is None or t==m}
expected=[('GPS.TX','F.PB11'),('IMU.SCL','F.PB6'),('IMU.SDA','F.PB7'),('F.PA13','SWD.IO'),('F.PA14','SWD.CLK'),
          ('F.PA2','UART.RX'),('F.PB9','C1.D'),('F.PB8','C1.R'),('E.25','C2.D'),('E.26','C2.R'),
          ('C1.H','C2.H'),('C1.L','C2.L'),('E.32','H.OUT'),('E.32','E.27'),('FG.BUS','EG.BUS'),('FV.SWD','SWD.VAPP'),('F.NRST','SWD.NRST')]
assert all(frozenset(p) in pairs() for p in expected)
power={('FV.CAN','C1.V'),('FV.GPS','GPS.V'),('FV.IMU','IMU.V'),('EV.CAN','C2.V'),('EV.HALL','H.V')}
assert pairs('3V3')=={frozenset(p) for p in power}    # no local-rail tie
ground={('FG.CAN','C1.G'),('FG.GPS','GPS.G'),('FG.IMU','IMU.G'),('FG.SWD','SWD.G'),('FG.UART','UART.G'),('EG.CAN','C2.G'),('EG.HALL','H.G'),('FG.BUS','EG.BUS')}
assert pairs('GND')=={frozenset(p) for p in ground}
assert len(pairs())==len(records)
assert coll['Branch_B_Hall'].hide_render != coll['Optional_Branch_A'].hide_render
assert coll['TFT_ILI9341'].hide_render == args.hide_tft
assert coll['TFT_ILI9341'].hide_viewport == args.hide_tft
assert len(records)==29 and not any(c=='TFT_ILI9341' for a,b,t,c,n in records)
assert pairs('VTREF')=={frozenset(('FV.SWD','SWD.VAPP'))}
assert not any('Display' in c for a,b,t,c,n in records)
active=[(a,b,t) for a,b,t,c,n in records if not coll[c].hide_render]
assert (('H.OUT','E.32','HALL') in active)==(args.branch=='B')
assert (('E.27','E.32','PWM') in active)==(args.branch=='A')
manifest='CE437 M3 / Logical harness — scene '+args.branch+'\n'+'\n'.join(f'{a:12s} -> {b:12s}   {m:7s}  [{c}]' for a,b,m,c,_ in records)
bpy.data.texts.new('CE437 • Netlist').write(manifest)
bpy.data.texts.new('CE437 • Read me').write('Select Boards / Modules / Wires / Labels in Outliner. Default B includes Hall carrier + connections. Switch BOTH monitor & camera icons for Branch_B_Hall and Optional_Branch_A together, or regenerate using --branch A. GPIO27 → GPIO32 only in A. TFT_ILI9341 is visible by default as a physically fitted shield illustration; the blank glass is illustrative, not a kit observation. Firmware v2 drives the shield over 16-bit FSMC. The operator confirmed the color-bar self-test on 2026-12-27 after the halfword-write fix; the live HUD has not been tested on the kit. Hide with --hide-tft. Before real fitting verify shield pinout, header and pin conflicts with M3. ST-LINK/V2 CN3 logical SWD requires target VAPP sense, never power from the probe. Verify target IDC keying and pinout against UM1075 or use a verified breakout. The two represented screw terminals are historical placeholders. The actual transceivers use 6-pin headers (3V3/GND/CTX/CRX/CANH/CANL) and onboard 120-ohm (121) termination; do not add external terminators. Contacts are schematic; verify real board and power pins before wiring. A model is not evidence of measurement.')
for scr in bpy.data.screens:
    for a in scr.areas:
        # A desktop file-browser workspace can retain a private Documents path
        # even with self-contained, packed assets. Save only a portable path.
        for sp in a.spaces:
            if sp.type=='FILE_BROWSER' and sp.params is not None:
                sp.params.directory=b'//'
        if a.type=='VIEW_3D':
            space=a.spaces.active;space.region_3d.view_perspective='CAMERA';space.clip_end=2000
            space.shading.type='SOLID';space.shading.color_type='MATERIAL'
            space.overlay.show_floor=False;space.overlay.show_axis_x=False;space.overlay.show_axis_y=False
bpy.context.preferences.filepaths.save_version=0
bpy.ops.wm.save_as_mainfile(filepath=str(out/(basename+'.blend')),compress=True)
print('CE437_NETLIST_OK',len(records),'physical harness segments including both branches;',len(active),'active in',args.branch)
if not args.no_render:bpy.ops.render.render(write_still=True)

