#!/usr/bin/env python3
"""Package original independently drawn RGBA layers as a named local PSD.

No painting, inferred hidden art, or Inochi SDK claims. Input model.json
records a common canvas and bottom-to-top part sequence, each transparent
PNG's native size/offset/pivot. Output merged PNG + editable PSD, then
verifies all individual layer pixels with ImageMagick readback.
"""
import argparse,json,pathlib,subprocess,tempfile,hashlib
from PIL import Image
import numpy as np
p=argparse.ArgumentParser();p.add_argument('manifest',type=pathlib.Path);p.add_argument('out',type=pathlib.Path);a=p.parse_args()
m=json.loads(a.manifest.read_text()); W,H=m['canvas'];assert 1<=W<=4096 and 1<=H<=4096
out=a.out.resolve();out.parent.mkdir(parents=True,exist_ok=True)
parts=m['parts']; assert parts and len(set(x['id'] for x in parts))==len(parts)
if out.suffix.lower()!='.psd':raise ValueError('Expected .psd destination')
if len(parts)>128:raise ValueError('Fixture authoring tool has a 128-part cap')
comp=Image.new('RGBA',(W,H));layers=[];report=[]
with tempfile.TemporaryDirectory(prefix='bai-psd-') as name:
 root=pathlib.Path(name)
 for i,p in enumerate(parts):
  if not p['id'] or any(c not in 'ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789_-' for c in p['id']):raise ValueError('Use safe ASCII stable layer IDs')
  src=(a.manifest.parent/p['png']).resolve()
  im=Image.open(src).convert('RGBA');x,y=p.get('origin',(0,0))
  if x<0 or y<0 or x+im.width>W or y+im.height>H:raise ValueError(f'{p["id"]}: out of canonical bounds')
  full=Image.new('RGBA',(W,H));full.paste(im,(x,y))
  if not np.any(np.array(full)[:,:,3]):raise ValueError(f'{p["id"]}: empty alpha')
  comp.alpha_composite(full)
  fname=root/f'{i:03}.png';full.save(fname)
  layers.append((p['id'],fname))
  report.append({'id':p['id'],'source_sha256':hashlib.sha256(src.read_bytes()).hexdigest(),'origin':[x,y],'size':[im.width,im.height],'pivot':p.get('pivot'),'nonzero_alpha':int(np.count_nonzero(np.array(im)[:,:,3]))})
 composite=root/'composite.png';comp.save(composite)
 cmd=['magick',str(composite)]
 for label,path in reversed(layers):cmd.extend(['(',str(path),'-set','label',label,')'])
 cmd+=['-define','psd:alpha-unblend=off','-compress','Zip',str(out)]
 subprocess.run(cmd,check=True)
 comp.save(out.with_suffix('.png'))
 for n,(label,path) in enumerate(reversed(layers),1):
  got=root/f'check-{n}.png'
  subprocess.run(['magick',f'{out}[{n}]',str(got)],check=True)
  names=subprocess.check_output(['magick','identify','-format','%[label]',f'{out}[{n}]'],text=True).strip()
  q=np.array(Image.open(path).convert('RGBA'));r=np.array(Image.open(got).convert('RGBA'))
  if names!=label:raise ValueError(f'PSD name mismatch: {names} vs {label}')
  if q.shape!=r.shape:raise ValueError('PSD layer shape mismatch')
  if not np.array_equal(q[:,:,3],r[:,:,3]):raise ValueError('PSD alpha mismatch')
  visible=q[:,:,3]>0
  if not np.array_equal(q[visible],r[visible]):raise ValueError(f'PSD visible byte mismatch: {label}')
  for entry in report:
   if entry['id']==label:entry['roundtrip_rgba_exact']=bool(np.array_equal(q,r));break
 out.with_suffix('.audit.json').write_text(json.dumps({'schema':'bai.part-source.v1','canvas':[W,H],'parts':report,'visible_rgba_exact_all':True,'alpha_exact_all':True,'note':'PSD serialization proof only. No Creator import, no rig-motion assertions.'},indent=2))
 print('PASS:',len(layers),'individual named layers, visible RGBA and alpha exact:',out.name)
