"""Read-only exported-envelope checks at both motor adjustment endpoints.
These geometric checks do not specify acceptable belt tension or bearing load.
"""
from pathlib import Path
import sys,json,math,itertools
r=Path(__file__).resolve().parents[1];sys.path.insert(0,str(r/'cad/mechanism/source'))
from geometry import *
from shapely.geometry import LineString
from OCP.Bnd import Bnd_Box
from OCP.BRepBndLib import BRepBndLib
m=json.loads((r/'checks/mechanical-models.json').read_text());p=json.loads((r/'checks/mechanism-parameters.json').read_text());folder=r/'cad/mechanism'
fixed={n:load(folder/('check-'+n+'.step')) for n in m['fixed']};rest={n:load(folder/('check-'+n+'.step')) for n in m['moving']};ignore={tuple(q) for q in m['mating_pairs']}
def bounds(s):
 b=Bnd_Box();BRepBndLib.AddOptimal_s(s,b,False,False);a,c=b.CornerMin(),b.CornerMax();return [a.X(),a.Y(),a.Z(),c.X(),c.Y(),c.Z()]
def nearby(a,b):return all(a[i]<=b[i+3]+1e-7 and b[i]<=a[i+3]+1e-7 for i in range(3))
def belt_at(dx):
 line=LineString([(p['motor_x']+dx,p['motor_z']),(p['roller_x'],p['roller_z'])]);pitch=32/(2*math.pi);poly=line.buffer(pitch+.8,quad_segs=32).difference(line.buffer(pitch-.8,quad_segs=32))
 def wire(coords):
  q=BRepBuilderAPI_MakePolygon()
  for x,z in list(coords)[:-1]:q.Add(gp_Pnt(x,z,25.25))
  q.Close();return q.Wire()
 f=BRepBuilderAPI_MakeFace(wire(poly.exterior.coords))
 for h in poly.interiors:f.Add(wire(h.coords))
 return shift(spin(BRepPrimAPI_MakePrism(f.Face(),gp_Vec(0,0,6)).Shape(),(1,0,0),90),0,56.5,0)
def pose(st):
 out={};arm=p['pivot'][0]-p['coil_axis'][0];initial=p['input_y']-p['pivot'][1]
 for n,s in rest.items():
  if n=='bellcrank':out[n]=spin(s,(0,0,1),-math.degrees(math.atan2(initial-st,arm))-p['angle_rest'],(p['pivot'][0],p['pivot'][1],0))
  elif n in ['kicker_carriage','output_follower','output_pin']:out[n]=shift(s,st,0,0)
  elif n=='rear_plunger':out[n]=cyl(65.5,-38.25-st,64.5,4,18.5+st,(0,1,0))
  else:out[n]=shift(s,0,-st,0)
 return out
adjust={'dribbler_motor','motor_output','motor_pulley','motor_clamp_0','motor_clamp_1','motor_clamp_bolt_0','motor_clamp_bolt_1','guard_spacer_motor','guard_bolt_motor','belt'}
hits=[];tested=0;centres=[]
for dx in [-.5,.5]:
 f={n:shift(s,dx,0,0) if n in adjust and n!='belt' else s for n,s in fixed.items()};f['belt']=belt_at(dx)
 centres.append(math.hypot(p['roller_x']-p['motor_x']-dx,p['roller_z']-p['motor_z']))
 for st in [0,2.5,5]:
  allsh={**f,**pose(st)};bb={n:bounds(s) for n,s in allsh.items()}
  for a,b in itertools.combinations(allsh,2):
   if not (a in adjust or b in adjust) or tuple(sorted((a,b))) in ignore or not nearby(bb[a],bb[b]):continue
   tested+=1;v=overlap(allsh[a],allsh[b])
   if v>1e-5:hits.append([dx,st,a,b,v])
report={'date':'2026-12-17','motor_x_offsets_mm':[-.5,.5],'kicker_strokes_mm':[0,2.5,5],'selected_volume_checks':tested,'unintended_intersections':hits,'centre_distance_endpoints_mm':centres,'required_pitch_lengths_mm':[2*c+32 for c in centres],'scope':'Actual exported motor cages, pulleys, guard spacer/bolt and regenerated belt envelopes against all modeled parts. Fixed motor-mount bolts stay in the carrier holes while cages slide. Belt stiffness/tension/length tolerances and usable adjustment require the purchased belt specification and first article.'}
(r/'checks/Tension-checks.json').write_text(json.dumps(report,indent=2)+'\n');print(tested,'selected endpoint checks;',len(hits),'unintended overlaps');assert not hits,hits
