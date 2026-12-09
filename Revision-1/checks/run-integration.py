"""Independent integrated-main pin/power/assembly/fabrication contracts.
Run run-kicad.py too: it checks the actual native copper and schematic parity.
"""
from pathlib import Path
import csv,json,zipfile,xml.etree.ElementTree as ET
r=Path(__file__).resolve().parents[1];t=ET.parse(r/'checks/main-control-netlist.xml')
clean=lambda n:'' if n.startswith('unconnected-') else n
nets={(p.get('ref'),p.get('pin')):clean(n.get('name')) for n in t.findall('.//nets/net') for p in n.findall('node')}
rows={(p['Reference'],p['Pad']):p['Net'] for p in csv.DictReader((r/'pcbs/main-control/connections.csv').open())}
assert len(rows)==695
assert all(rows.get(k,'')==nets.get(k,'') for k in rows.keys()|nets.keys())
def pins(ref,expected):assert [nets.get((ref,str(i)),'') for i in range(1,len(expected)+1)]==expected,ref
pins('Q2',['POWER_GATE','SWITCHED_3S','PACK_3S']);pins('D6',['PACK_3S','POWER_GATE']);pins('D7',['PACK_3S','GND']);pins('D8',['KICK_3S','GND'])
pins('U17',['SWITCHED_3S','GND','REG_5V']);pins('U18',['SWITCHED_3S','GND','AUX_3V3',''])
pins('U20',['3V3','SCL','SDA','GND','3V3','AUX_SDA','AUX_SCL','AUX_3V3'])
pins('U24',['3V3','SCL','SDA','GND','3V3','OTOS_SDA','OTOS_SCL','OTOS_3V0'])
# TI SCES204Q page 4, DCT: A2 -> Y6 and A5 -> Y3, not adjacent pairs.
pins('U21',['UART_OE_N','AUX_RX_RAW','BUF_TX','GND','CM5_TX','CM5_RX','UART_OE_N','CM5_IO_3V3'])
functions={p.get('num'):p.get('name') for p in t.findall(".//libparts/libpart[@part='U21']/pins/pin")}
assert functions=={'1':'1OE_N','2':'1A','3':'2Y','4':'GND','5':'2A','6':'1Y','7':'2OE_N','8':'VCC'}
pins('Q3',['UART_OE_BASE','GND','UART_OE_N']);pins('R46',['REG_5V','UART_OE_BASE']);pins('R47',['UART_OE_N','CM5_IO_3V3']);pins('R48',['BUF_TX','AUX_TX'])
assert nets['U21','6']==nets['U19','10'] and nets['U21','5']==nets['U19','8'] and nets['R48','2']==nets['J42','3']
pins('U22',['KICK_FIRE','DRIVE_ENABLE','GND','KICK_FIRE_OUT','AUX_3V3']);pins('U23',['REG_5V','GND','REG_5V','','OTOS_3V0'])
pins('J43',['AUX_3V3','GND','AUX_SDA','AUX_SCL']);pins('J44',['OTOS_3V0','GND','OTOS_SDA','OTOS_SCL'])
pins('J46',['KICK_FIRE_OUT','KICK_3S','GND']);pins('J47',['GND','CHARGE_ENABLE','READY_RAW','DRIVE_ENABLE'])
pins('R43',['KICK_FIRE','GND']);pins('R44',['DRIVE_ENABLE','GND']);pins('R45',['CHARGE_ENABLE','GND'])
assert nets['U19','41']=='CM5_IO_3V3' and nets.get(('U19','1'),'')==nets.get(('U19','17'),'')==''
assert nets['U19','2']==nets['U19','4']=='CM5_5V' and nets['J23','5']=='GPIO7'
assert nets['R39','2']==nets['R40','1']=='GPIO2'
print('695 integrated-main pin contracts, corrected UART direction/supply-off bias, independent rails, I2C/LDO domains and daughterboard orders passed')
for name,count,layers in [('main-control',128,6),('line-ring',193,4)]:
 bom=list(csv.DictReader((r/'fabrication'/(name+'-BOM.csv')).open()));refs=[q.strip() for a in bom for q in a['References'].split(',')];pos=list(csv.DictReader((r/'fabrication'/(name+'-placement.csv')).open()));assert len(refs)==len(pos)==count and set(refs)=={a['Ref'] for a in pos}
 with zipfile.ZipFile(r/'fabrication'/(name+'-Gerbers.zip')) as z:
  assert z.testzip() is None and all((name+'-'+suffix) in z.namelist() for suffix in ['PTH.drl','NPTH.drl'])
  job=json.loads(z.read(next(a for a in z.namelist() if a.endswith('.gbrjob'))));copper=[a['Thickness'] for a in job['MaterialStackup'] if a['Type']=='Copper'];assert len(copper)==layers and copper[0]==copper[-1]==.035
 print(name+': fitted references, positions, separate drills and copper layers passed')
low,high=3*.985,3*1.015;assert 2.8<low<high<3.3
print('OTOS supply corners %.3f..%.3f V; auxiliary 3.3 V +4%% is unsuitable for direct OTOS power'%(low,high))
print('Two custom PCBs; 642 fitted placements for two robots. Factory carrier/regulators are separate wired modules. Digital evidence only; no physical test claimed.')
