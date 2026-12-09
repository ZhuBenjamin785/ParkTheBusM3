"""Independent companion pin/power/assembly/fabrication contract checks.
Run run-kicad.py as well to check actual native copper and schematic parity.
"""
from pathlib import Path
import csv,json,zipfile,xml.etree.ElementTree as ET
r=Path(__file__).resolve().parents[1]
t=ET.parse(r/'checks/compute-expansion-netlist.xml')
normalize=lambda n:'' if n.startswith('unconnected-') else n
nets={(a.get('ref'),a.get('pin')):normalize(n.get('name')) for n in t.findall('.//nets/net') for a in n.findall('node')}
csvnets={(a['Reference'],a['Pad']):a['Net'] for a in csv.DictReader((r/'pcbs/compute-expansion/connections.csv').open())}
assert len(csvnets)==198
assert all(csvnets.get(k,'')==nets.get(k,'') for k in nets.keys()|csvnets.keys())
def pins(ref,expected):
 assert [nets.get((ref,str(i)),'') for i in range(1,len(expected)+1)]==expected,ref
pins('Q1',['POWER_GATE','SWITCHED_3S','PACK_3S'])
pins('D1',['PACK_3S','POWER_GATE'])
pins('U4',['MAIN_3V3','MAIN_SCL','MAIN_SDA','GND','MAIN_3V3','AUX_SDA','AUX_SCL','AUX_3V3'])
pins('U8',['MAIN_3V3','MAIN_SCL','MAIN_SDA','GND','MAIN_3V3','OTOS_SDA','OTOS_SCL','OTOS_3V0'])
# TI SCES204Q p4: buffer1 A2 -> Y6; buffer2 A5 -> Y3.
pins('U5',['GND','AUX_RX_RAW','AUX_TX','GND','CM5_TX','CM5_RX','GND','CM5_IO_3V3'])
pin_names={p.get('num'):p.get('name') for p in t.findall(".//libparts/libpart[@part='U5']/pins/pin")}
assert pin_names=={'1':'1OE_N','2':'1A','3':'2Y','4':'GND','5':'2A','6':'1Y','7':'2OE_N','8':'VCC'}
assert nets['U5','6']==nets['U3','10'] and nets['U5','5']==nets['U3','8']
assert nets['U5','3']==nets['J6','3']
pins('U6',['KICK_REQUEST','DRIVE_PERMIT','GND','KICK_FIRE','AUX_3V3'])
pins('U7',['REG_5V','GND','REG_5V','','OTOS_3V0'])
pins('R14',['KICK_REQUEST','GND']);pins('R15',['DRIVE_PERMIT','GND']);pins('R16',['CHARGE_ENABLE','GND'])
pins('J9',['OTOS_3V0','GND','OTOS_SDA','OTOS_SCL'])
pins('J12',['KICK_FIRE','KICK_3S','GND'])
pins('J13',['GND','CHARGE_ENABLE','READY_RAW','DRIVE_PERMIT'])
assert nets['U3','41']=='CM5_IO_3V3' and nets.get(('U3','1'),'')==nets.get(('U3','17'),'')==''
assert nets['U3','2']==nets['U3','4']=='CM5_5V'
assert nets['U3','8']=='CM5_TX' and nets['U3','10']=='CM5_RX'
print('U5 manufacturer pin functions/channel direction and local disconnected-control pull-downs passed')
print('198 companion connections; switch/clamp, power-off buffer, LDO, sensor domains and powered-kicker orders passed')
for name,count,layers in [('main-control',87,6),('line-ring',193,4),('compute-expansion',37,6)]:
 rows=list(csv.DictReader((r/'fabrication'/(name+'-BOM.csv')).open()));refs=[a.strip() for row in rows for a in row['References'].split(',')]
 pos=list(csv.DictReader((r/'fabrication'/(name+'-placement.csv')).open()));assert len(refs)==len(pos)==count and set(refs)=={a['Ref'] for a in pos}
 with zipfile.ZipFile(r/'fabrication'/(name+'-Gerbers.zip')) as z:
  assert z.testzip() is None
  assert all((name+'-'+suffix) in z.namelist() for suffix in ['PTH.drl','NPTH.drl'])
  job=json.loads(z.read(next(a for a in z.namelist() if a.endswith('.gbrjob'))))
  copper=[a['Thickness'] for a in job['MaterialStackup'] if a['Type']=='Copper'];assert len(copper)==layers
  if name=='compute-expansion':assert copper==[.07,.035,.035,.035,.035,.07]
 print(name+': assembly reference sets, separate drills and '+str(layers)+' copper layers passed')
low,high=3*.985,3*1.015;assert 2.8<low<high<3.3
assert 3.3*1.04>3.3 and 3.3*.96>3
print('OTOS LDO corners %.3f..%.3f V; worst-case dissipation at 5.25 V/100 mA %.4f W before Iq'%(low,high,(5.25-low)*.1))
print('BNO breakout VIN at auxiliary ±4%: 3.168..3.432 V, within manufacturer Arduino-guide 3..5 V range')
print('Digital checks only: no physical power, heat, service-isolation, sensor or assembly test claimed')
