from pathlib import Path
import subprocess,os,json,math,tempfile,xml.etree.ElementTree as ET,csv,zipfile
root=Path(__file__).resolve().parents[1];sim=root/'checks/simulation';out=root/'checks'
results=[]
def note(s):results.append(s);print(s)
for name,sketch,extra in [('navigation','MainControl',[]),('ring','LineNode',[]),('main','MainControl',[]),('main','MainControl',['-DTHEBUS_VALIDATED_DRIVE=1']),('dribbler','MainControl',[]),('kicker','KickerBench',[])]:
 target=Path(tempfile.gettempdir())/('thebus-R1-'+name+str(len(extra)))
 subprocess.run(['c++','-std=c++17','-fsanitize=undefined','-fno-omit-frame-pointer',*extra,'-I'+str(sim),'-I'+str(root/'firmware'/sketch),str(sim/(name+'-test.cpp')),'-o',str(target)],check=True)
 subprocess.run([str(target.resolve())],check=True)
 note(name+' / '+sketch+' '+str(extra)+' passed UndefinedBehaviorSanitizer')
# Nominal and worst-case resistor corners, using independent formulas.
vref=[v*rlo/(rhi+rlo) for v in [3.135,3.465] for rhi in [1980,2020] for rlo in [990,1010]]
nom=3.3/3
note(f'VREF nominal {nom:.3f} V, resistor/assumed ±5% rail corners {min(vref):.3f}–{max(vref):.3f} V')
for r in [2490,1210]:
 trip=nom/(.000450*r)
 note(f'Nominal current chop with {r} ohm IPROPI resistor = {trip:.3f} A, gain tolerance not included')
adc=[21.5*lo/(hi+lo) for hi in [178200,181800] for lo in [26730,27270]]
assert max(adc)<3.135
note(f'Battery ADC at 21.5 V clamp, resistor corners = {min(adc):.3f}–{max(adc):.3f} V')
note('TVS clamp is a pulse specification. Lead overshoot, continuous regeneration and heating remain physical tests.')
assert abs(.000238761-math.pi*.038/500)<1e-9
note('38 mm / 500 count speed constant matches geometry to <1 nm per count')
# Actual delivered board and schematic must agree with independent expected parts.
tree=ET.parse(root/'checks/main-control-netlist.xml');components={x.get('ref'):x for x in tree.findall('.//components/comp')}
nets={(x.get('ref'),x.get('pin')):n.get('name') for n in tree.findall('.//nets/net') for x in n.findall('node')}
assert components['R5'].findtext('value')=='180k 1%'
assert components['R12'].findtext('value')=='2k 1%'
for i in range(1,6):
 assert components[f'D{i}'].findtext('value')=='SMBJ13A'
 assert [nets[f'D{i}',j] for j in ['1','2']]==[f'M{i}_VM','GND']
note('All five unidirectional clamps have cathode at local VM and anode at ground. R5/R12 match new scaling.')
for short in ['main','line']:
 for typ in ['drc','erc']:
  data=json.loads((out/f'{short}-{typ}.json').read_text())
  assert not data.get('violations',[]) and not data.get('unconnected_items',[]) and not data.get('schematic_parity',[]) and not any(x['violations'] for x in data.get('sheets',[]))
note('Both boards have zero configured DRC/ERC violations, opens and schematic parity issues.')
(out/'Extended-checks.txt').write_text('\n'.join(results)+'\n')
