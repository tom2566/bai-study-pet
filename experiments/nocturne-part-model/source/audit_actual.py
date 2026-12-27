"""Pixel-level independent pose localization checks plus ordinary-sized contact sheets."""
from PIL import Image,ImageDraw,ImageFont
import pathlib,json,numpy as np,os
P=pathlib.Path(os.environ.get('BAI_RIG_RENDER','/tmp/bai-rig-renderer'))
manifest=json.loads(pathlib.Path(os.environ.get('BAI_RIG_PARTS','/tmp/bai-rig-art/parts')+'/viewer-manifest.json').read_text())
res={}
for n in [386,580,960]:
 d=P/f'actual{n}';j=json.loads((d/'metrics.json').read_text());a=np.array(Image.open(d/'rest.png').convert('RGBA'));v=j['rest']['view'];s=v['scale']
 def rectx(b,pad=5):
  x,y,w,h=b;x=v['x']+x*s;y=v['y']+y*s
  return [int(x-pad),int(y-pad),int(x+w*s+pad+1),int(y+h*s+pad+1)]
 def diff(state,allowed):
  b=np.array(Image.open(d/(state+'.png')).convert('RGBA'))
  q=np.any(a!=b,axis=2);mask=np.zeros(q.shape,bool)
  for r in allowed:mask[max(0,r[1]):min(n,r[3]),max(0,r[0]):min(n,r[2])]=True
  inside=int(np.sum(q&mask));outside=int(np.sum(q&~mask))
  return {'changed':int(q.sum()),'inside':inside,'outside':outside,'outsidePercent':outside/max(1,int(q.sum()))*100}
 el,er,mo=[next(l['box'] for l in manifest['layers'] if l['id']==name) for name in ['Eye_L','Eye_R','Mouth']]
 L,R,M=rectx(el),rectx(er),rectx(mo)
 checks={k:diff(k,rs) for k,rs in [('lookLeft',[L,R]),('lookRight',[L,R]),('lookUp',[L,R]),('lookDown',[L,R]),('blinkL',[L]),('blinkR',[R]),('blinkBoth',[L,R]),('mouth',[M]),('smile',[M])]}
 borders=0
 for name in j:
  b=np.array(Image.open(d/(name+'.png')).convert('RGBA'))
  # All opaque pixels must fit inside viewport. Bottom art crop is intentionally open bust, but still within canvas padding.
  borders+=int(np.count_nonzero(b[0,:,3])+np.count_nonzero(b[-1,:,3])+np.count_nonzero(b[:,0,3])+np.count_nonzero(b[:,-1,3]))
 assert all(k['changed']>0 and k['outside']==0 for k in checks.values()),(n,checks)
 assert all(v['stats']['flip']==0 for v in j.values())
 assert borders==0,borders
 res[str(n)]={'independentDiffs':checks,'arbitraryStates':len(j),'viewportEdgePixelViolations':borders,'triangleFlipCount':0}
print(json.dumps(res,indent=2))
(P/'actual-audit.json').write_text(json.dumps(res,indent=2))
# Ordinary size pair plus contact sheet on both dark/light backgrounds.
font=ImageFont.truetype('/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf',16)
states=['rest','lookLeft','lookRight','blinkBoth','mouth','combo']
for n in [386,580]:
 d=P/f'actual{n}';W=n*3;H=(n+30)*2
 out=Image.new('RGB',(W,H),(32,39,54));dr=ImageDraw.Draw(out)
 for i,k in enumerate(states):
  im=Image.open(d/(k+'.png')).convert('RGBA');x=(i%3)*n;y=(i//3)*(n+30)
  bg=Image.new('RGBA',im.size,(32,39,54,255) if i<3 else (230,234,245,255));bg.alpha_composite(im);out.paste(bg,(x,y+27));dr.text((x+12,y+5),k,fill='#eeeeff',font=font)
 out.save(P/f'Bai-Rig-contact-{n}.jpg',quality=93)
