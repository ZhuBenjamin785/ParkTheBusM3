from OCP.gp import gp_Pnt,gp_Trsf,gp_Vec,gp_Ax2,gp_Dir,gp_Ax1
from OCP.BRepBuilderAPI import BRepBuilderAPI_Transform,BRepBuilderAPI_MakePolygon,BRepBuilderAPI_MakeFace
from OCP.BRepPrimAPI import BRepPrimAPI_MakeCylinder,BRepPrimAPI_MakeBox,BRepPrimAPI_MakePrism
from OCP.BRepAlgoAPI import BRepAlgoAPI_Fuse,BRepAlgoAPI_Cut,BRepAlgoAPI_Common
from OCP.BRepExtrema import BRepExtrema_DistShapeShape
from OCP.STEPControl import STEPControl_Reader,STEPControl_Writer,STEPControl_AsIs
from OCP.IFSelect import IFSelect_RetDone
from OCP.BRepGProp import BRepGProp
from OCP.GProp import GProp_GProps
from OCP.BRep import BRep_Builder
from OCP.TopoDS import TopoDS_Compound
from OCP.BRepCheck import BRepCheck_Analyzer
import math

def shift(sh,x=0,y=0,z=0):
 t=gp_Trsf();t.SetTranslation(gp_Vec(x,y,z));return BRepBuilderAPI_Transform(sh,t,True).Shape()
def spin(sh,axis,angle,origin=(0,0,0)):
 t=gp_Trsf();t.SetRotation(gp_Ax1(gp_Pnt(*origin),gp_Dir(*axis)),math.radians(angle));return BRepBuilderAPI_Transform(sh,t,True).Shape()
def box(x,y,z,dx,dy,dz):return shift(BRepPrimAPI_MakeBox(dx,dy,dz).Shape(),x,y,z)
def cyl(x,y,z,r,h,axis=(0,0,1)):return BRepPrimAPI_MakeCylinder(gp_Ax2(gp_Pnt(x,y,z),gp_Dir(*axis)),r,h).Shape()
def fuse(*shapes):
 s=shapes[0]
 for a in shapes[1:]:s=BRepAlgoAPI_Fuse(s,a).Shape()
 return s
def cut(a,*shapes):
 for s in shapes:a=BRepAlgoAPI_Cut(a,s).Shape()
 return a
def compound(shapes):
 c=TopoDS_Compound();b=BRep_Builder();b.MakeCompound(c)
 for s in shapes:b.Add(c,s)
 return c
def volume(s):
 p=GProp_GProps();BRepGProp.VolumeProperties_s(s,p);return abs(p.Mass())
def overlap(a,b):return volume(BRepAlgoAPI_Common(a,b).Shape())
def distance(a,b):
 d=BRepExtrema_DistShapeShape(a,b);d.Perform();assert d.IsDone();return d.Value()
def load(path):
 r=STEPControl_Reader();assert r.ReadFile(str(path))==IFSelect_RetDone;r.TransferRoots();return r.OneShape()
def save(s,path):
 assert BRepCheck_Analyzer(s).IsValid(),str(path)
 w=STEPControl_Writer();w.Transfer(s,STEPControl_AsIs);assert w.Write(str(path))==IFSelect_RetDone

def drive():
 out=[]
 for a in [-135,-45,45,135]:
  dx,dy=math.cos(math.radians(a)),math.sin(math.radians(a));axis=(dx,dy,0)
  out.append(compound([cyl(rad*dx,rad*dy,19,r,l,axis) for rad,l,r in [(19.5,41,10),(13.5,6,5),(61.5,23.4,19),(60.5,18,2)]]))
 return out

def route_volume(points,radius,bends=()):
 from OCP.BRepPrimAPI import BRepPrimAPI_MakeSphere
 shapes=[]
 for a,b in zip(points,points[1:]):
  delta=tuple(b[i]-a[i] for i in range(3));length=math.sqrt(sum(v*v for v in delta));shapes.append(cyl(*a,radius,length,delta))
 for pt in points:shapes.append(BRepPrimAPI_MakeSphere(gp_Pnt(*pt),radius).Shape())
 for pt,rad in bends:shapes.append(BRepPrimAPI_MakeSphere(gp_Pnt(*pt),rad).Shape())
 return compound(shapes)
