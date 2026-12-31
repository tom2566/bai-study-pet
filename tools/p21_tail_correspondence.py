#!/usr/bin/env python3
"""Build a measured semantic K1↔K2 tail-strip bridge.

Inputs are reviewed visible source plates, head-based similarity
calibrations and raw contour stations. Root translation is aligned for
this isolated experiment; a future whole-body skeleton supplies the
actual root world transform. No hidden material is manufactured.
"""
import argparse,json
from pathlib import Path
import numpy as np
from PIL import Image,ImageDraw
from scipy.interpolate import PchipInterpolator
from scipy.ndimage import map_coordinates

def plane(stations,key,path,roi,calibration):
    raw=np.array([s[key] for s in stations],float)
    im=Image.open(path).convert("RGBA")
    alpha=np.asarray(im)[:,:,3]
    tt=np.arange(len(raw));t=np.linspace(0,len(raw)-1,3*(len(raw)-1)+1)
    line=PchipInterpolator(tt,raw,axis=0)(t)
    arr=[]
    for q in line:
        center=q.mean(0);direction=q[1]-q[0]
        direction/=max(1e-9,np.linalg.norm(direction))
        r=np.arange(-180,180,.5);xy=center[None]+r[:,None]*direction
        v=map_coordinates(alpha.astype(float),[xy[:,1]-roi[1],xy[:,0]-roi[0]],order=1,mode="constant")
        ids=np.flatnonzero(v>25)
        if not len(ids):
            arr.append(q);continue
        runs=np.split(ids,np.where(np.diff(ids)>1)[0]+1)
        chosen=min(runs,key=lambda z:np.min(abs(r[z])))
        arr.append(np.stack([center+(r[chosen[0]]-3)*direction,center+(r[chosen[-1]]+3)*direction]))
    arr=np.array(arr)
    root=arr[0]-(arr[1].mean(0)-arr[0].mean(0))*.8
    tip=raw[-1].mean(0);direction=tip-arr[-2].mean(0)
    direction/=max(1,np.linalg.norm(direction));tip+=direction*9
    # A single corresponding terminal point cannot form the crossed
    # inside/outside quads of a tightly curled, tapering tip.
    arr=np.concatenate([root[None],arr[:-1]],0)
    pts=np.concatenate([arr.reshape(-1,2),tip[None]],0)
    mask=Image.new("L",im.size,0);draw=ImageDraw.Draw(mask)
    for i in range(len(arr)-1):
        draw.polygon([tuple(v-roi) for v in [arr[i,0],arr[i,1],arr[i+1,1],arr[i+1,0]]],fill=255)
    draw.polygon([tuple(v-roi) for v in [arr[-1,0],arr[-1,1],tip]],fill=255)
    material=alpha>20
    missing=float((material&(np.asarray(mask)==0)).sum()/material.sum())
    if missing>.02:raise ValueError(f"{key}: >2% source material omitted ({missing:.3%})")
    sim=json.loads(calibration.read_text())["similarityWorld"]
    a,b,tx,ty=[float(sim[k]) for k in ("a","b","tx","ty")]
    world=np.stack([a*pts[:,0]-b*pts[:,1]+tx,b*pts[:,0]+a*pts[:,1]+ty],1)
    return pts,world,missing

def main():
    p=argparse.ArgumentParser()
    p.add_argument("--correspondence",type=Path,required=True)
    for key in ("a","b"):
        p.add_argument(f"--layer-{key}",type=Path,required=True)
        p.add_argument(f"--roi-{key}",nargs=2,type=int,required=True)
        p.add_argument(f"--calibration-{key}",type=Path,required=True)
    p.add_argument("--out",type=Path,required=True);args=p.parse_args()
    stations=json.loads(args.correspondence.read_text())["stations"]
    # Measured extra bend on the two P21 generated tail images. If the
    # authoring file already carries this station, do not duplicate it.
    if not any(s["name"]=="tip_turn" for s in stations):
        stations.insert(-1,{"name":"tip_turn","K1":[[959,617],[960,597]],"K2":[[1340,442],[1345,420]]})
    A,Aw,am=plane(stations,"K1",args.layer_a,np.array(args.roi_a),args.calibration_a)
    B,Bw,bm=plane(stations,"K2",args.layer_b,np.array(args.roi_b),args.calibration_b)
    offset=Aw[2:4].mean(0)-Bw[2:4].mean(0);Bw+=offset
    both=np.concatenate([Aw,Bw]);origin=np.floor(both.min(0)-20)
    W,H=np.ceil(both.max(0)-origin+20).astype(int)
    strip=(len(A)-1)//2
    tris=[t for i in range(strip-1) for t in [(2*i,2*i+1,2*i+3),(2*i,2*i+3,2*i+2)]]+[(2*strip-2,2*strip-1,2*strip)]
    def area(p,t):
        a,b,c=p[list(t)];u=b-a;v=c-a;return float(u[0]*v[1]-u[1]*v[0])
    ordered=[]
    for t in tris:
        a,b=area(Aw,t),area(Bw,t)
        if a*b<=0:raise ValueError(f"non-corresponding triangle {t}: {a}, {b}")
        ordered.append(t if a>0 else (t[0],t[2],t[1]))
    args.out.parent.mkdir(parents=True,exist_ok=True)
    with args.out.open("w") as f:
        f.write(f"{args.layer_a.resolve()} {args.layer_b.resolve()} {len(A)} {W} {H}\n")
        for a,b,ua,ub in zip(Aw-origin,Bw-origin,A-np.array(args.roi_a),B-np.array(args.roi_b)):
            f.write(" ".join(str(round(x*65536)) for x in [*a,*b,*ua,*ub])+"\n")
        f.write(f"{len(ordered)}\n")
        for t in ordered:f.write(" ".join(map(str,t))+"\n")
    report={"sourceMaterialOmittedFraction":[am,bm],"registeredCanvas":[int(W),int(H)],
            "rootAlignmentOffset":offset.tolist(),"vertices":len(A),"triangles":len(ordered),
            "policy":"isolated semantic generated tail layer only; root cut needs foreground body occlusion"}
    args.out.with_suffix(".json").write_text(json.dumps(report,indent=2)+"\n")
    print(json.dumps(report))
if __name__=="__main__":main()
