"""Revision1 front cassette. All coordinates mm, +X forward, +Y left, Z floor.
Manufacturing solids and conservative component envelopes are intentionally distinct.
"""
from geometry import *
from pathlib import Path
from shapely.geometry import Point,LineString,Polygon
from shapely.ops import unary_union
from shapely.geometry.polygon import orient
from OCP.BRepMesh import BRepMesh_IncrementalMesh
from OCP.StlAPI import StlAPI_Writer
from OCP.BRepBndLib import BRepBndLib
from OCP.Bnd import Bnd_Box
import json,csv,itertools,sys
r=Path(__file__).resolve().parents[3];w=r.parent;cad=r/'cad';mech=cad/'mechanism';mech.mkdir(exist_ok=True)
RX,RZ,MY,MZ,C=67.,34.,17.25,77.,59.
MX=RX-math.sqrt(C*C-(MZ-RZ)**2)
P=(80.5,15.);L=15.;INPUT_X=65.5;INPUT_Y=35.25 # 6mm extension forward of the OEM clevis
# a=-atan((inputY-pivotY)/L). Output at Y=pivotY-L=0.
# Stroke5: input35.25->30.25, follower60.25->65.25, carriage follows +5mm.
# Move pivot y for linkage and compact projected radius: P remains inside 88.5mm.
A0=-math.degrees(math.atan2(INPUT_Y-P[1],L));A1=-math.degrees(math.atan2(INPUT_Y-5-P[1],L));FOLLOWER0=P[0]-(INPUT_Y-P[1])
params=dict(roller_x=RX,roller_z=RZ,motor_x=MX,motor_z=MZ,belt_center=C,belt_length=150,pulley_teeth=16,roller_widths=[32],roller_gap=0,roller_od=20,shaft_y=[-32,42],ball_center=[95.3,0,21.35],groove_center_y=28.25,pulley_length=14,pulley_od=13,coil_box=[53,-19.75,50,25,39.5,29],coil_axis=[65.5,0,64.5],pivot=[*P,45.5],input_y=INPUT_Y,kicker_stroke=5,plate_front_rest=73,main_underside=96.55,carrier_bottom=52.55,main_spacer=42,ring_support=48)
parts={};fixed={};moving={};contacts=[];manufacture={};profiles={}
def polyshape(poly,z,h):
 poly=orient(poly,sign=1)
 def wire(coords):
  q=BRepBuilderAPI_MakePolygon()
  for x,y in list(coords)[:-1]:q.Add(gp_Pnt(x,y,z))
  q.Close();return q.Wire()
 f=BRepBuilderAPI_MakeFace(wire(poly.exterior.coords))
 for hole in poly.interiors:f.Add(wire(hole.coords))
 return BRepPrimAPI_MakePrism(f.Face(),gp_Vec(0,0,h)).Shape()
def beam(a,b,width,z,h):return polyshape(LineString([a,b]).buffer(width/2,cap_style=2),z,h)
def name(n,s,make=False,motion=False,group=None):
 parts[n]=s;(moving if motion else fixed)[n]=s
 if make:manufacture[n]=s
 return s
# Redesigned carrier, preserving all seven PCB support coordinates.
rh=44.5477272147525;mh=[(-rh,-rh),(rh,-rh),(rh,rh),(-rh,rh)];lh=[(-62,0),(.076,-47.828),(48.844,-.711)]
pts=sorted(mh+lh,key=lambda p:math.atan2(p[1],p[0]));regions=[]
for i,a in enumerate(pts):
 b=pts[(i+1)%len(pts)]
 if a[0]>40 and b[0]>40:continue
 regions.append(LineString([a,b]).buffer(3.5,cap_style=2))
