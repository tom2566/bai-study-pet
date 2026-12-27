#!/usr/bin/env python3
"""Offline optical flow analysis of approved source art; no new illustrations.
Optional build-only OpenCV+NumPy, not a runtime dependency. Run from repo root."""
import cv2 as cv
import numpy as np
from PIL import Image
from pathlib import Path
box=(340,230,630,450);step=6;W=50;H=38
def art(n):
 return np.array(Image.open(Path('assets')/(n+'.png')).convert('RGBA').crop(box))
a=art('silver_idle')
def gray(x): return cv.cvtColor(x[:,:,:3],cv.COLOR_RGB2GRAY)
d=cv.DISOpticalFlow_create(cv.DISOPTICAL_FLOW_PRESET_MEDIUM)
d.setFinestScale(0);d.setGradientDescentIterations(40);d.setVariationalRefinementIterations(8)
out=['#pragma once','// Bidirectional optical-flow vectors in Q4 source pixels at 6-pixel grid nodes.','// Analysed offline from the original Moon idle, pout and happy PNGs.','struct FaceFlowData {',' static constexpr int x0=340,y0=230,step=6,w=50,h=38;']
Y,X=np.mgrid[:H,:W].astype('float32'); X=np.minimum(X*step,box[2]-box[0]-1);Y=np.minimum(Y*step,box[3]-box[1]-1)
for name in ['pout','happy']:
 b=art('silver_'+name);F=d.calc(gray(a),gray(b),None);G=d.calc(gray(b),gray(a),None)
 q=np.concatenate([cv.remap(F,X,Y,cv.INTER_LINEAR,borderMode=cv.BORDER_REPLICATE),cv.remap(G,X,Y,cv.INTER_LINEAR,borderMode=cv.BORDER_REPLICATE)],axis=-1)
 q=np.round(np.clip(q,-64,64)*16).astype('int16').reshape(-1)
 out.append(f' static constexpr short {name}[w*h*4]={{')
 for j in range(0,len(q),32):out.append('  '+','.join(map(str,q[j:j+32]))+',')
 out.append(' };')
out.append('};')
Path('src/faceflow_data.h').write_text('\n'.join(out)+'\n')
# Two immutable, exact crop plates from existing original art. The runtime
# avoids decoding a whole illustration when it only needs local face pixels.
# This is a lossless extraction (no generated or painted pixels). Converting
# straight PNG alpha to BGRA premultiplied follows the renderer contract.
plates=['#pragma once','// Exact source PNG pixels, cropped and premultiplied for local facial animation.','struct FaceFlowPlates {',' static constexpr int x0=390,y0=260,w=200,h=150;']
for name in ['pout','happy']:
 rgba=np.asarray(Image.open(Path('assets')/('silver_'+name+'.png')).convert('RGBA').crop((390,260,590,410)),dtype=np.uint32); a=rgba[:,:,3]
 rgb=(rgba[:,:,:3]*a[:,:,None]+127)//255
 v=((a<<24)|(rgb[:,:,0]<<16)|(rgb[:,:,1]<<8)|rgb[:,:,2]).reshape(-1)
 plates.append(f' static constexpr U {name}[w*h]={{')
 for j in range(0,len(v),16):plates.append('  '+','.join(f'0x{c:08x}u' for c in v[j:j+16])+',')
 plates.append(' };')
plates.append('};')
Path('src/faceflow_plates.h').write_text('\n'.join(plates)+'\n')
