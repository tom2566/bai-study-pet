"""Author the underdress, front panel and two independent seated legs.
Pixel measurements are in moon_bai.png. P27 art stays intact. Pillow + numpy.
"""
from pathlib import Path
from PIL import Image,ImageDraw,ImageFilter
import numpy as np
A=Path(__file__).resolve().parents[1]/'assets'
src=Image.open(A/'moon_bai.png').convert('RGBA')
def smooth(x,a,b):
    z=np.clip((x-a)/(b-a),0,1)
    return z*z*(3-2*z)
def image(x):
    return Image.fromarray(np.uint8(np.clip(x+.5,0,255)))
def interp(v,points):
    return np.interp(v,*zip(*points))
def sample(pic,u,v):
    pix=np.asarray(pic).astype('f')
    x=u.clip(0,pic.width-1.001); y=v.clip(0,pic.height-1.001)
    i=x.astype(int);j=y.astype(int)
    a=(x-i)[:,:,None]; b=(y-j)[:,:,None]
    return (pix[j,i]*(1-a)+pix[j,i+1]*a)*(1-b)+(pix[j+1,i]*(1-a)+pix[j+1,i+1]*a)*b
def panel():
    # Cut at the ivory flounce, around the exposed stocking, then back
    # to the lower edge of the *same* flounce. Keep the rest of the dress.
    cut=[(0,1536),(0,1203),(125,1199),(165,1154),(175,1130),(181,1121),
         (176,1113),(171,1101),(159,1094),(142,1089),(159,1067),
         (180,1045),(180,1020),(190,1008),(214,1000),(230,985),
         (236,963),(234,947),(218,934),(205,923),(194,901),
         (209,893),(230,895),(249,900),(258,879),(263,861),
         (273,848),(292,834),(305,828),(316,826),(328,827),
         (340,832),(353,843),(364,854),(369,862),(378,868),
         (393,875),(399,882),(395,889),(389,892),(395,900),
         (414,913),(425,923),(431,934),(451,947),(475,961),
         (487,970),(488,979),(484,985),(486,990),(496,998),
         (516,1005),(539,1013),(544,1022),(535,1028),(515,1030),
         (514,1034),(527,1043),(564,1054),(570,1061),(552,1068),
         (538,1071),(538,1078),(545,1082),(575,1088),(597,1091),
         (599,1106),(626,1110),(646,1110),(656,1136),(665,1152),
         (713,1153),(713,1536)]
    mask=Image.new('L',(1024*3,1536*3))
    ImageDraw.Draw(mask).polygon([(3*x,3*y) for x,y in cut],255)
    mask=mask.resize(src.size,Image.Resampling.LANCZOS).filter(ImageFilter.GaussianBlur(.48))
    tex=src.copy()
    silk=Image.open(A/'starlight.png').crop((0,0,384,384))
    yy,xx=np.mgrid[544:928,448:832]
    a=smooth(xx,466,501)*(1-smooth(xx,770,810))*smooth(yy,613,644)*(1-smooth(yy,843,888))
    a*=smooth(yy+.28*(xx-660),638,664)
    tex.paste(silk,(448,544),image(a*255))
    tex.putalpha(image(np.asarray(tex.getchannel('A'))*(1-np.asarray(mask)/255)))
    # Only the loose knee pleats change pattern. Anchor hand and belt.
    y,x=np.mgrid[688:1312,0:1024].astype('f')
    p=smooth(y,688,867)*(1-smooth(y,992,1208))
    bias=109*p*smooth(x,50,417)*(1-smooth(x,545,917))
    u=x-bias
    v=y+69*smooth(x,417,579)*(1-smooth(x,590,823))*smooth(y,751,935)*(1-smooth(y,977,1198))
    # Filter the cut edge in premultiplied space.
    tex=image(sample(tex.convert('RGBa'),u,v)).convert('RGBA')
    tex=tex.crop((0,0,1024,624))
    # The original arm is sampled by the live hand rig before this
    # replacement. Rebuild the silk behind it in the same UV as the folds.
    tex.save(A/'lilt_skirt.png',optimize=True)
    return tex
def cubic(points):
    result=[points[0]]
    for i in range(1,len(points),3):
        a,b,c,d=map(np.array,points[i-1:i+3])
        result.extend((1-t)**3*a+3*t*(1-t)**2*b+3*t*t*(1-t)*c+t**3*d for t in np.linspace(.01,1,100))
    return result