for a,b in [((rh,-rh),(81.5,-24)),((81.5,-24),(81.5,24)),((81.5,24),(rh,rh)),((48.844,-.711),(40,-.711)),((40,-.711),(40,-28)),((40,-28),(78,-28)),((78,-28),(81.5,-24))]:regions.append(LineString([a,b]).buffer(2,cap_style=2))
for p in mh+lh:regions.append(Point(*p).buffer(3.6,quad_segs=24))
# New mechanical anchor holes on carrier only: no PCB edits.
anchors=[(82,-20),(82,0),(82,20)]
for p in anchors:regions.append(Point(*p).buffer(3,quad_segs=24))
cp=unary_union(regions)
for p in mh+lh+anchors:cp=cp.difference(Point(*p).buffer(1.6,quad_segs=24))
assert cp.geom_type=='Polygon';carrier=polyshape(cp,52.55,2);name('carrier',carrier,True);profiles['carrier']=(cp,2)
# Native boards and controller/module envelopes. Use fresh main STEP from same unchanged PCB.
name('main_pcb',shift(load(cad/'main-control.step'),0,0,96.55));name('line_pcb',shift(load(cad/'line-ring.step'),0,0,2.95))
for i,d in enumerate(drive()):name('drive_'+str(i),d)
for i,(x,y) in enumerate(lh):name('ring_support_'+str(i),cut(cyl(x,y,4.55,2.5,48),cyl(x,y,4,1.6,50)))
for i,(x,y) in enumerate(mh):name('main_support_'+str(i),cut(cyl(x,y,54.55,2.5,42),cyl(x,y,54,1.6,44)))
name('main_controller',box(-25.3,-30.6,108.55,17.78,60.96,1.6));name('ring_controller',box(-17.78,-8.89,7.09,35.56,17.78,1.6))
name('main_usb',box(-20.5,-32.8,110.15,8,7.8,3.5));name('ring_usb',box(-18.68,-4.69,8.69,7.2,8,3.2))
tray=load(cad/'module-tray.step');bb=Bnd_Box();BRepBndLib.AddOptimal_s(tray,bb,False,False);name('module_tray',shift(tray,0,0,123.15-bb.CornerMin().Z()))
for i,(x,y) in enumerate(mh):name('tray_support_'+str(i),cut(cyl(x,y,98.15,2.75,25),cyl(x,y,98,1.6,26)))
# Solenoid body and the complete OEM 71.5mm axial allowance.
name('solenoid_body',box(53,-19.75,50,25,39.5,29))
name('solenoid_rear',cyl(65.5,-38.25,64.5,4,18.5,(0,1,0)))
# Nonconductive cradle with no reliance on blind M3 hole depth. Two 3mm tie straps.
cradle=cut(box(49.8,-15,48,31.4,30,2),cyl(48.844,-.711,47,4,5),box(42,-14.5,47,10.5,9,5),*[box(x,y,47,4,3,5) for x in [50.5,76] for y in [-13.5,10.5]])
cradle=fuse(cradle,box(49.8,-15,50,3,30,29),box(78.2,-15,50,3,30,29),box(78.2,-23,50,3,46,2.55))
cradle=cut(cradle,box(42,-14.5,47,10.5,9,6))
for y in [-20,0,20]:cradle=fuse(cradle,box(78.2,y-3,50,6.8,6,2.55))
for x,y in anchors[:3]:cradle=cut(cradle,cyl(x,y,49,1.6,7))
name('solenoid_cradle',cradle,True)
for i,y in enumerate([-12,12]):
 # 3mm nylon straps around X/Z cross section, modeled as tensioned belt envelopes.
 s=cut(box(51.5,y-1.5,48.5,28,3,32),box(53,y-2,50,25,4,29));name('coil_strap_'+str(i),s)
