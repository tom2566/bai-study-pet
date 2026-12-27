import perform as p
import numpy as np,cv2,json,pathlib
from PIL import Image
P=p.out/'pack';P.mkdir(exist_ok=True)
H=580;W=round(p.W*H/p.H);pad=8;n=217
# Forward authored phases are sampled at 24 fps then reused in reverse; static holds are genuine repeated frames.
# All secondary displacement is local and follows the same gesture phase, so returning through the curve is exact.
def rgba(r):
 r=cv2.resize(r,(W,H),interpolation=cv2.INTER_AREA);z=r.copy();z[:,:,:3]=np.divide(z[:,:,:3],z[:,:,3:4],out=np.zeros_like(z[:,:,:3]),where=z[:,:,3:4]>1e-6)
 return np.pad(np.uint8(np.clip(np.round(z*255),0,255)),((pad,pad),(pad,pad),(0,0)))
K=28;L=26; unique=[]
for i in range(K+L+1):
 if i<=K:j,f=0,float(p.ease(i/K));t=i/K*1.85
 else:j,f=1,float(p.ease((i-K)/L));t=1.85+(i-K)/L*2.15
 r=p.morph(j,f);r=p.localwiggle(r,t,.5 if j==0 else 1);unique.append(rgba(r))
# Real 9-second 24Hz phase timetable, quantized to the forward authored sample grid.
def tick(t):
 if t<.7:return 0
 if t<1.85:return round(K*(t-.7)/1.15)
 if t<2.9:return K
 if t<4:return K+round(L*(t-2.9)/1.1)
 if t<5.4:return K+L
 if t<6.4:return K+L-round(L*(t-5.4)/1)
 if t<7.1:return K
 if t<8.5:return K-round(K*(t-7.1)/1.4)
 return 0
refs=[tick(i/24) for i in range(n)];frames=np.stack([unique[i] for i in refs]);base=unique[0];assert np.array_equal(frames[0],frames[-1]);Image.fromarray(base).save(P/'base.png')
np.save(P/'frames.npy',frames)
def q(z):return [[round(x*W/1055)+pad,round(y*H/1491)+pad] for x,y in z]
q0=q([(416,451),(553,465),(548,552),(414,543)]);q1=q([(435,435),(581,459),(565,550),(432,538)]);(P/'letter.json').write_text(json.dumps({'keys':[{'ms':0,'corners':q0},{'ms':2900,'corners':q0},{'ms':4000,'corners':q1},{'ms':5400,'corners':q1},{'ms':6400,'corners':q0},{'ms':9000,'corners':q0}],'face':[round(500*W/1055)+pad,round(270*H/1491)+pad,round(115*W/1055),round(135*H/1491)]},indent=2));(P/'spec.json').write_text(json.dumps({'roi':[0,0,W+pad*2,H+pad*2],'n':n,'fps':24,'duration':9000,'glance':1850,'offer':4000,'unique':len(unique),'source':'A-mid-reading / A-mid / A-offer, exact registered local morph and phase-synced secondary motion'},indent=2));print(frames.shape, len(unique),frames.nbytes,flush=True)
# Actual payload frames replayed at genuine 386px canvas; no fabricated interpolation beyond stored variants.
import subprocess
vw,vh=640,520;ph=386;pw=round(ph*frames.shape[2]/frames.shape[1]);proc=subprocess.Popen(['ffmpeg','-hide_banner','-loglevel','error','-y','-f','rawvideo','-pix_fmt','rgb24','-r','24','-s',f'{vw}x{vh}','-i','-','-c:v','libx264','-crf','17','-pix_fmt','yuv420p','-movflags','faststart',str(P/'A-compact-runtime-frames.mp4')],stdin=subprocess.PIPE)
for k in refs[:-1]:
 im=Image.fromarray(unique[k],'RGBA').resize((pw,ph),Image.Resampling.LANCZOS);canvas=Image.new('RGBA',(vw,vh),(33,41,56,255));canvas.alpha_composite(im,((vw-pw)//2,(vh-ph)//2));proc.stdin.write(canvas.convert('RGB').tobytes())
proc.stdin.close();assert proc.wait()==0
