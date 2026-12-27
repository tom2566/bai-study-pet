from pathlib import Path
import json,shutil,os,copy
R=Path(os.environ.get('BAI_FULLBODY','/tmp/bai-fullbody'));M=R/'model';m=json.loads((M/'head-manifest.json').read_text());parts=m['layers'];groups=m['groups'];P=48
b=json.loads((M/'body-layers.json').read_text());parts+=b['layers'];groups+=b['groups']
# Pelvis group supplies stable hip anchor separately from chest motion.
groups.append({'id':'pelvis','pivot':[574,795],'motion':{'rotate':{'pelvisRoll':0.7}}})
# Complete separately authored rear lining / skirt occluder / tail / actual leg layers.
lower=R/'leg-work';ll=json.loads((lower/'lower-spec.json').read_text())
for p in ll['layers']:
 p=copy.deepcopy(p);src=lower/p['file'];name=src.name;shutil.copyfile(src,M/name);p['file']=name
 order=p.get('order',0);id=p['id'].lower()
 if id=='tail':p['order']=1
 elif 'rear' in id:p['order']=20
 elif 'front' in id:p['order']=39
 else:
  p['order']=30 if id in ['legl','leg_l'] else 31
  if p.get('bend'):
   p['bend']['rotate']={'kneeL' if p['order']==30 else 'kneeR':5.0}
 parts.append(p)
for g in ll.get('groups',[]):
 if g['id'] not in [x['id'] for x in groups]:groups.append(g)
# Shoulder -> elbow -> wrist real authored parts; registered padded positions.
aw=R/'arm-work'/'registered-padded';ar=json.loads((aw/'registered-arm.json').read_text());j=ar['joints']
groups.extend([{'id':'armShoulder','parent':'body','pivot':j['shoulder'],'motion':{'rotate':{'armLift':12}}},{'id':'armElbow','parent':'armShoulder','pivot':j['elbow'],'motion':{'rotate':{'elbowCurl':-48}}},{'id':'armWrist','parent':'armElbow','pivot':j['wrist'],'motion':{'rotate':{'wristWave':18}}}])
for p in ar['layers']:
 p=copy.deepcopy(p);shutil.copyfile(aw/p['file'],M/p['file']);p['order']={'arm-upper':41,'wave-hand':42,'arm-forearm':43}[p['id']];parts.append(p)
rr=R/'arm-work'/'rest-registered';ar=json.loads((rr/'rest-arm.json').read_text()) if (rr/'rest-arm.json').exists() else json.loads(next(rr.glob('*.json')).read_text())
groups.append({'id':'armRest','parent':'body','pivot':ar['joints']['shoulder'],'motion':{'rotate':{'breath':.18}}})
for p in ar['layers']:
 p=copy.deepcopy(p);shutil.copyfile(rr/p['file'],M/p['file']);p['order']=52;parts.append(p)
# Group ids unique and all layer paths exist.
assert len({x['id']for x in groups})==len(groups)
assert len({x['id']for x in parts})==len(parts)
# Shoulder, torso and head move as coordinated groups; head expression remains independently controlled.
for g in groups:
 if g['id'] in ['head','rearHair','wingL','wingR']:g['parent']='body'
 if g['id']=='body':g['motion']['rotate']={'pelvisRoll':1.7}
features=m['features']+['armLift','elbowCurl','wristWave','kneeL','kneeR','tailSwing','pelvisRoll'];m['features']=features
m['layers']=sorted(parts,key=lambda x:x['order']);m['description']='完整坐姿艺术实验。原Nocturne独立脸部复用，真实完整独立衣/发/手/袖/腿/裙/尾材质；左肩肘腕实时关节、膝局部弯曲。非3D头转或正式Windows版本。';(M/'manifest.json').write_text(json.dumps(m,ensure_ascii=False,indent=2));print('units',len(parts),'groups',len(groups),[x['id']for x in parts])
