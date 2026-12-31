"""P28 eyelid cel atlas. Coordinates are measured along the two eye axes.
Run with Python, numpy and Pillow. The open portrait is never overwritten.
"""
from pathlib import Path
import numpy as np
from PIL import Image
A=Path(__file__).resolve().parents[1]/'assets'
def ease(x,a,b):
    t=np.clip((x-a)/(b-a),0,1)
    return t*t*(3-2*t)
def lerp(a,b,t):
    return a+(b-a)*t
def cel(t,q=4):
    # RGBA cover, not a dissolve between two facial expressions.
    out=np.zeros((136*q,184*q,4),np.float32)
    for side,(cx,cy,sgn) in enumerate([(488,270,-1),(565,231,1)]):
        x0=0 if not side else 92*q
        part=out[:,x0:x0+92*q]
        y,x=np.indices(part.shape[:2],dtype=np.float32)
        x=(x+x0+.5)/q+436-cx
        y=(y+.5)/q+192-cy
        u=(.89443*x-.44721*y)*sgn
        v=.44721*x+.89443*y
        def lay(c,a):
            a=np.clip(a,0,1)
            for k,chan in enumerate(c):part[:,:,k]=lerp(part[:,:,k],chan,a)
            part[:,:,3]=lerp(part[:,:,3],255,a)
        def line(d,w):return 1-ease(abs(d),w-.32,w+.32)
        # Both curves run from the inner corner to the outer canthus.
        # The bottom rim lifts slightly. The upper rim meets it at contact.
        sx=1.0 if not side else 1.08
        z=(u+.5)/sx
        n=np.clip((z+21.5)/41.5,0,1)
        arch=4*n*(1-n)
        upper=2.3-2*n-6.9*arch
        lower=2.3-2*n+9.45*arch
        seam=9.5-2.4*n-4.9*arch
        lid=lerp(upper,seam,t)
        rim=lerp(lower,seam,t**1.7)
        width=(1.05+3.85*arch+3.15*n*n)*(ease(z,-22,-12)*.76+.24)
        width*=1+.045*t
        # Preserve hair and the ends of the original eyeliner. Feather only
        # into adjacent skin, never into the opening under the lashes.
        mask=ease(z,-25,-20)*(1-ease(z,20,25.5))*ease(v,-16,-10)*(1-ease(v,12,15.1))
        skin=ease(v,-11,12)
        rosy=7*np.exp(-((v-lid+width)/4)**2)
        c=(254-3*skin,224-22*skin-rosy,224-14*skin-.65*rosy)
        lay(c,mask*np.maximum(1-ease(v,lid-.85,lid+.1),ease(v,rim-.25,rim+.65)))
        # Clean the old lower lash tips even near a fully lifted lower lid.
        lay((244,190,196),.55*line(v-rim,.62)*arch*(1-ease(t,.66,1)))
        crease=lid-width-3.65-.6*arch
        lay((178,94,105),.45*line(v-crease,.64)*arch)
        lay((255,246,241),.72*line(v-crease-1.63,.85)*arch)
        # Silhouette with a dark core, warm tapered ends and three flicks.
        w=width*(1-ease(z,18.5,24))
        edge=lid-.46*w
        lash=line(v-edge,w*.52)*ease(z,-22.3,-19.6)*(1-ease(z,22,24))
        for start,end,height,root,thick in [(0,6,4,.86,1.14),(7,14,5.0,.76,1.52),(14,22,4.3,.7,1.56),(17,31,3.6,.24,2.55)]:
            a=np.clip((z-start)/(end-start),0,1)
            startn=(start+21.5)/41.5
            h=4*startn*(1-startn)
            y=lerp(2.3-2*startn-6.9*h,9.5-2.4*startn-4.9*h,t)
            y-=root*(1.05+3.85*h+3.15*startn**2)*(1-.21*t)
            y+=1.6*a-height*a*a
            if end==31:y-=5.55*t*a*a  # keep the tapered point fixed in the side lock
            lash=np.maximum(lash,line(v-y,thick*(1-a**1.45))*ease(z,start-1.8,start+1)*(1-ease(z,end-.8,end)))
        warmth=np.maximum(ease(abs(z),12,29),.25+v*.014)
        lay((46+46*warmth,20+16*warmth,44+7*warmth),lash)
        lay((147,82,112),.45*line(v-edge+width*.24,.52)*ease(z,1,6)*(1-ease(z,12,16))*lash)
    out[:,:,:3]=out[:,:,:3]*255/np.maximum(out[:,:,3:],1)
    out[:,:,3]*=ease(t,0,.105)
    return Image.fromarray(np.uint8(out.clip(0,255))).resize((184,136),Image.Resampling.LANCZOS)
if __name__=='__main__':
    bank=Image.new('RGBA',(192*5,144*5))
    for i in range(25):bank.paste(cel(i/24),(192*(i%5)+4,144*(i//5)+4))
    bank.save(A/'lilt_lids.png',optimize=True)
