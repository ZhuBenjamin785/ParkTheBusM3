"""Read-only check of exported mechanical STEP parts. Requires OCP and Shapely.
Outputs in checks/. Samples5mm travel at0.1mm intervals; source dimensions are
independently reconciled with linkage mathematics. Not a physical test or FEA.
"""
from pathlib import Path
import sys,json,math,itertools,hashlib
r=Path(__file__).resolve().parents[1];sys.path.insert(0,str(r/'cad/mechanism/source'))
from geometry import *
from OCP.Bnd import Bnd_Box
from OCP.BRepBndLib import BRepBndLib
from OCP.BRepMesh import BRepMesh_IncrementalMesh
from OCP.TopExp import TopExp_Explorer
from OCP.TopAbs import TopAbs_FACE,TopAbs_SOLID
from OCP.TopoDS import TopoDS
from OCP.TopLoc import TopLoc_Location
from OCP.BRep import BRep_Tool
meta=json.loads((r/'checks/mechanical-models.json').read_text());p=json.loads((r/'checks/mechanism-parameters.json').read_text());folder=r/'cad/mechanism'
for file,h in meta['hashes'].items():assert hashlib.sha256((r/file).read_bytes()).hexdigest()==h,file
fixed={n:load(folder/('check-'+n+'.step')) for n in meta['fixed']};rest={n:load(folder/('check-'+n+'.step')) for n in meta['moving']};ignore={tuple(x) for x in meta['mating_pairs']}
print('Loaded100 exported component envelopes',flush=True)
pivot=p['pivot'];inputx=p['coil_axis'][0];arm=pivot[0]-inputx;initial=p['input_y']-pivot[1];a0=-math.degrees(math.atan2(initial,arm));assert abs(a0-p['angle_rest'])<1e-8
assert abs(p['follower_x_rest']-(pivot[0]-initial))<1e-8
assert abs(2*p['belt_center']+2*p['pulley_teeth']-p['belt_length'])<1e-8
assert abs(math.dist((p['motor_x'],p['motor_z']),(p['roller_x'],p['roller_z']))-p['belt_center'])<1e-8

def pose(stroke):
 out={}
 for n,s in rest.items():
  if n=='bellcrank':out[n]=spin(s,(0,0,1),-math.degrees(math.atan2(initial-stroke,arm))-a0,(pivot[0],pivot[1],0))
  elif n in ['kicker_carriage','output_follower','output_pin']:out[n]=shift(s,stroke,0,0)
  elif n=='rear_plunger':out[n]=cyl(65.5,-38.25-stroke,64.5,4,18.5+stroke,(0,1,0))
  else:out[n]=shift(s,0,-stroke,0)
 return out

def bounds(s):
 b=Bnd_Box();BRepBndLib.AddOptimal_s(s,b,False,False);a,c=b.CornerMin(),b.CornerMax();return (a.X(),a.Y(),a.Z(),c.X(),c.Y(),c.Z())
def near(a,b,gap=0):return all(a[i]<=b[i+3]+gap+1e-7 and b[i]<=a[i+3]+gap+1e-7 for i in range(3))
solid_cache={}
def solids(s):
 key=id(s)
 if key not in solid_cache:
  ex=TopExp_Explorer(s,TopAbs_SOLID);items=[]
  while ex.More():
   q=ex.Current();items.append((q,bounds(q)));ex.Next()
  # Keep parent references alive: Python may otherwise reuse an id between poses.
  solid_cache[key]=(s,items)
 return solid_cache[key][1]
raw_overlap=overlap;raw_distance=distance
def overlap(a,b):
 return sum(raw_overlap(x,y) for x,xb in solids(a) for y,yb in solids(b) if near(xb,yb))
def distance(a,b):
 # Only the0.6mm-near cases are used; distant solid pairs cannot affect them.
 return min([raw_distance(x,y) for x,xb in solids(a) for y,yb in solids(b) if near(xb,yb,.6)] or [1.0])
fixed_b={n:bounds(s) for n,s in fixed.items()};collisions=[];contact=[];small=[];tested=0;disttested=0
for n in p['manufactured_parts']:
 sh=load(folder/(n+'.step'));assert BRepCheck_Analyzer(sh).IsValid(),n
 ex=TopExp_Explorer(sh,TopAbs_SOLID);count=0
 while ex.More():count+=1;ex.Next()
 assert count==1,(n,count)
