#!/usr/bin/env python3
"""Conservative cut-edge pin weight maps. No color generation, no modification to source or v2 files."""
from pathlib import Path
import argparse,json
from PIL import Image,ImageDraw
import numpy as np
from scipy.ndimage import binary_dilation,distance_transform_edt

def smooth(v):
 v=np.clip(v,0,1);return v*v*(3-2*v)
def main():
 p=argparse.ArgumentParser();p.add_argument("--root",type=Path,default=Path(__file__).resolve().parent/"generated_v2");p.add_argument("--out",type=Path,default=Path(__file__).resolve().parent/"v2_pin");p.add_argument("--exclude-exterior",action="store_true",help="Only treat cuts at least 6px inside material as root seams.");args=p.parse_args()
 args.out.mkdir(parents=True,exist_ok=True)
 m=json.loads((args.root/"manifest.json").read_text());H=m["canvas"]["h"];W=m["canvas"]["w"];Y,X=np.mgrid[:H,:W]
 src=np.asarray(Image.open(args.root/"rest_reconstruction.png").convert("RGBA"));active=src[:,:,3]>=20;exterior=distance_transform_edt(active)
 info=[];base=np.array(Image.open(args.root/"safe_base.png").convert("RGBA"));sheet=Image.new("RGB",(1020,420),(29,33,42));d=ImageDraw.Draw(sheet)
 for i,l in enumerate([v for v in m["layers"] if v["safeMotionCandidate"]]):
  name=l["id"];roi=l["roi"];x,y,w,h=[roi[k] for k in ("x","y","w","h")]
  tile=np.asarray(Image.open(args.root/l["png"]).convert("RGBA"));own=np.zeros((H,W),bool);own[y:y+h,x:x+w]=tile[:,:,3]>0
  others=active&~own
  cut=own&binary_dilation(others,iterations=3)
  if args.exclude_exterior:cut&=exterior>=6
  dmap=distance_transform_edt(~cut)
  # Source-adjacent interior cut pin: fixed 6 source px, feather 52 px.
  cut_weight=smooth((dmap-6)/52)
  if name=="wing_left_distal": anatomy=smooth((260-X)/105)
  elif name=="wing_right_distal": anatomy=smooth((X-800)/145)
  elif name=="tail_distal": anatomy=smooth(((1115-Y)+np.maximum(0,X-790)*.6)/255)
  elif name=="ahoge": anatomy=smooth((118-Y)/74)
  else: anatomy=np.zeros_like(X)
  weight=np.round(cut_weight*anatomy*255).astype(np.uint8);weight[~own]=0;weight_roi=weight[y:y+h,x:x+w]
  fixed=(weight_roi==0)&(tile[:,:,3]>0)
  moving=tile.copy();moving[fixed]=0;base[y:y+h,x:x+w][fixed]=tile[fixed]
  Image.fromarray(weight_roi,"L").save(args.out/f"{name}.weight.png")
  Image.fromarray(moving,"RGBA").save(args.out/f"{name}.movable.png")
  info.append({"id":name,"roi":roi,"weightPng":f"{name}.weight.png","movablePng":f"{name}.movable.png","fixedPinnedPixels":int(fixed.sum()),"movingVisiblePixels":int(((weight_roi>0)&(tile[:,:,3]>0)).sum()),"sharedInteriorCutPixels":int(cut.sum()),"weights":"0=exact stationary original material in fixed base; >0=distal motion fraction, not extra alpha"})
  vis=tile.copy();vis[:,:,:3]=(vis[:,:,:3]*.4+np.stack([255-weight_roi,weight_roi,np.zeros_like(weight_roi)],axis=2)*.6).astype(np.uint8)
  v=Image.fromarray(vis,"RGBA");v.thumbnail((244,370));sheet.paste(v,(i*255+(250-v.width)//2,35),v);d.text((i*255+4,5),name,fill="white")
 Image.fromarray(base,"RGBA").save(args.out/"fixed_base_with_root_pins.png")
 check=base.copy()
 for l in info:
  q=l["roi"];x,y,w,h=[q[k] for k in ("x","y","w","h")];a=np.asarray(Image.open(args.out/l["movablePng"]).convert("RGBA"));m=a[:,:,3]>0;check[y:y+h,x:x+w][m]=a[m]
 assert np.array_equal(check,src)
 (args.out/"pin_manifest.json").write_text(json.dumps({"schema":"bai.visible-layer-cut-pin.v1","base":"fixed_base_with_root_pins.png","layers":info,"verification":"exact reconstruction when movable tiles re-added; no duplicate alpha under static pin","note":"Weights are diagnostic geometry hints; can be sampled at mesh vertices. Unknown hidden regions still not recovered."},indent=2))
 sheet.save(args.out/"pin_preview.jpg",quality=92)
 print(json.dumps(info,indent=2))
if __name__=="__main__":main()