for i,y in enumerate([-12,12]):name('strap_lock_'+str(i),box(46,y-3,62,3.8,6,4))
# Roller bearings, 6mm shaft, D-flat cores, positive pulley + negative/positive 3mm shaft collars.
name('roller_shaft',cut(cyl(RX,-32,RZ,3,74,(0,1,0)),box(RX+2.4,-16,RZ-4,2,32,8),box(RX+2.5,25,RZ-4,2,13,8)))
for i,(y,length) in enumerate([(-26,3),(23,1.75)]):name('shaft_spacer_'+str(i),cut(cyl(RX,y,RZ,4,length,(0,1,0)),cyl(RX,y-.1,RZ,3.05,length+.2,(0,1,0))))
for i,y in enumerate([-23,18]):name('roller_bearing_'+str(i),cut(cyl(RX,y,RZ,6.5,5,(0,1,0)),cyl(RX,y-1,RZ,3,7,(0,1,0))))
for i,y in enumerate([-29,38.75]):name('shaft_collar_'+str(i),cut(cyl(RX,y,RZ,5,3,(0,1,0)),cyl(RX,y-1,RZ,3,5,(0,1,0))))
# Printed split-bearing blocks and a rear motor cage attach to carrier anchor pads.
for label,y in [('right',-25),('left',17)]:
 block=cut(box(RX-9,y,20.5,18,8,28.5),cyl(RX,y-1,RZ,6.55,10,(0,1,0)),box(RX-0.5,y-1,20,1,10,7.7))
 # Bearing seat supports only the outer ring. Slot and cross-clamp screw above bore.
 block=cut(block,cyl(RX-10,y+4,24,1.6,20,(1,0,0)))
 block=fuse(block,fuse(polyshape(LineString([(43,-12),(58,-12),(61,-21),(RX,-21)] if y<0 else [(43,15),(RX,15)]).buffer(3,cap_style=2,join_style=2),45,3),box(40,-15 if y<0 else 12,47,6,6,5.55)))
 block=cut(block,cyl(43,-12 if y<0 else 15,44,1.6,11))
 name('bearing_mount_'+label,block,True)
# Each core is keyed by 0.5mm D-flat on a 6mm shaft, with an M3 radial grub screw.
# Local axial coordinates for manufacture; assembly transform maps local +Z to body+Y.
core=cut(cyl(0,0,0,5,32),cut(cyl(0,0,-1,3.075,34),box(2.5,-4,-2,3,8,36)),cyl(-6,0,8,1.25,12,(1,0,0)),cyl(-6,0,24,1.25,12,(1,0,0)))
manufacture['roller_core']=core
for i,y in enumerate([-16]):
 core_a=shift(spin(core,(1,0,0),-90),RX,y,RZ);name('core_'+str(i),core_a)
 name('silicone_'+str(i),cut(cyl(RX,y,RZ,10,32,(0,1,0)),cyl(RX,y-.1,RZ,5,32.2,(0,1,0))))
# 25D motor and actual 14mm-wide pulley envelopes. Opposed hubs align grooves Y34..42.
name('dribbler_motor',cyl(MX,MY-63,MZ,12.5,63,(0,1,0)));name('motor_output',cyl(MX,MY,MZ,2,12.5,(0,1,0)))
name('motor_pulley',cut(cyl(MX,17.75,MZ,6.5,14,(0,1,0)),cyl(MX,16.75,MZ,2,16,(0,1,0))))
name('roller_pulley',cut(cyl(RX,24.75,RZ,6.5,14,(0,1,0)),cyl(RX,23.75,RZ,3,16,(0,1,0))))
# Conservative continuous belt envelope, 1.6mm thick, groove centerY38.
pitch=32/(2*math.pi);belt_outline=LineString([(MX,MZ),(RX,RZ)]).buffer(pitch+.8,cap_style=1,quad_segs=32).difference(LineString([(MX,MZ),(RX,RZ)]).buffer(pitch-.8,cap_style=1,quad_segs=32))
belt_z=polyshape(belt_outline,25.25,6);belt=spin(belt_z,(1,0,0),90);# transformed X,Y,Z -> X,-Z,Y
belt=shift(belt,0,56.5,0);name('belt',belt)
# Motor saddles, split upper bands, +/-1mm tension travel in slots.
for i,y in enumerate([-27,4]):
 cage=cut(cyl(MX,y-(2 if i==0 else 3),MZ,15.5,4 if i==0 else 6,(0,1,0)),cyl(MX,y-4,MZ,12.65,8,(0,1,0)))
 # Bridge attaches carrier to the outer side of saddle, clear of motor.
 footY=-32 if i==0 else 4
 cage=fuse(cage,beam((MX+8,y),(43,footY),6,61,3.5),box(40,footY-3,52.55,6,6,11.95))
 cage=cut(cage,polyshape(LineString([(42.5,footY),(43.5,footY)]).buffer(1.6,cap_style=1),52,14))
 # These are existing new carrier-free anchor holes, join to nearest carrier main mount.
 cage=fuse(cage,box(MX-6,y-3,MZ+12.5,12,6,5));cage=cut(cage,box(MX-.5,y-4,MZ+12.4,1,8,6),cyl(MX-7,y,MZ+14.5,1.6,14,(1,0,0)))
 name('motor_clamp_'+str(i),cage,True)
