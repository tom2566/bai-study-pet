"""Reuse proven same frontal Nocturne head/pupil art on new seated body using explicit affine alignment. No novel head synthesis."""
import pathlib,json,shutil,copy,os
from PIL import Image
R=pathlib.Path(os.environ.get('BAI_FULLBODY','/tmp/bai-fullbody'));S=R/'source'/'parts';O=R/'model';O.mkdir(exist_ok=True);P=48
m=json.loads((S/'viewer-manifest.json').read_text());sx,sy=.71,.64;ox,oy=98,20

def point(pt):return [round((pt[0]-48)*sx+ox+P,2),round((pt[1]-48)*sy+oy+P,2)]
def size(sz):return [max(1,round(sz[0]*sx)),max(1,round(sz[1]*sy))]
def motion(mm):
 mm=copy.deepcopy(mm or {})
 for k,s in [('dx',sx),('dy',sy)]:
  if k in mm:mm[k]={a:round(b*s,4) for a,b in mm[k].items()}
 return mm

def asset(a):
 b=copy.deepcopy(a);f=a['file'];p=S/f;o=O/f;o.parent.mkdir(exist_ok=True,parents=True);shutil.copyfile(p,o)
 b['origin']=point(a['origin']);b['size']=size(a.get('size',list(Image.open(p).size)))
 if 'pivot'in a:b['pivot']=point(a['pivot'])
 if 'blinkDown'in a:b['blinkDown']=round(a['blinkDown']*sy,2)
 return b
layers=[]
for l in m['layers']:
 if l['id'] in ['Wing_L','Wing_R','BackHair','BodyFull']:continue
 z=copy.deepcopy(l)
 if l.get('kind')=='eye':
  for k in ['white','iris','alternateIris','skin','upper','lower','closed','highlight']:
   if k in z:z[k]=asset(z[k])
  q=z['box'];x,y=point(q[:2]);w,h=size(q[2:]);z['box']=[round(x),round(y),w,h];z['opening']={k:([point(a) for a in v] if k in ['upper','lower','closed'] else point(v)) for k,v in z['opening'].items()};z['travel']=[round(z['travel'][0]*sx,2),round(z['travel'][1]*sy,2)]
 elif l.get('kind')=='mouth':
  for k in ['cavity','upper','lower','teeth','tongue','closed']:
   if k in z:z[k]=asset(z[k])
  q=z['box'];x,y=point(q[:2]);w,h=size(q[2:]);z['box']=[round(x),round(y),w,h];z['center']=point(z['center']);z['travel']=[round(z['travel'][0]*sx,2),round(z['travel'][1]*sy,2)]
 else:
  z=asset(l)
  if 'motion'in z:z['motion']=motion(z['motion'])
 # assign clear depth: skin behind collar, eyes/brows above torso but behind face hair.
 order={'FaceFull':45,'Eye_L':55,'Eye_R':56,'Mouth':57,'Brow_L':62,'Brow_R':63,'Horn_L':70,'HornBow_R':71,'BowTail':73,'LongLock_L':77,'Braid_R':78,'FrontBang':80,'Ahoge':81,'BowFront':85}
 z['order']=order[z['id']];layers.append(z)
# Existing independent complete wing plates, physically mapped to new full seated composition.
for i,n in enumerate(['Wing_L','Wing_R']):
 p=S/(n+'.png');shutil.copyfile(p,O/(n+'.png'))
 layers.append({'id':n,'file':n+'.png','origin':[P+(35 if i==0 else 686),P+296],'size':[346 if i==0 else 337,365],'pivot':[P+(367 if i==0 else 690),P+524],'group':'wingL' if i==0 else 'wingR','order':2+i})
groups=[]
for g in m['groups']:
 if g['id'] in ['body','rearHair','wingL','wingR']:continue
 b=copy.deepcopy(g);b['pivot']=point(g['pivot']);b['motion']=motion(g.get('motion'));groups.append(b)
groups.extend([{'id':'wingL','pivot':[P+367,P+524],'motion':{'rotate':{'breath':-1.8,'hairX':-.8}}},{'id':'wingR','pivot':[P+690,P+524],'motion':{'rotate':{'breath':1.4,'hairX':-.6}}},{'id':'body','pivot':[P+527,P+802],'motion':{'dy':{'breath':-1.4},'scaleY':{'breath':.0015}}}])
out={'name':'小白 Bai · Nocturne 全身实验','subtitle':'真实独立部件 / 实时关节控制','badge':'全身原型 · 非正式发布','description':'真实新原画和独立遮挡材质，现阶段独立实验。','canvas':{'width':1055+P*2,'height':1491+P*2},'features':m['features'][:] ,'groups':groups,'layers':layers};(O/'head-manifest.json').write_text(json.dumps(out,ensure_ascii=False,indent=2));print('head+wing units',len(layers))
