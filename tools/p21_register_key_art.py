#!/usr/bin/env python3
"""Register a reviewed isolated semantic art layer into canonical K0 coordinates.

Uses the measured positive-determinant similarity from wide_calibrate.py.
No whole-body image morph or fabricated underpaint. RGBA resampling uses
premultiplied color and preserves the layer's independent alpha.
"""
from pathlib import Path
import argparse,json,math,hashlib
import numpy as np
from PIL import Image
from scipy.ndimage import map_coordinates

def main():
    p=argparse.ArgumentParser()
    p.add_argument("--layer",type=Path,required=True)
    p.add_argument("--roi",nargs=2,type=int,required=True,metavar=("X","Y"))
    p.add_argument("--calibration",type=Path,required=True)
    p.add_argument("--joints",nargs=8,type=float,required=True,metavar=("SX","SY","EX","EY","WX","WY","PX","PY"))
    p.add_argument("--out",type=Path,required=True)
    a=p.parse_args()
    meta=json.loads(a.calibration.read_text())["similarityWorld"]
    aa,b,tx,ty=[float(meta[k]) for k in ("a","b","tx","ty")]
    den=aa*aa+b*b
    if not math.isfinite(den) or den<=0: raise ValueError("invalid similarity")
    src=np.asarray(Image.open(a.layer).convert("RGBA")).astype(np.float32)/255
    src[:,:,:3]*=src[:,:,3:4]
    h,w=src.shape[:2];rx,ry=a.roi
    def world(x,y): return aa*x-b*y+tx,b*x+aa*y+ty
    corners=np.array([world(rx+x,ry+y) for x,y in [(0,0),(w,0),(0,h),(w,h)]])
    x0,y0=np.floor(corners.min(0)-2).astype(int);x1,y1=np.ceil(corners.max(0)+2).astype(int)
    if x1-x0>2048 or y1-y0>2048:raise ValueError("oversize art")
    Y,X=np.mgrid[y0:y1,x0:x1].astype(np.float32)
    u=X+.5-tx;v=Y+.5-ty
    sx=(aa*u+b*v)/den-rx-.5;sy=(-b*u+aa*v)/den-ry-.5
    out=np.stack([map_coordinates(src[:,:,k],[sy,sx],order=1,mode="constant",cval=0) for k in range(4)],axis=2)
    out[:,:,:3]/=np.maximum(out[:,:,3:4],1e-8)
    out=np.round(np.clip(out,0,1)*255).astype(np.uint8)
    a.out.mkdir(parents=True,exist_ok=True)
    Image.fromarray(out,"RGBA").save(a.out/"registered.png")
    joints=[world(x,y) for x,y in zip(a.joints[::2],a.joints[1::2])]
    record={"source":str(a.layer),"sourceSHA256":hashlib.sha256(a.layer.read_bytes()).hexdigest(),
            "registered":"registered.png","roi":[int(x0),int(y0),int(x1-x0),int(y1-y0)],
            "joints":dict(zip(("shoulder","elbow","wrist","palm"),joints)),
            "q16":[int(round(v*65536)) for pair in joints for v in pair],
            "similarityWorld":meta,"policy":"one semantic generated arm; no face/body/hidden-pixel replacement"}
    (a.out/"registration.json").write_text(json.dumps(record,indent=2)+"\n")
    (a.out/"registration.tsv").write_text(f"{(a.out/'registered.png').resolve()} {x0} {y0} "+" ".join(map(str,record["q16"]))+"\n")
    print(json.dumps(record))
if __name__=="__main__":main()
