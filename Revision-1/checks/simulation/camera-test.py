"""Synthetic OpenMV 5.x attribute blobs and wire format, using the camera's own functions."""
import runpy
import sys
import types
from pathlib import Path
from types import SimpleNamespace
import struct

sys.modules["csi"] = types.ModuleType("csi")
sys.modules["machine"] = SimpleNamespace(UART=None)
cam = runpy.run_path(str(Path(__file__).resolve().parents[2] / "firmware/OpenMV/main.py"))
def blob(code, x, y, count):
    return SimpleNamespace(code=code,x=x-5,y=y-5,w=11,h=11,cx=x,cy=y,pixels=count)
class Frame:
    def find_blobs(self, thresholds, **kwargs):
        assert len(thresholds)==3 and not kwargs["merge"]
        return [blob(1,7,6,120),blob(1,240,120,92),blob(1,200,120,20),
                blob(2,160,40,50),blob(4,240,120,25),blob(3,100,110,100)]
targets=cam["observations"](Frame())
assert targets[0].cx==240 and targets[1].cy==40 and targets[2] is None
data=b"".join(cam["packet"](0xb6+i,231,target) for i,target in enumerate(targets))
assert len(data)==27
for i,expected in enumerate([(240,120,92),(160,40,50),(65535,65535,0)]):
    part=data[9*i:9*i+9]
    assert struct.unpack(">BBHHH",part[:8])==(182+i,231,*expected)
    dividend=int.from_bytes(part,"big")
    while dividend.bit_length()>=9:
        dividend ^= 0x107 << (dividend.bit_length()-9)
    assert not dividend
print("OpenMV mask, goal and ball selection, absence markers and wire CRC passed")

class EndTest(Exception):pass
class Sensor:
    def reset(self): self.stage=1
    def pixformat(self,n): assert self.stage==1 and n==1;self.stage=2
    def framesize(self,n): assert self.stage==2 and n==2;self.stage=3
    def snapshot(self,**kw):
        if self.stage==3:
            assert kw==dict(time=1500)
            self.stage=4
            return
        assert self.stage==4 and not kw
        return Frame()
class Tx:
    def __init__(self,n,baudrate):assert (n,baudrate)==(3,115200)
    def write(self,buf):
        assert buf==b''.join(cam['packet'](182+i,0,t) for i,t in enumerate(targets))
        raise EndTest
cam['run'].__globals__.update(UART=Tx,csi=SimpleNamespace(CSI=Sensor,RGB565=1,QVGA=2))
try:cam['run']()
except EndTest:print('Simulated N6 initialization and UART3 frame passed')

front = runpy.run_path(str(Path(__file__).resolve().parents[2] / "firmware/OpenMV/front.py"))
assert front["in_field"](blob(1,160,160,50))
assert not front["in_field"](blob(1,160,40,50))
assert len(front["packet"](0xb6,0,None))==9
print("Front camera ROI exclusion and packet compatibility passed")
