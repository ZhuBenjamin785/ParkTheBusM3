"""Independent actuation pin, tolerance, state-logic and firmware provenance checks.
Digital contracts only; these do not simulate electromagnetic/thermal/mechanical hardware.
"""
from pathlib import Path
import csv,json,math,hashlib,itertools,random,xml.etree.ElementTree as ET
r=Path(__file__).resolve().parents[1];t=ET.parse(r/'checks/main-control-netlist.xml');nodes={(p.get('ref'),p.get('pin')):('' if n.get('name').startswith('unconnected-') else n.get('name')) for n in t.findall('.//nets/net') for p in n.findall('node')};components={p.get('ref'):p.findtext('value') for p in t.findall('.//components/comp')};notes=[]
def pins(ref,ls):assert [nodes.get((ref,str(i)),'') for i in range(1,len(ls)+1)]==ls,ref
pins('U25',['GND','KS_SW','KS_PACK','KS_FB','KS_BUCK_EN','KS_BOOT'])
pins('U26',['KS_PWM','3V3','KS_ARM_CMD','GPIO4','VREF','KS_CS','GND','KS_COIL_A','GND','KS_COIL_B','KS_9V','KS_VCP','KS_CPH','KS_CPL','GND','GND','GND'])
pins('U27',['KICK_REQUEST','GND','KS_SET50','KS_DIV50','3V3','KS_50MS'])
pins('U28',['KICK_REQUEST','GND','KS_SET1S','KS_DIV1S','3V3','KS_BUSY'])
pins('U29',['KICK_REQUEST','KS_NOT_BUSY','','GND','KS_ACCEPT','GPIO3','3V3','3V3'])
pins('U30',['','KS_BUSY','GND','KS_NOT_BUSY','3V3'])
pins('U31',['KS_ACCEPT','GND','KS_50MS','KS_PWM','3V3','KS_BUSY'])
pins('U32',['KS_ARM_SWITCH','GND','CHARGE_ENABLE','KS_ARM_CMD','3V3','DRIVE_ENABLE'])
pins('U33',['GPIO3','GND','KS_ARM_CMD','','KS_SENSE','3V3'])
pins('U34',['KS_ARM_SWITCH','CHARGE_ENABLE','GND','KS_BUCK_EN','3V3'])
pins('D11',['KS_9V','GND']);pins('D13',['KS_PACK','GND']);pins('D12',['KS_COIL_A','KS_COIL_B'])
pins('J48',['KS_PACK','GND']);pins('J49',['KS_COIL_A','KS_COIL_B']);pins('J50',['3V3','KS_ARM_SWITCH']);pins('J51',['GND','KS_CS','GPIO3','GPIO4'])
assert nodes['U9','16']=='3V3' and nodes['U9','1']=='M5_PWM' and nodes['U9','2']=='M5_DIR'
assert components['R49']=='107k 1%' and components['R50']=='7k15 1%' and components['R61']=='187k 1%'
assert all('LTC6993' in components[x] and '-1' in components[x] for x in ['U27','U28'])
notes.append('Actual netlist: buck, PH polarity/flyback, non-retriggerable timers, DFF pinout/clear, series gates, supervisor, ARM and diagnostic pin contracts passed; U9 PWM mode retained MCU assignments.')
rails=[v*(1+hi/lo) for v,hi,lo in itertools.product([.581,.611],[107000*.99,107000*1.01],[7150*.99,7150*1.01])]
assert 9<min(rails)<max(rails)<10
ready=[v*(1+hi/lo) for v,hi,lo in itertools.product([.399,.411],[187000*.99,187000*1.01],[10000*.99,10000*1.01])];assert max(ready)<min(rails)
notes.append('Independent corners: output %.3f..%.3f V; READY threshold %.3f..%.3f V, below output minimum. Input dropout/ripple require measurement.'%(min(rails),max(rails),min(ready),max(ready)))
t50=4096*604000/50000*1e-6;tbusy=262144*191000/50000*1e-6
assert .049<t50<.05 and 1<tbusy<1.01
notes.append('Timer nominal %.5f ms / %.6f s; conservative +/-3.1%% screen %.3f..%.3f ms and %.3f..%.3f s. Worst normal duty %.2f%%.'%(t50*1000,tbusy,t50*.969*1000,t50*1.031*1000,tbusy*.969,tbusy*1.031,100*t50*1.031/(tbusy*.969)))
discharge=2200*1.01*(144e-6*1.2)*math.log(max(rails));energy=.5*144e-6*1.2*max(rails)**2
assert discharge<.9
notes.append('Nominal current trip %.3f A; scope scale %.4f V/A. RC discharge <%.3f s to 1V under stated +20%% cap/+1%% resistor model; max stored energy %.3f J. Not physical waveform/thermal evidence.'%(1.1/(.00045*2490),.00045*2490,discharge,energy))
# Independent discrete model of the intended logic, adversarial raw request and permission order.
# 1 ms steps, not an IC timing/propagation/startup simulation.
rng=random.Random(20261216);last=False;accept=False;shortUntil=busyUntil=-1;runStart=None;maxRun=0;lastRise=-10000;permitted=False
for ms in range(1000000):
 req=(rng.random()<.005) if ms%10000<5000 else (ms%10000<9800)
 permission=rng.random()>.01
 if not permission:accept=False
 if req and not last:
  wasBusy=ms<busyUntil
  if permission:accept=not wasBusy
  if ms>=shortUntil:shortUntil=ms+50
  if not wasBusy:busyUntil=ms+1000
 pwm=permission and accept and ms<shortUntil and ms<busyUntil
 if pwm and runStart is None:runStart=ms;assert ms-lastRise>=1000;lastRise=ms
 if not pwm and runStart is not None:maxRun=max(maxRun,ms-runStart);assert ms-runStart<=50;runStart=None
 last=req
notes.append('1,000,000-step seeded intended-logic model: held-high requests, rapid edges and permission interruption never extend a normal pulse beyond 50 ms or accept another within 1 s. Not transistor/analog fault simulation.')
# Exact source provenance is recorded beside the two built HEX images.
manifest=json.loads((r/'checks/firmware-provenance.json').read_text())
for name,h in manifest['files'].items():assert hashlib.sha256((r/name).read_bytes()).hexdigest()==h,name
for name,h in manifest['built_hex'].items():assert name in ['firmware/MainControl/MainControl.hex','firmware/KickerBench/KickerBench.hex'] and hashlib.sha256((r/name).read_bytes()).hexdigest()==h,name
assert not (r/'firmware/MainControl.hex').exists() and not (r/'firmware/KickerBench.hex').exists()
notes.append('Both rebuilt Teensy image/source hashes agree with firmware-provenance.json; no flash/physical execution claimed.')
(r/'checks/Actuation-checks.txt').write_text('\n'.join(notes)+'\n');print('\n'.join(notes))
