from PIL import Image,ImageDraw
from pathlib import Path
import numpy as np, json
W,H=1055,1491
root=Path('/tmp/bai-fullbody')
out=root/'leg-work'/'parts'
out.mkdir(exist_ok=True)
PAD=48
parts={}
def load(name):
    im=Image.open(root/(name+'.png')).convert('RGBA')
    a=np.array(im)
    a[a[:,:,3]<=8]=0
    return Image.fromarray(a)
def register(name,src,xy=(0,0),scale=(1.,1.),crop=None,group='pelvis',order=0,pivot=None,extra=None):
    im=load(src) if isinstance(src,str) else src.copy()
    if crop: im=im.crop(crop)
    x,y=xy
    im=im.resize((round(im.width*scale[0]),round(im.height*scale[1])),Image.Resampling.LANCZOS)
    b=im.getbbox(); im=im.crop(b); x+=b[0];y+=b[1]
    im.save(out/(name+'.png'))
    layer=dict(id=name,file='parts/'+name+'.png',origin=[x+PAD,y+PAD],size=list(im.size),group=group,order=order)
    if pivot:layer['pivot']=[pivot[0]+PAD,pivot[1]+PAD]
    if extra:layer.update(extra)
    parts[name]=layer
    return layer
def composite_layers(names=None):
    c=Image.new('RGBA',(W+2*PAD,H+2*PAD))
    for name in (names or sorted(parts,key=lambda name: parts[name]['order'])):
        layer=parts[name]
        c.alpha_composite(Image.open(out/(name+'.png')),tuple(layer['origin']))
    return c
def export():
    (out.parent/'lower-spec.json').write_text(json.dumps({'canonical':[W,H],'padding':PAD,'layers':list(parts.values())},indent=2))
    c=composite_layers()
    bg=Image.new('RGBA',c.size,(225,229,239,255)); bg.alpha_composite(c)
    bg=bg.crop((0,600,W+2*PAD,H+2*PAD));bg.thumbnail((780,780));bg.convert('RGB').save(out.parent/'registered-preview.jpg')
register('tail','tail',(280,560),(.51,.55),group='pelvis',order=5,extra={'kind':'legBend','bend':{'axis':'x','knee':[650+PAD,880+PAD],'halfBand':200,'rotate':{'tailSwing':5.5},'limit':6,'maxSampleScale':0.65}})
register('skirt_rear','skirt-rear',(0,0),(1,1),group='pelvis',order=30,pivot=(510,710))
register('skirt_front','front-skirt',(0,632),(.70,.81),group='pelvis',order=55,pivot=(510,710))
# Source contains a real connected pair of front-view legs including waistband and
# seated thigh foreshortening. A hand-measured complementary 1px cut follows the
# natural anatomical midline above the gap; no hidden artwork is synthesized.
src=load('front-legs')
a=np.array(src)
ys=np.arange(H)
path=np.array([[0,490],[750,490],[825,489],[845,484],[860,477],[880,470],[900,460],[925,459],[955,459],[975,460],[1005,460],[1120,455],[1491,455]])
seam=np.interp(ys,path[:,0],path[:,1])
mask=np.arange(W)[None,:]<seam[:,None]
for name,m,k,param in [('legL',mask,(390,940),'legSwingL'),('legR',~mask,(520,940),'legSwingR')]:
    b=a.copy();b[~m]=0
    register(name,Image.fromarray(b),(0,0),group='pelvis',order=40 if name=='legL' else 41,
             extra={'kind':'legBend','bend':{'knee':[k[0]+PAD,k[1]+PAD],'halfBand':55,'rotate':{param:5.0},'limit':5.5,'maxSampleScale':0.85}})

if __name__=='__main__':export()