# Add matching carrier anchor tabs for motor cages, carried from main-hole rails.
extra=[LineString([(43,-32),(rh,-rh)]).buffer(3,cap_style=2),LineString([(43,4),(34.5,4),(34.5,rh),(rh,rh)]).buffer(3,cap_style=2),LineString([(34.5,15),(43,15)]).buffer(3,cap_style=2),LineString([(43,-32),(38,-32),(38,-12),(43,-12)]).buffer(3,cap_style=2)]
cp=unary_union([cp,*extra])
for y in [-32,-12,4,15]:cp=cp.difference(Point(43,y).buffer(1.6,quad_segs=24))
assert cp.geom_type=='Polygon' and cp.is_valid
carrier=polyshape(cp,52.55,2);fixed['carrier']=parts['carrier']=manufacture['carrier']=carrier;profiles['carrier']=(cp,2)
# Guard outside the belt face, offset2mm, with fastener ears at stationary bearing top.
guard_profile=LineString([(MX,MZ),(RX,RZ)]).buffer(pitch+1.8,quad_segs=32)
guard=shift(spin(polyshape(guard_profile,0,2),(1,0,0),90),0,42,0) # Y40..42
# Opening for shaft/collar; outer shell is removable before shaft access.
guard=cut(guard,cyl(RX,39,RZ,5.7,4,(0,1,0)))
# Mount ears and through holes; spacers stay outside motor and running belt.
for a,b in [((MX-4,MZ+5),(MX-12,MZ+10)),((RX-3,RZ+6),(RX+8,RZ+11))]:
 ear=LineString([a,b]).buffer(3.5,cap_style=1);guard=fuse(guard,shift(spin(polyshape(ear,0,2),(1,0,0),90),0,42,0))
for x,z in [(MX-12,MZ+10),(RX+8,RZ+11)]:guard=cut(guard,cyl(x,39,z,1.6,4,(0,1,0)))
guard=cut(guard,cyl(rh,rh,30,4.8,60),cyl(RX,39,RZ,5.7,4,(0,1,0)))
for a in [-135,-45,45,135]:
 dx,dy=math.cos(math.radians(a)),math.sin(math.radians(a));guard=cut(guard,cyl(60.5*dx,60.5*dy,19,20,25.4,(dx,dy,0)))
guard=cut(guard,polyshape(cp.buffer(.8),51.75,3.6))
# Folded return joins the cover across its carrier-clearance notch.
guard=fuse(guard,box(39.5,37,49,8.5,3.1,10))
guard=cut(guard,fuse(cyl(MX-12-.5,39,MZ+10,1.6,4,(0,1,0)),cyl(MX-12+.5,39,MZ+10,1.6,4,(0,1,0)),box(MX-12-.5,39,MZ+10-1.6,1,4,3.2)))
name('belt_guard',guard,True)
for n,x,y,z,length in [('motor',MX-12,7,MZ+10,33),('roller',RX+8,25,RZ+11,15)]:name('guard_spacer_'+n,cut(cyl(x,y,z,2.5,length,(0,1,0)),cyl(x,y-1,z,1.6,length+2,(0,1,0))))
n='motor_clamp_1';updated=cut(fuse(manufacture[n],cyl(MX-12,1,MZ+10,4,6,(0,1,0))),cyl(MX,0,MZ,12.65,8,(0,1,0)),cyl(MX-12,0,MZ+10,1.6,8,(0,1,0)));fixed[n]=parts[n]=manufacture[n]=updated
n='bearing_mount_left';updated=cut(fuse(manufacture[n],cyl(RX+8,17,RZ+11,4,8,(0,1,0))),cyl(RX+8,16,RZ+11,1.6,10,(0,1,0)));fixed[n]=parts[n]=manufacture[n]=updated

