#!/usr/bin/env python3
"""Preserve the original facial interior exactly without grafting an original
outer crown silhouette onto a different authored pose. Only source-derived
pixels are composited. The generated ears/hair/horns outside the core remain.
The full original classic pose is not altered.
"""
import argparse
from pathlib import Path
import numpy as np
from PIL import Image,ImageDraw
from scipy.ndimage import distance_transform_edt
ap=argparse.ArgumentParser()
ap.add_argument("calibrated",type=Path)
ap.add_argument("out",type=Path)
a=ap.parse_args()
src=np.array(Image.open(a.calibrated/'original_wide.png').convert('RGBA'))
dst=np.array(Image.open(a.calibrated/'aligned_wide.png').convert('RGBA'))
assert src.shape==dst.shape==(1849,1523,4)
# canvas coordinates from measured original face. Preserve eye corner,
# lash, both pupils, nose, mouth, lower jaw/chin, and near fringe strands.
poly=[(447,368),(465,343),(492,321),(526,305),(556,302),(584,314),(607,328),
     (622,350),(625,384),(616,414),(605,432),(588,451),(565,474),(555,478),
     (525,471),(506,464),(486,451),(470,437),(455,421),(444,397)]
mask=Image.new('L',(1523,1849),0);ImageDraw.Draw(mask).polygon(poly,fill=255)
core=np.array(mask)>0
# Face region is opaque in both authored images; do not insert the old
# material at any external edge or at the new pose's transparent holes.
core &= (src[:,:,3]>=250) & (dst[:,:,3]>=250)
outer=distance_transform_edt(~core)
t=np.clip(1.-outer/10.,0.,1.); t=t*t*(3.-2*t)
t[(src[:,:,3]<250)|(dst[:,:,3]<250)]=0
out=np.rint(dst*(1-t[:,:,None])+src*t[:,:,None]).astype(np.uint8)
out[core]=src[core]
assert np.array_equal(out[core],src[core])
assert np.array_equal(out[t==0],dst[t==0])
assert np.array_equal(out[:,:,3],dst[:,:,3]) or np.max(np.abs(out[:,:,3].astype(int)-dst[:,:,3].astype(int)))<=5
Image.fromarray(out).save(a.out)
Image.fromarray((core*255).astype(np.uint8)).save(a.out.with_name('K1-face-core-mask.png'))
print('face core pixels exact:',int(core.sum()),'only 10px transition outside face')