def leg(rear):
    # Draw from the front of the knee down. A tucked calf has a different
    # outline, shadow plane, and visible length from the nearer shin.
    if rear:
        l=[(549,810),(497,819),(463,872),(477,929),(487,969),(490,1001),(503,1056),
           (512,1103),(517,1146),(517,1193),(520,1202),(521,1215),(521,1224)]
        r=[(549,810),(607,810),(608,887),(588,947),(581,977),(601,1015),(592,1054),
           (587,1101),(571,1158),(569,1195),(569,1200),(568,1210),(569,1224)]
        y0=895
        boot=(543,1161,.87,-.32)
    else:
        l=[(427,781),(390,803),(359,835),(359,883),(355,935),(327,965),(330,1039),
           (330,1119),(322,1177),(310,1228),(309,1242),(308,1258),(309,1286)]
        r=[(427,781),(477,801),(497,845),(474,903),(455,945),(472,980),(450,1032),
           (431,1094),(382,1177),(372,1228),(371,1242),(370,1263),(370,1286)]
        y0=869
        boot=(340,1211,.978,-.11)
    xl=245 if not rear else 390
    y,x=np.mgrid[752:1552,xl:xl+352].astype('f')
    def bound(curve):return interp(y,[(a[1],a[0]) for a in cubic(curve)])
    left=bound(l);right=bound(r)
    d=np.minimum(x-left,right-x)
    z=(x-left)/np.maximum(1,right-left)
    vz=np.clip(z,0,1)
    # Merino weave, reflected light, roll at the kneecap and cast shade.
    grain=np.random.default_rng(28).normal(0,1.22,z.shape)+1.1*np.sin((x+y*.6)*2.2)*np.cos((x-y)*1.94)
    tone=(13-23*vz-14*vz**3+11*np.exp(-((vz-.19)/.25)**2)+
          6*np.exp(-((y-y0)/39)**2)-7*np.exp(-((y-y0-52)/22)**2)+
          5*np.exp(-((y-1033)/78)**2)+grain)
    tone+=9*np.exp(-((vz-.95)/.047)**2)+20*np.exp(-((vz-.046)/.05)**2)
    if rear:
        tone-=10+19*np.exp(-((x-480)/35)**2)+22*(1-smooth(y,898,970))
    else:
        tone-=28*(1-smooth(y,832,890))*smooth(x,387,472)
    # Cast a soft shadow from the hem, then paint the reflected plane
    # below the kneecap and a short crease where the calf turns away.
    contact=interp(x,[(355,854),(405,827),(440,835),(495,853),(540,879),(609,906)])
    tone-=27*(1-smooth(y-contact,0,48))
    tone-=9*np.exp(-((y-y0-38+14*vz)/17)**2)*smooth(vz,.34,1)
    tone+=7*np.exp(-((y-y0+6)/24)**2-((vz-.42)/.34)**2)
    shadow=(1-smooth(y,y0-58,y0+29))
    rgb=np.stack([229+tone+7*shadow,210+tone-4*shadow,228+.75*tone-5*shadow],axis=2)
    rgb+=(np.array([125,81,119])-rgb)*(1-smooth(d,-.48,1.35))[:,:,None]
    alpha=smooth(d,-.58,.57)*smooth(y,776,789)*(1-smooth(y,boot[1]+41,boot[1]+49))
    # Re-register the original lace motif around each new calf.
    bx,by,k,ang=boot
    sy=1230+(y-by)/k
    la=interp(sy,[(1100,187),(1136,180),(1150,176),(1174,170),(1193,164),(1224,151),(1240,147)])
    ra=interp(sy,[(1100,284),(1136,261),(1150,253),(1174,241),(1193,232),(1224,227),(1240,219)])
    lace=sample(src,la+vz*(ra-la),sy)[:,:,:3]
    weight=smooth(sy,1127,1146)*(1-smooth(sy,1207,1225))*smooth(d,1,5)
    # Avoid importing the outline of the source leg at the lace border.
    weight*=smooth(vz,.025,.10)*(1-smooth(vz,.90,.978))
    if rear:lace-=np.array([15,13,7])
    rgb+=(lace-rgb)*weight[:,:,None]
    # Premultiplied boot cutout, including the open spaces in the laces.
    # Solve a foreshortened foot plane separately from the calf silhouette.
    c=np.cos(ang);s=np.sin(ang)
    v=1230+(-s*(x-bx)+c*(y-by))/k
    u=182+(c*(x-bx)+s*(y-by))/k
    if rear:
        u-=11*smooth(v,1304,1480)
        v+=12*smooth(v,1344,1510)
    rgba=sample(src.convert('RGBa'),u,v)
    lip=interp(u,[(118,1255),(134,1245),(148,1242),(151,1258),(170,1261),(206,1259),(211,1243),(227,1250)])
    bmask=smooth(v,lip-1,lip+1)*(1-smooth(u,245,250))*smooth(u,35,40)
    bmask*=smooth(v,1240,1242)
    if rear:rgba[:,:,:3]*=np.array([.92,.916,.965])
    # The upper boot rim covers the tapered stocking and moves with it.
    opacity=rgba[:,:,3]/255*bmask
    layer=np.zeros_like(rgba)
    layer[:,:,:3]=rgb*(alpha*(1-opacity))[:,:,None]+rgba[:,:,:3]*bmask[:,:,None]
    layer[:,:,3]=255*(alpha*(1-opacity)+opacity)
    return image(layer).convert('RGBA')
if __name__=='__main__':
    import sys
    if sys.argv[1:] != ["--restore-p28"]:
        raise SystemExit("P29 uses finished artwork. Pass --restore-p28 only to overwrite it with P28 assets.")
    panel()
    for i,name in enumerate(('near','far')):leg(i).save(A/('lilt_'+name+'.png'),optimize=True)