# Slider: 4mm ground rods and POM bushes, all below the roller.
for i,y in enumerate([-19,19]):name('kicker_guide_'+str(i),cyl(53,y,16,2,30,(1,0,0)))
# Guide supports hang from bearing blocks, attached behind and ahead of the carriage.
for i,y in enumerate([-19,19]):
 holder=fuse(box(53,y-4,11,5,8,10),box(74.5,y-4,11,8.5,8,10),beam((55,y),(58,-21 if y<0 else 21),5,21,4),beam((81,y),(73,-21 if y<0 else 21),5,21,4))
 holder=cut(holder,cyl(52,y,16,2.05,33,(1,0,0)))
 name('guide_holder_'+str(i),holder,True)
for i,label in enumerate(['right','left']):
 n='bearing_mount_'+label;guide='guide_holder_'+str(i);holder=fixed.pop(guide);parts.pop(guide);manufacture.pop(guide)
 merged=fuse(manufacture[n],holder)
 for x in [55,78]:merged=cut(merged,cyl(x,-19 if i==0 else 19,10,1.25,6))
 fixed[n]=parts[n]=manufacture[n]=merged
for i,y in enumerate([-19,19]):name('stop_pad_'+str(i),cut(box(74,y-4,11,.5,8,9.5),cyl(73.9,y,16,2.15,.7,(1,0,0))))
# Carriage at rest, exact5mm stroke, fork carries follower below bellcrank.
slider=fuse(box(58,-23,12,10,8,8),box(58,15,12,10,8,8),box(64,-23,12,5,46,8))
slider=cut(slider,*[cyl(57,y,16,2.15,13,(1,0,0)) for y in [-19,19]])
plate=box(71,-15,12,2,30,11);slider=fuse(slider,box(68,-15,12,3,30,8),plate)
# The blade in the central8mm drum gap transfers upper linkage force below the shaft.
blade=fuse(box(43,-24,18,4,8,70.5),box(43,-24,18.5,23,8,2));bridge=beam((45,-20),(FOLLOWER0,0),6,86.5,2)
slider=fuse(slider,blade,bridge);slider=cut(slider,cyl(FOLLOWER0,0,80,1.6,8))
# Correct follower Y=0 with nominal equal input/output arm offsetL.
manufacture['kicker_carriage']=slider
# Bellcrank laser-cut3mm aluminium, two 6.3mm radial slots and3mm pivot bush.
lever_poly=unary_union([Point(0,0).buffer(5,quad_segs=32),LineString([(0,0),(-28,0)]).buffer(4.75,cap_style=1),LineString([(0,0),(0,-28)]).buffer(4.75,cap_style=1)])
lever_poly=lever_poly.difference(Point(0,0).buffer(1.55,quad_segs=32))
for a,b in [((-16,0),(-26,0)),((0,-16),(0,-26))]:lever_poly=lever_poly.difference(LineString([a,b]).buffer(3.15,cap_style=1))
lever=polyshape(lever_poly,82.5,3);manufacture['bellcrank']=lever;profiles['bellcrank']=(lever_poly,3)
# Cantilever pivot mount attaches front carrier atY20, above moving lever.
foot=unary_union([Point(82,0).buffer(3,quad_segs=32),Point(82,20).buffer(3,quad_segs=32),LineString([(82,0),(85.5,6),(82,20)]).buffer(2,cap_style=2,join_style=2)])
pivot_mount=fuse(polyshape(foot,45,2),box(83.5,3,47,4,6,39.55),beam((85.5,6),(P[0],P[1]),5,86.55,2),cyl(P[0],P[1],86.55,4.5,2))
pivot_mount=cut(pivot_mount,cyl(P[0],P[1],85,1.35,5))
for y in [0,20]:pivot_mount=cut(pivot_mount,cyl(82,y,44,1.6,5))
name('pivot_mount',pivot_mount,True)
for i,y in enumerate([0,20]):name('pivot_base_spacer_'+str(i),cut(cyl(82,y,47,2.5,3),cyl(82,y,46,1.6,5)))
# Tool/nut access pockets on the printed front wall.
cradle=cut(cradle,cyl(48.844,-.711,47,4,7),cyl(82,0,54,3.3,5),cyl(82,0,47,2.8,3),cyl(82,20,47,2.8,3));fixed['solenoid_cradle']=parts['solenoid_cradle']=manufacture['solenoid_cradle']=cradle
name('pivot_pin',fuse(cyl(P[0],P[1],81.25,2.75,.75),cyl(P[0],P[1],82,1.5,4.55),cyl(P[0],P[1],86.55,1.25,5)))
for i,(z,h) in enumerate([(82,.5),(85.5,1)]):name('pivot_washer_'+str(i),cut(cyl(P[0],P[1],z,3.5,h),cyl(P[0],P[1],z-.1,1.6,h+.2)))
name('pivot_top_washer',cut(cyl(P[0],P[1],88.55,3,.5),cyl(P[0],P[1],88.45,1.35,.7)))
name('pivot_locknut',cut(cyl(P[0],P[1],89.05,2.9,2),cyl(P[0],P[1],88.95,1.25,2.2)))
# Input coupler is6mm extension inY and20mm drop, stops keep OEM clevis clear.
coupler=fuse(box(64,-1,62.5,3,9,4),box(64,5,62.5,3,3,16.5),cyl(65.5,6,77,3.5,2));coupler=cut(coupler,cyl(63,0,64.5,1.6,5,(1,0,0)),cyl(65.5,6,76,1.6,5));manufacture['clevis_coupler']=coupler
# Rotating parts/moving strokes supplied by pose() for checks and assembled exports.
def pose(stroke):
 angle=-math.degrees(math.atan2(INPUT_Y-stroke-P[1],L))
 return {'bellcrank':shift(spin(lever,(0,0,1),angle),*P,0),'kicker_carriage':shift(slider,stroke,0,0),'clevis_coupler':shift(coupler,0,29.25-stroke,0),'plunger':cyl(65.5,19.75-stroke,64.5,5.4,13.5,(0,1,0)),'clevis_pin':fuse(cyl(57.1,29.25-stroke,64.5,3,3,(1,0,0)),cyl(60.1,29.25-stroke,64.5,1.5,16,(1,0,0)),cyl(70.9,29.25-stroke,64.5,3,2.4,(1,0,0))),'input_follower':cyl(65.5,INPUT_Y-stroke,82.75,3,2.5),'input_pin':fuse(cyl(65.5,INPUT_Y-stroke,74,3,3),cyl(65.5,INPUT_Y-stroke,77,1.5,12),cyl(65.5,INPUT_Y-stroke,79,2,3.75),cyl(65.5,INPUT_Y-stroke,85.25,3,1.8)),'output_pin':fuse(cyl(FOLLOWER0+stroke,0,88.5,3,3),cyl(FOLLOWER0+stroke,0,80.5,1.5,8),cyl(FOLLOWER0+stroke,0,85.25,2,1.25),cyl(FOLLOWER0+stroke,0,80.95,3,1.8)),'rear_plunger':cyl(65.5,-38.25-stroke,64.5,4,18.5+stroke,(0,1,0)),'output_follower':cyl(FOLLOWER0+stroke,0,82.75,3,2.5)}
