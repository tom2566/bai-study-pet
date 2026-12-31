#!/usr/bin/env python3
"""Non-production source-only safe distal deformation check.
Original visible samples, no filled/invented pixels. Inverse sampling in PM RGBA with conservative parent pin weights.
Use for visual checks only; not a replacement for runtime mesh.
"""
from pathlib import Path
import json,argparse
from PIL import Image,ImageDraw
import numpy as np
from scipy.ndimage import map_coordinates

def smooth(v):
 v=np.clip(v,0,1);return v*v*(3-2*v)
def PM(a):
 a=a.astype(np.float32)/255.;a[:,:,:3]*=a[:,:,3:4];return a
def unpack(a):
 b=np.clip(a.copy(),0,1);b[:,:,:3]=np.clip(b[:,:,:3]/np.maximum(b[:,:,3:4],1e-8),0,1)
 return Image.fromarray(np.round(b*255).astype(np.uint8),"RGBA")
def over(dst,src):
 return src+dst*(1.-src[:,:,3:4])
def main():
 ap=argparse.ArgumentParser();ap.add_argument("--root",type=Path,default=Path(__file__).resolve().parent/"generated_v2");args=ap.parse_args()
 m=json.loads((args.root/"manifest.json").read_text());H=m["canvas"]["h"];W=m["canvas"]["w"];Y,X=np.mgrid[:H,:W].astype(np.float32)
 base=PM(np.array(Image.open(args.root/m["safeBase"]).convert("RGBA")))
 safe=[l for l in m["layers"] if l["safeMotionCandidate"]]
 planes={}
 for layer in safe:
  roi=layer["roi"];x,y,w,h=[roi[k] for k in ("x","y","w","h")]
  a=np.zeros((H,W,4),np.uint8);a[y:y+h,x:x+w]=np.array(Image.open(args.root/layer["png"]).convert("RGBA"));planes[layer["id"]]=PM(a)
 def frame(amount):
  dst=base.copy()
  for layer in safe:
   p=layer["id"];cx,cy=layer["restPivot"]
   if p=="wing_left_distal": weight=smooth((260-X)/105);rad=np.deg2rad(-7*amount)
   elif p=="wing_right_distal": weight=smooth((X-800)/145);rad=np.deg2rad(7*amount)
   elif p=="tail_distal": weight=smooth(((1115-Y)+np.maximum(0,X-790)*.6)/255);rad=np.deg2rad(5*amount)
   elif p=="ahoge":weight=smooth((118-Y)/74);rad=np.deg2rad(9*amount)
   else:weight=0;rad=0
   # inverse affine field with parent pin. We deliberately keep motion small.
   co=np.cos(rad);sn=np.sin(rad);sx=cx+co*(X-cx)+sn*(Y-cy);sy=cy-sn*(X-cx)+co*(Y-cy)
   sx=X+(sx-X)*weight;sy=Y+(sy-Y)*weight
   a=np.stack([map_coordinates(planes[p][:,:,i],[sy,sx],order=1,mode="constant",cval=0) for i in range(4)],axis=2)
   dst=over(dst,a)
  return unpack(dst)
 sheet=Image.new("RGB",(4*320,430),(30,34,43));d=ImageDraw.Draw(sheet)
 for j,q in enumerate([0,1,-1,.5]):
  im=frame(q);im.save(args.root/f"safe_preview_{j}.png");im.thumbnail((310,400));sheet.paste(im,(j*320+(320-im.width)//2,20),im);d.text((j*320+5,3),f"concept phase {q}",fill="white")
 sheet.save(args.root/"safe_motion_concept.jpg",quality=94)
 print("safe motion diagnostic written, NOT runtime evidence")
if __name__=="__main__":main()
