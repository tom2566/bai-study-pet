# Editable neutral PSD authoring snapshot, derived ONLY from actual independent authored textures.
# Original full irises and closed alternate lid/mouth remain separate in model archive.
from PIL import Image,ImageDraw
import json,numpy as np,pathlib,subprocess,sys,os
P=pathlib.Path(os.environ.get('BAI_RIG_PARTS','/tmp/bai-rig-art/parts'));m=json.loads((P/'viewer-manifest.json').read_text());W,H=m['canvas']['width'],m['canvas']['height'];out=P/'psd';out.mkdir(exist_ok=True)
parts=[]
def add(id,file,origin,pivot=None):
 parts.append({'id':id,'png':file,'origin':origin,'pivot':pivot})
def full(asset):
 o=Image.new('RGBA',(W,H));im=Image.open(P/asset['file']).convert('RGBA');
 if asset.get('size'):im=im.resize(asset['size'],Image.Resampling.LANCZOS)
 o.alpha_composite(im,tuple(asset['origin']));return o
def curve(a,b,c,d,n=40):
 a,b,c,d=[np.array(x,dtype=float) for x in [a,b,c,d]];return [tuple(((1-t)**3*a+3*(1-t)**2*t*b+3*(1-t)*t*t*c+t**3*d)) for t in np.linspace(0,1,n)]
def clipped(id,asset,clip):
 im=full(asset);aa=np.array(im);aa[:,:,3]=(aa[:,:,3].astype(np.uint16)*clip//255).astype(np.uint8);aa[aa[:,:,3]==0,:3]=0;im=Image.fromarray(aa);bb=im.getchannel('A').getbbox();assert bb;name=id+'.png';im.crop(bb).save(out/name);add(id,'psd/'+name,[bb[0],bb[1]])
for l in sorted(m['layers'],key=lambda l:l.get('order',0)):
 if l.get('kind')=='eye':
  side=l['side'];o=l['opening'];p=curve(o['left'],*o['upper'],o['right'])+curve(o['right'],o['lower'][1],o['lower'][0],o['left']);
  small=Image.new('L',(W*2,H*2));ImageDraw.Draw(small).polygon([(round(x*2),round(y*2)) for x,y in p],fill=255);mask=np.array(small.resize((W,H),Image.Resampling.LANCZOS),np.uint16)
  wm=np.array(full(l['white']).getchannel('A'),dtype=np.uint16);clip=(mask*wm//255).astype(np.uint16)
  a=l['skin'];add('EyeSkin_'+side,a['file'],a['origin'])
  clipped('ScleraNeutral_'+side,l['white'],mask)
  clipped('IrisNeutral_'+side,l['iris'],clip)
  for k in ['upper','lower']:
   a=l[k];add(k.title()+'Lid_'+side,a['file'],a['origin'],a.get('pivot'))
 elif l.get('kind')=='mouth':
  a=l['closed'];add('MouthNeutral',a['file'],a['origin'])
 else:
  add(l['id'],l['file'],l['origin'],l.get('pivot'))
manifest={'canvas':[W,H],'parts':parts,'note':'Neutral authoring composite only; separate full iris/lid/mouth alternative textures and actual runtime manifest accompany this PSD.'};path=P/'PSD-neutral.json';path.write_text(json.dumps(manifest,indent=2));print('actual neutral layers',len(parts));subprocess.run([sys.executable,str(pathlib.Path(__file__).with_name('pack_parts_psd.py')),str(path),str(P.parent/'Bai-independent-parts.psd')],check=True)