# Hard stops at5mm, adjustable shim pack; restrained return spring is OEM solenoid.
# Stops are the rear/front faces of guide holders at58 and74mm:5mm carriage travel.
# Breakbeam bracket and conservative3mm head allowances across the intake.
for i,sign in enumerate([-1,1]):
 bracket=fuse(box(75.5,sign*29-3,17,4,6,8),beam((76,sign*30),(67,sign*30),4,22,3));bracket=cut(bracket,cyl(78,sign*29-4,21.35,1.6,8,(0,1,0)));name('beam_bracket_'+str(i),bracket,True)
 name('beam_head_'+str(i),cyl(78,-34 if sign<0 else 24,21.35,1.5,10,(0,1,0)))
# Mould halves: print tooling, cast two20mm sleeves; do not print silicone surfaces.
for side in [0,1]:
 mold=box(-15,-15,0,30,15,44) if side==0 else box(-15,0,0,30,15,44)
 mold=cut(mold,cyl(0,0,6,10,32),cyl(0,0,-1,3,46),cyl(7.5,0,37,2,8),cyl(-7.5,0,37,.75,8))
 for x in [-12,12]:
  for z in [3,41]:mold=cut(mold,cyl(x,-16,z,1.6,32,(0,1,0)))
 for z in [14,30]:mold=cut(mold,cyl(-16,0,z,1.6,12,(1,0,0)))
 manufacture['roller_mould_'+str(side)]=mold