print('Manufactured solids valid; checking fixed pairs',flush=True)
# Unlike the development screen, this checks retained drive/PCB/support pairs too.
for a,b in itertools.combinations(fixed,2):
 if tuple(sorted((a,b))) in ignore:continue
 if not near(fixed_b[a],fixed_b[b]):continue
 print('Fixed candidate',a,b,flush=True);tested+=1;v=overlap(fixed[a],fixed[b])
 if v>1e-5:collisions.append(['fixed',a,b,v])
print('Fixed-part checks completed; checking51 travel positions',flush=True)
travel_shapes=[]
for step in range(51):
 if step%10==0:print('Travel position',step,'of50',flush=True)
 stroke=step/10;moving=pose(stroke);travel_shapes.extend((str(step)+'_'+n,s) for n,s in moving.items());things={**fixed,**moving};bb={**fixed_b,**{n:bounds(s) for n,s in moving.items()}}
 for a in moving:
  for b in things:
   if a==b or b in moving and a>b or tuple(sorted((a,b))) in ignore:continue
   if not near(bb[a],bb[b],.6):continue

   if step==0:print('Motion candidate',a,b,flush=True)
   disttested+=1;d=math.sqrt(sum(max(bb[a][i]-bb[b][i+3],bb[b][i]-bb[a][i+3],0)**2 for i in range(3)))
   if d<.15:small.append([stroke,a,b,round(d,5)])
   if near(bb[a],bb[b]):
    tested+=1;v=overlap(things[a],things[b])
    if v>1e-5:collisions.append([stroke,a,b,round(v,6)])
# Tessellated radial bound at0.03mm deflection, with0.05mm allowance.
radial=0;zmin=1e9;zmax=-1e9;front=-1e9;limiting=''
for n,s in list(fixed.items())+travel_shapes:
 bb=bounds(s);zmin=min(zmin,bb[2]);zmax=max(zmax,bb[5]);front=max(front,bb[3])
 BRepMesh_IncrementalMesh(s,.03,False,.1,True).Perform();ex=TopExp_Explorer(s,TopAbs_FACE)
 while ex.More():
  face=TopoDS.Face(ex.Current());loc=TopLoc_Location();tri=BRep_Tool.Triangulation_s(face,loc)
  if tri:
   tr=loc.Transformation()
   for k in range(1,tri.NbNodes()+1):
    q=tri.Node(k).Transformed(tr);rr=math.hypot(q.X(),q.Y())
    if rr>radial:radial=rr;limiting=n
  ex.Next()
ball=p['ball_center'];capture=front-(ball[0]-21.35);preload=10+21.35-math.hypot(ball[0]-p['roller_x'],ball[2]-p['roller_z'])
# Source/PCB/fab identity is checked separately by run-kicad and run-integration.
report={'date':'2026-12-17','physical_testing':False,'travel_mm':5,'sample_step_mm':.1,'poses':51,'broadphase_selected_volume_checks':tested,'bbox_gap_screens':disttested,'unintended_intersections':collisions,'mating_pairs':meta['mating_pairs'],'small_bbox_gap_samples_not_exact_clearance':small,'radial_max_plus_mesh_allowance_mm':round(radial+.05,4),'radial_limiting_part':limiting,'z_min_mm':round(zmin,4),'z_max_mm':round(zmax,4),'conservative_capture_mm':round(capture,4),'nominal_ball_diameter_mm':42.7,'nominal_roller_preload_mm':round(preload,4),'scope':'Complete modeled mechanism including pulleys, bearings, guard, hard stops, source solenoid body/extensions, standard fastener envelopes and PCB/drive/controller/tray envelopes. Incoming-part tolerances, optics/battery/chassis details, force/heat/retention remain physical acceptance. Near-pair gap values are AABB lower bounds, not exact minimum clearances. Sampling is not a proof of arbitrary deformation or every possible intermediate fault.'}
(r/'checks/Mechanical-checks.json').write_text(json.dumps(report,indent=2)+'\n')
print('Mechanical travel:51 poses,',tested,'selected interference checks;',len(collisions),'unintended overlaps')
print('Radial bound %.3f mm; height %.3f mm; conservative capture %.3f mm; nominal preload %.3f mm'%(radial+.05,zmax,capture,preload))
assert radial+.05<90,(radial,limiting);assert zmin>=-1e-6 and zmax<180,(zmin,zmax);assert 0<capture<15,capture;assert 0<preload<1,preload
assert not collisions,collisions
