#!/usr/bin/env python3
"""Similarity-only key art calibration; no writes to original art.
Anchor JSON: {"anchors":[{"name":"eye_l","source":[x,y],"target":[x,y],"fit":true,"weight":1}, ...]}
Use only stable identity landmarks for fit. Mark moving pelvis/neck/limbs fit:false as diagnostics.
"""
from pathlib import Path
import argparse,json,math,hashlib
import numpy as np
from PIL import Image,ImageDraw
from scipy.ndimage import map_coordinates,binary_dilation

def parse():
 p=argparse.ArgumentParser();p.add_argument("--candidate",required=True,type=Path);p.add_argument("--reference",type=Path,default=Path(__file__).resolve().parents[2]/"assets"/"silver_idle.png");p.add_argument("--anchors",required=True,type=Path);p.add_argument("--out",required=True,type=Path);p.add_argument("--rig",type=Path,default=Path(__file__).resolve().parent/"generated_v2"/"manifest.json");p.add_argument("--crop",nargs=4,type=int,metavar=("X","Y","W","H"),help="Candidate source crop; anchor coordinates must be relative to crop");p.add_argument("--guard-margin",type=int,default=5);return p.parse_args()
def solve(anchors):
 # Weighted least-squares system of [s*cosR, s*sinR, tx, ty], determinant > 0, no shear.
 rows=[];vals=[]
 fit=[a for a in anchors if a.get("fit",True)]
 if len(anchors)<4 or len(fit)<2:raise ValueError("Need >=4 named landmarks (>=2 distinct stable fit points); diagnostic anchors do not drive fit")
 for a in fit:
  x,y=map(float,a["source"]);u,v=map(float,a["target"]);w=float(a.get("weight",1))
  if not math.isfinite(w) or w<=0:raise ValueError("Fit weights must be finite and positive")
  q=math.sqrt(w);rows.extend([[q*x,-q*y,q,0],[q*y,q*x,0,q]]);vals.extend([q*u,q*v])
 P,res,rank,s=np.linalg.lstsq(np.asarray(rows),np.asarray(vals),rcond=None)
 if rank<4:raise ValueError("Fit landmarks degenerate")
 a,b,tx,ty=P;scale=math.hypot(a,b)
 if scale<=0 or not math.isfinite(scale):raise ValueError("Invalid scale")
 return float(a),float(b),float(tx),float(ty)
def forward(p,x,y):
 a,b,tx,ty=p;return a*x-b*y+tx,b*x+a*y+ty
def aligned_rgba(src,p,w,h):
 a,b,tx,ty=p;den=a*a+b*b
 Y,X=np.mgrid[:h,:w].astype(np.float32);u=X+.5-tx;v=Y+.5-ty
 sx=(a*u+b*v)/den-.5;sy=(-b*u+a*v)/den-.5
 src=src.astype(np.float32)/255.;src[:,:,:3]*=src[:,:,3:4]
 result=np.stack([map_coordinates(src[:,:,i],[sy,sx],order=1,mode="constant",cval=0) for i in range(4)],axis=2)
 result[:,:,:3]=np.clip(result[:,:,:3]/np.maximum(result[:,:,3:4],1e-8),0,1)
 return np.round(np.clip(result,0,1)*255).astype(np.uint8)
def guard_mask(rig,w,h):
 m=json.loads(rig.read_text());assert (m["canvas"]["w"],m["canvas"]["h"])==(w,h)
 # Only identity-critical visible head components. Rear loose hair is NOT frozen by this mask.
 ids={"head_face_guard","horn_left","horn_right","ahoge","hair_crown_front","hair_bow"}
 guard=np.zeros((h,w),bool)
 for l in m["layers"]:
  if l["id"] not in ids:continue
  r=l["roi"];x,y,ww,hh=[r[k] for k in ("x","y","w","h")];tile=np.asarray(Image.open(rig.parent/l["png"]).convert("RGBA"));guard[y:y+hh,x:x+ww]|=tile[:,:,3]>0
 return guard