fastener_owner={}
def fastener(n,sh,owners):
 name(n,sh);fastener_owner[n]=owners
for i,(cy,owner) in enumerate([(-32,'motor_clamp_0'),(4,'motor_clamp_1')]):
 sh=fuse(cyl(43,cy,49.55,3,3),cyl(43,cy,52.55,1.5,20),cyl(43,cy,64.5,3,2.4));fastener('motor_mount_bolt_'+str(i),sh,['carrier',owner])
for i,(cy,owner) in enumerate([(-12,'bearing_mount_right'),(15,'bearing_mount_left')]):
 sh=fuse(cyl(43,cy,55.05,3,3),cyl(43,cy,39.05,1.5,16),cyl(43,cy,42.6,3,2.4));fastener('bearing_mount_bolt_'+str(i),sh,['carrier',owner])
for i,(cy,owner) in enumerate([(-21,'bearing_mount_right'),(21,'bearing_mount_left')]):
 sh=fuse(cyl(RX-12,cy,24,3,3,(1,0,0)),cyl(RX-9,cy,24,1.5,25,(1,0,0)),cyl(RX+9,cy,24,3,2.4,(1,0,0)));fastener('bearing_clamp_bolt_'+str(i),sh,[owner])
for i,(cy,owner) in enumerate([(-27,'motor_clamp_0'),(4,'motor_clamp_1')]):
 sh=fuse(cyl(MX-9,cy,MZ+14.5,3,3,(1,0,0)),cyl(MX-6,cy,MZ+14.5,1.5,20,(1,0,0)),cyl(MX+6,cy,MZ+14.5,3,2.4,(1,0,0)));fastener('motor_clamp_bolt_'+str(i),sh,[owner])
for i,cy in enumerate([0,20]):
 sh=fuse(cyl(82,cy,42,3,3),cyl(82,cy,45,1.5,14),cyl(82,cy,54.55,3,2.4));fastener('coil_pivot_bolt_'+str(i),sh,['carrier','pivot_mount','solenoid_cradle','pivot_base_spacer_'+str(i)])
sh=fuse(cyl(82,-20,47,3,3),cyl(82,-20,50,1.5,10),cyl(82,-20,54.55,3,2.4));fastener('coil_mount_bolt',sh,['carrier','solenoid_cradle'])
for label,x,z,bolt_length,owner in [('motor',MX-12,MZ+10,45,'motor_clamp_1'),('roller',RX+8,RZ+11,30,'bearing_mount_left')]:
 sh=fuse(cyl(x,42,z,2.75 if label=='roller' else 3,1.3 if label=='roller' else 3,(0,1,0)),cyl(x,42-bolt_length,z,1.5,bolt_length,(0,1,0)),cyl(x,1-2.4 if label=='motor' else 17-2.4,z,3,2.4,(0,1,0)));fastener('guard_bolt_'+label,sh,['belt_guard','guard_spacer_'+label,owner])
