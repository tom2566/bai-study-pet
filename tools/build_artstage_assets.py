#!/usr/bin/env python3
"""Pack visually accepted authored ROI frames into compact RGBA PNG pages.

Input frames are straight RGBA replacement patches in one fixed source ROI.
The base and sequence endpoints are checked byte-exactly; unchanged source
margins are extended for lossless compositing and safe scaled filtering.
No generated or invented interpolation is performed here.
"""
import argparse, hashlib, io, json, shutil
from pathlib import Path
import numpy as np
from PIL import Image

def sha(path):
    h=hashlib.sha256()
    with path.open('rb') as f:
        for b in iter(lambda:f.read(1<<20),b''):h.update(b)
    return h.hexdigest()

def main():
    p=argparse.ArgumentParser()
    p.add_argument('--repo',type=Path,default=Path('.'))
    p.add_argument('--base',type=Path,required=True)
    p.add_argument('--patch',type=Path,required=True,help='contiguous RGBA or .npy [f,h,w,4]')
    p.add_argument('--roi',nargs=4,type=int,required=True,metavar=('X','Y','W','H'))
    p.add_argument('--frames',type=int,required=True)
    p.add_argument('--fps',type=int,default=24)
    p.add_argument('--duration',type=int)
    p.add_argument('--glance',type=int,default=2100)
    p.add_argument('--offer',type=int,default=4500)
    p.add_argument('--limit-bytes',type=int,default=1363148,help='maximum encoded PNG resource bytes (~1.3MiB)')
    p.add_argument('--letter',type=Path,help='JSON {keys:[{ms,corners:[[x,y],...]},...],face:[x,y,rx,ry]}')
    a=p.parse_args();repo=a.repo.resolve();assets=repo/'assets'
    base=np.asarray(Image.open(a.base).convert('RGBA'))
    H,W=base.shape[:2];x,y,w,h=a.roi;n=a.frames
    if not (128<=W<=2048 and 180<=H<=2048):raise ValueError(f'invalid registered source {W}x{H}')
    if not (0<=x<W and 0<=y<H and w>0 and h>0 and x+w<=W and y+h<=H and 2<=n<=960):raise ValueError('bad clip ROI/count')
    if a.patch.suffix=='.npy':raw=np.load(a.patch,mmap_mode='r')
    else:raw=np.memmap(a.patch,dtype=np.uint8,mode='r',shape=(n,h,w,4))
    if raw.shape!=(n,h,w,4) or raw.dtype!=np.uint8:raise ValueError('wrong RGBA patch shape')
    original=base[y:y+h,x:x+w]
    for i in (0,n-1):
        if not np.array_equal(raw[i],original):
            diff=np.any(raw[i]!=original,axis=2)
            raise ValueError(f'endpoint {i} differs from base ROI in {diff.sum()} pixels; not an exact loop')
    margin=12;gutter=4
    X=max(0,x-margin);Y=max(0,y-margin);R=min(W,x+w+margin);B=min(H,y+h+margin)
    pw,ph=R-X,B-Y;tw,th=pw+2*gutter,ph+2*gutter
    # Lossless dedup includes exact endpoint and hold poses.
    unique=[];lookup={};refs=[]
    for i in range(n):
        k=hashlib.sha256(memoryview(np.ascontiguousarray(raw[i]))).digest()
        if k not in lookup:lookup[k]=len(unique);unique.append(i)
        elif not np.array_equal(raw[unique[lookup[k]]],raw[i]):raise RuntimeError('hash collision')
        refs.append(lookup[k])
    # Estimate the encoded cost of one tile to avoid repeatedly encoding
    # enormous trial pages. Dynamic count still enforces the hard cap.
    scratch=base[Y:B,X:R].copy();scratch[y-Y:y-Y+h,x-X:x-X+w]=raw[unique[len(unique)//2]]
    probe=io.BytesIO();Image.fromarray(np.pad(scratch,((gutter,gutter),(gutter,gutter),(0,0)),mode='edge'),'RGBA').save(probe,format='PNG',compress_level=6)
    per=max(1,min(24,int(a.limit_bytes*.94/max(1,probe.tell()))));pages=[];addresses=[]
    begin=0
    while begin<len(unique):
        count=min(per,len(unique)-begin)
        while True:
            indices=unique[begin:begin+count];cols=min(4,count);rows=(count+cols-1)//cols
            atlas=Image.new('RGBA',(cols*tw,rows*th),(0,0,0,0))
            for j,i in enumerate(indices):
                patch=base[Y:B,X:R].copy();patch[y-Y:y-Y+h,x-X:x-X+w]=raw[i]
                tile=np.pad(patch,((gutter,gutter),(gutter,gutter),(0,0)),mode='edge')
                atlas.paste(Image.fromarray(tile,'RGBA'),((j%cols)*tw,(j//cols)*th))
            buffer=io.BytesIO();atlas.save(buffer,format='PNG',compress_level=6)
            encoded=buffer.getvalue()
            if len(encoded)<=a.limit_bytes:break
            if count==1:raise ValueError(f'single tile exceeds resource cap ({len(encoded)} bytes), calibrate lower resolution')
            count=max(1,count- max(1,count//4))
        path=assets/f'atelier_a_page_{len(pages):02d}.png'
        path.write_bytes(encoded)
        addresses.extend((len(pages),j) for j in range(count))
        pages.append({'file':path.name,'resource':153+len(pages),'cols':cols,'rows':rows,'tiles':count,'bytes':len(encoded)})
        begin+=count
    if len(pages)>64:raise ValueError('too many atlas pages')
    # Preserve exact generated base file if already RGBA, otherwise canonicalize PNG.
    bp=assets/'atelier_a_base.png'
    if Image.open(a.base).mode=='RGBA':shutil.copyfile(a.base,bp)
    else:Image.fromarray(base,'RGBA').save(bp)
    if bp.stat().st_size>a.limit_bytes:
        Image.fromarray(base,'RGBA').save(bp,optimize=True)
        if bp.stat().st_size>a.limit_bytes:raise ValueError('base PNG exceeds resource cap; calibrate source smaller')
    dur=a.duration or round((n-1)*1000/a.fps)
    if not (0<a.glance<a.offer<dur):raise ValueError('bad gesture key times')
    if a.letter:
        d=json.loads(a.letter.read_text());keys=d['keys'];face=d.get('face',[round(500*W/1055),round(270*H/1491),round(115*W/1055),round(135*H/1491)])
    else:
        # Measured source-letter corners for reading and offered key art.
        q0=[[round(x*W/1055),round(y*H/1491)] for x,y in [[392,416],[510,432],[501,507],[396,492]]]
        q1=[[round(x*W/1055),round(y*H/1491)] for x,y in [[435,435],[581,459],[565,550],[432,538]]]
        keys=[{'ms':0,'corners':q0},{'ms':a.glance,'corners':q0},
              {'ms':int(a.offer*.68),'corners':q0},{'ms':a.offer,'corners':q1},
              {'ms':min(dur-1,int(dur*.64)),'corners':q1},{'ms':min(dur-1,int(dur*.8)),'corners':q0},{'ms':dur,'corners':q0}]
        face=[round(500*W/1055),round(270*H/1491),round(115*W/1055),round(135*H/1491)]
    if len(keys)>32 or any(keys[i]['ms']>=keys[i+1]['ms'] for i in range(len(keys)-1)):raise ValueError('bad letter hit timing')
    # Generate the compact C++ metadata and resource lines, not hundreds of PNGs.
    cpp=['#pragma once','#include "artstage.h"','namespace atelier::data {','inline constexpr bool enabled=true;',
         f'inline constexpr int resourceCount={1+len(pages)};','inline constexpr Page pages[]={']
    cpp += [f' {{{z["resource"]},{z["cols"]},{z["rows"]},{z["tiles"]}}},' for z in pages]
    cpp += ['};','inline constexpr Tile refs[]={']
    for i in range(0,len(refs),12):cpp.append(' '+','.join('{%d,%d}'%addresses[j] for j in refs[i:i+12])+',')
    cpp += ['};','inline constexpr QuadKey letter[]={']
    for k in keys:cpp.append(' {%d,{%s}},'%(k['ms'],','.join('{%d,%d}'%(int(v[0]),int(v[1])) for v in k['corners'])))
    cpp += ['};',f'inline constexpr Clip clip{{{{{W},{H},{X},{Y},{pw},{ph},{n},{a.fps},{dur},{a.glance},{a.offer},{{{face[0]},{face[1]}}},{face[2]},{face[3]},letter,{len(keys)}}},152,{gutter},pages,{len(pages)},refs,{n}}};','}']
    (repo/'src/artstage_data.h').write_text('\n'.join(cpp)+'\n')
    rc=repo/'app.rc';lines=rc.read_text().splitlines()
    lines=[s for s in lines if 'assets/atelier_a_' not in s]
    idx=next((i for i,s in enumerate(lines) if s.startswith('#include "obj/version.rcinc"')),len(lines))
    resource=['152 RCDATA "assets/atelier_a_base.png"']+[f'{z["resource"]} RCDATA "assets/{z["file"]}"' for z in pages]
    lines[idx:idx]=resource+[''];rc.write_text('\n'.join(lines)+'\n')
    total=bp.stat().st_size+sum(z['bytes'] for z in pages)
    manifest={'baseSourceSHA256':sha(a.base),'patchSourceSHA256':sha(a.patch),'sourceCanvas':[W,H],
              'sourceROI':[x,y,w,h],'packedROI':[X,Y,pw,ph],'gutter':gutter,
              'frames':n,'uniqueFrames':len(unique),'fps':a.fps,'duration':dur,'resourceByteCap':a.limit_bytes,
              'glance':a.glance,'offer':a.offer,'pages':pages,'packedBytes':total,
              'firstLastExactlyBase':True,'letterKeys':keys,'face':face}
    dest=repo/'artwork'/'atelier_a';dest.mkdir(parents=True,exist_ok=True)
    (dest/'clip.json').write_text(json.dumps(manifest,indent=2)+'\n')
    print(json.dumps(manifest))
if __name__=='__main__':main()