def main():
 p=parse();p.out.mkdir(parents=True,exist_ok=True)
 anchors=json.loads(p.anchors.read_text())["anchors"]
 for z in anchors:
  if not isinstance(z.get("name"),str) or any(len(z[k])!=2 for k in ("source","target")):raise ValueError("Each anchor needs name, source and target [x,y]")
  if not all(math.isfinite(float(v)) for k in ("source","target") for v in z[k]):raise ValueError("Non-finite anchor")
 ref=np.asarray(Image.open(p.reference).convert("RGBA"));h,w=ref.shape[:2]
 ci=Image.open(p.candidate).convert("RGBA")
 if p.crop:
  x,y,ww,hh=p.crop;ci=ci.crop((x,y,x+ww,y+hh))
 candidate=np.asarray(ci)
 for z in anchors:
  sx,sy=z["source"]
  if not (0<=sx<=ci.width and 0<=sy<=ci.height):raise ValueError(f"Source anchor outside candidate crop: {z['name']}")
 t=solve(anchors);a,b,tx,ty=t;scale=math.hypot(a,b);rotation=math.degrees(math.atan2(b,a))
 mat_y,mat_x=np.nonzero(candidate[:,:,3]>20)
 material_count=len(mat_x)
 if material_count:
  dx,dy=forward(t,mat_x+.5,mat_y+.5)
  off=(dx<0)|(dy<0)|(dx>=w)|(dy>=h)
  clip_count=int(off.sum());clip_fraction=clip_count/material_count
  transformed_bounds=[float(dx.min()),float(dy.min()),float(dx.max()),float(dy.max())]
 else:
  clip_count=0;clip_fraction=0.;transformed_bounds=None
 aligned=aligned_rgba(candidate,t,w,h);Image.fromarray(aligned,"RGBA").save(p.out/"candidate_aligned.png")
 guard=guard_mask(p.rig,w,h)
 # Body-only use recommendation. Original head is excluded with a safety buffer.
 guard_d=binary_dilation(guard,iterations=max(0,p.guard_margin)) if p.guard_margin>0 else guard
 body=(aligned[:,:,3]>0)&~guard_d
 Image.fromarray(guard.astype(np.uint8)*255,"L").save(p.out/"head_guard.png")
 Image.fromarray(body.astype(np.uint8)*255,"L").save(p.out/"body_candidate_allowed.png")
 # Diagnostic composite: keep exact original guard bytes; no generated pixels on guard. Boundary remains invalid until reviewed.
 debug=aligned.copy();debug[guard]=ref[guard];Image.fromarray(debug,"RGBA").save(p.out/"diagnostic_head_preserved.png")
 guard_ref_alpha=ref[:,:,3][guard];guard_cand_alpha=aligned[:,:,3][guard]
 dif=(aligned[guard]!=ref[guard]).any(-1)
 head_pixels=len(guard_ref_alpha);missing=int((guard_cand_alpha==0).sum())
 fiterr=[];diagnostic=[]
 for z in anchors:
  sx,sy=z["source"];ux,uy=z["target"];xx,yy=forward(t,sx,sy);dist=math.hypot(xx-ux,yy-uy)
  row={"name":z["name"],"fit":z.get("fit",True),"source":z["source"],"target":z["target"],"aligned":[round(xx,4),round(yy,4)],"error_px":round(dist,4),"weight":z.get("weight",1)}
  diagnostic.append(row)
  if row["fit"]:fiterr.append((dist,float(row["weight"])))
 rmse=math.sqrt(sum(v*v*q for v,q in fiterr)/sum(q for v,q in fiterr))
 report={"source_candidate":str(p.candidate),"source_sha256":hashlib.sha256(p.candidate.read_bytes()).hexdigest(),"reference":str(p.reference),"reference_sha256":hashlib.sha256(p.reference.read_bytes()).hexdigest(),"source_crop":p.crop,"output_canvas":[w,h],"similarity":{"a":a,"b":b,"tx":tx,"ty":ty,"scale":scale,"rotation_degrees":rotation,"determinant":a*a+b*b,"no_reflection":True,"no_shear":True},"fit_rmse_px":rmse,"anchors":diagnostic,"alpha":{"candidate_material_alpha_gt20_pixels":int(material_count),"transformed_alpha_gt20_bounds":transformed_bounds,"transformed_source_material_centers_outside_canvas":clip_count,"transformed_source_material_centers_outside_fraction":clip_fraction,"candidate_visible_before":int((candidate[:,:,3]>0).sum()),"aligned_visible_after":int((aligned[:,:,3]>0).sum()),"original_head_guard_pixels":head_pixels,"raw_aligned_head_rgba_mismatch_pixels":int(dif.sum()),"raw_aligned_head_alpha_missing_pixels":missing,"preserved_head_rgba_mismatch_pixels":int((debug[guard]!=ref[guard]).any(-1).sum()),"body_candidate_allowed_pixels":int(body.sum())},"notes":["diagnostic only; no original replaced","do not fit moving body landmarks; fit head identity and inspect moving neck/waist as diagnostics","aligned raster alone cannot preserve head pixel identity; use original head guard and separately validate contour/edges","diagnostic_head_preserved.png overwrites exact original guard pixels; outside-guard residual generated head pixels and neck seams are NOT automatically solved","body_candidate_allowed.png excludes original head guard plus margin, not a complete body segmentation or valid underpaint mask","unknown occlusions and hand/leg geometry require visual review"]}
 (p.out/"calibration.json").write_text(json.dumps(report,ensure_ascii=False,indent=2),encoding="utf-8")
 # Side-by-side normal-size diagnostic; anchor errors drawn on aligned candidate.
 imgs=[ref,aligned,debug];labels=["ORIGINAL REFERENCE","ALIGNED CANDIDATE / ANCHORS","DIAGNOSTIC GUARD (NOT FINAL)"]
 cw,ch=360,520;sheet=Image.new("RGB",(cw*3,ch),(29,34,42));d=ImageDraw.Draw(sheet)
 for k,z in enumerate(imgs):
  im=Image.fromarray(z,"RGBA");sc=min((cw-10)/w,(ch-26)/h);sw,sh=round(w*sc),round(h*sc);im=im.resize((sw,sh),Image.Resampling.LANCZOS);ox=k*cw+(cw-sw)//2;oy=22
  sheet.paste(im,(ox,oy),im);d.text((k*cw+4,3),labels[k],fill="white")
  if k==1:
   for r in diagnostic:
    ax,ay=r["aligned"];bx,by=r["target"];col="#69eeff" if r["fit"] else "#ffcf75"
    A=(ox+ax*sc,oy+ay*sc);B=(ox+bx*sc,oy+by*sc)
    d.line((*A,*B),fill=col,width=1);d.ellipse((A[0]-2,A[1]-2,A[0]+2,A[1]+2),outline=col);d.line((B[0]-3,B[1],B[0]+3,B[1]),fill="white");d.line((B[0],B[1]-3,B[0],B[1]+3),fill="white")
  if k==2:
   # Label an explicit non-final result instead of passing a misleading finished portrait.
   d.text((k*cw+4,ch-15),"Guard bytes kept; seams still require review",fill="#ffcf75")
 sheet.save(p.out/"calibration_preview.jpg",quality=92)
 print(json.dumps({"fitRMSE_px":rmse,"scale":scale,"rotationDegrees":rotation,"materialClipFraction":clip_fraction,"headMismatchBefore":int(dif.sum()),"headMismatchAfterDiagnostic":int((debug[guard]!=ref[guard]).any(-1).sum()),"out":str(p.out)},ensure_ascii=False))
if __name__=="__main__":main()