# Reserved harness lanes, not fabricated parts. Final tinned tails start1mm above pad planes.
name('route_coil',route_volume([(73.5,-23,64.5),(75,-25,85),(81,-9,85),(81,-9,116),(67.8,18,116)],1.2,[((75,-25,85),5),((81,-9,116),5)]))
for i,x in enumerate([64.8,70.8]):name('route_coil_tail_'+str(i),route_volume([(67.8,18,116),(x,18,99.15)],.8))
name('route_motor',route_volume([(MX,-50,MZ),(20,-79.5,88),(20,-79.5,116),(5,-58,116),(3.8,-36,116)],3,[((20,-79.5,88),7),((20,-79.5,116),7)]))
for i,(x,y) in enumerate([(0,-31.8),(7.6,-31.8),(0,-40),(2.54,-40),(5.08,-40),(7.62,-40)]):name('route_motor_tail_'+str(i),route_volume([(3.8,-36,116),(x,y,99.15)],.6 if i>1 else .8))
params['coil_box']=[53,-19.75,50,25,39.5,29];params['coil_axis']=[65.5,0,64.5];params['pivot']=[*P,84]
# Controlled custom shafts/pins/spacers have manufacturing files as well as envelopes.
for n in ['roller_shaft','pivot_pin','shaft_spacer_0','shaft_spacer_1','guard_spacer_motor','guard_spacer_roller','pivot_base_spacer_0','pivot_base_spacer_1','pivot_washer_0','pivot_washer_1']:manufacture[n]=fixed[n]
for n,x,y,z,h in [('follower_spacer_input',65.5,INPUT_Y,79,3.75),('follower_spacer_output',FOLLOWER0,0,85.25,1.25)]:manufacture[n]=cut(cyl(x,y,z,2,h),cyl(x,y,z-.1,1.6,h+.2))
# Exports: portable manufacturing parts and assembly, generated after collision acceptance.
from OCP.TopExp import TopExp_Explorer
from OCP.TopAbs import TopAbs_SOLID
from OCP.BRepBndLib import BRepBndLib
from OCP.Bnd import Bnd_Box
for n,sh in manufacture.items():
 assert BRepCheck_Analyzer(sh).IsValid(),n
 ex=TopExp_Explorer(sh,TopAbs_SOLID);count=0
 while ex.More():count+=1;ex.Next()
 assert count==1,(n,count)
 save(sh,mech/(n+'.step'));BRepMesh_IncrementalMesh(sh,.08,False,.25,True).Perform();writer=StlAPI_Writer();writer.ASCIIMode=False;assert writer.Write(sh,str(mech/(n+'.stl')))
for n,(p,thickness) in profiles.items():
 lines=['0','SECTION','2','HEADER','9','$INSUNITS','70','4','0','ENDSEC','0','SECTION','2','ENTITIES']
 for ring in [p.exterior,*p.interiors]:
  xy=list(ring.coords)[:-1];lines+=['0','LWPOLYLINE','8','CUT','90',str(len(xy)),'70','1']
  for x,y in xy:lines+=['10',str(x),'20',str(y)]
 lines+=['0','ENDSEC','0','EOF'];(mech/(n+'.dxf')).write_text('\n'.join(lines)+'\n')
for n,sh in fixed.items():save(sh,mech/('check-'+n+'.step'))
for n,sh in pose(0).items():save(sh,mech/('check-'+n+'.step'))
# Existing file paths are kept current; large alternative complete assemblies are not duplicated.
mechanical={n:sh for n,sh in fixed.items() if n not in ['main_pcb','line_pcb','main_controller','ring_controller'] and not n.startswith(('drive_','ring_support_','main_support_','route_','tray_')) and n not in ['module_tray','main_usb','ring_usb']}
save(compound([s for n,s in fixed.items() if not n.startswith('route_')]+list(pose(0).values())),cad/'drive-layout-study.step')
save(compound([s for n,s in fixed.items() if n.startswith('route_')]),cad/'harness-clearance.step')
save(compound([*mechanical.values(),*pose(0).values()]),cad/'ball-actuation-study.step')
save(compound([*mechanical.values(),*pose(5).values()]),cad/'ball-actuation-extended.step')
save(manufacture['carrier'],cad/'carrier.step')
params['follower_x_rest']=FOLLOWER0;params['angle_rest']=A0;params['angle_fired']=A1;params['manufactured_parts']=list(manufacture)
(r/'checks/mechanism-parameters.json').write_text(json.dumps(params,indent=2)+'\n')
print('Generated',len(manufacture),'valid single-solid manufacturing parts',flush=True)
