"""Build opt-in standalone live viewer from the root's registered true PNG parts and actual eye morphology assets."""
import json,pathlib,sys,os
root=pathlib.Path(os.environ.get('BAI_RIG_PARTS','/tmp/bai-rig-art/parts'))
j=json.loads((root/'model.json').read_text())
eye=json.loads((root/'eye-mouth.json').read_text())
groups=[
 {'id':'head','pivot':[653,595],'motion':{'dx':{'headX':8},'dy':{'headY':7},'rotate':{'headRoll':4.2},'scaleX':{'headX':.006}}},
 {'id':'body','pivot':[653,1158],'motion':{'dy':{'breath':-1.7},'scaleY':{'breath':.002}}},
 {'id':'rearHair','pivot':[644,278],'motion':{'rotate':{'hairX':.65},'dx':{'headX':2.8},'dy':{'headY':2.1}}},
 {'id':'wingL','pivot':[368,730],'motion':{'rotate':{'breath':-.7,'hairX':-.4},'dy':{'breath':-1}}},
 {'id':'wingR','pivot':[928,730],'motion':{'rotate':{'breath':.7,'hairX':-.4},'dy':{'breath':-1}}},
 {'id':'frontL','parent':'head','pivot':[518,478],'motion':{'rotate':{'hairX':1.1,'hairY':.32}}},
 {'id':'frontR','parent':'head','pivot':[783,478],'motion':{'rotate':{'hairX':1.0,'hairY':.38}}},
 {'id':'ahoge','parent':'head','pivot':[592,175],'motion':{'rotate':{'hairX':2.3,'hairY':.8}}},
]
layers=[]
for i,p in enumerate(j['parts']):
  p=p.copy();p['file']=p.pop('png');p['order']=10*i
  # Actual separate brows move subtly, not displacing entire eye geometry.
  if p['id'] in ['Brow_L','Brow_R']:
     k='browL' if p['id'].endswith('_L') else 'browR';p['motion']={'dy':{k:-3.0},'rotate':{k:2.0 if k=='browL' else -2.0}}
  # Hair shape movement relies on independent foreground locks and complete underneath paint.
  # Mesh experiment rejected due Canvas triangle seam on semitransparent hair. Keep independent per-lock affine root motion.
  layers.append(p)
insert=next(i for i,p in enumerate(layers) if p['id'].startswith('Brow'))*10-4
for i,l in enumerate(eye):l['order']=insert+i
if '--pure' in sys.argv:
 for l in eye:
  if l['kind']=='eye':l['iris']=l['alternateIris']
layers.extend(eye)
m={'name':'小白 Bai · Nocturne 分层表演样板','subtitle':'真实独立绘画部件 · 参数实时驱动（非整图帧插值）','badge':'独立分层实验 · 非正式桌宠发布','description':'原始静态身份保留。眼白/虹膜/闭眼线/嘴型来自真实新绘素材，头、身体、头饰、翼片、左右发束独立；头部转向为有限二维位移与滚转，不是三维转头。','canvas':{'width':j['canvas'][0],'height':j['canvas'][1]},'features':['headX','headY','headRoll','eyeX','eyeY','eyeOpenL','eyeOpenR','smile','mouthOpen','browL','browR','breath','hairX','hairY'],'groups':groups,'layers':layers}
(root/'viewer-manifest.json').write_text(json.dumps(m,ensure_ascii=False,indent=2))
print('viewer manifest',len(layers),'units')
