import cv2, numpy as np
from PIL import Image
import subprocess, pathlib, math, time, os
p=pathlib.Path(os.environ.get('BAI_ATELIER_ART','/tmp/bai-atelier-art')); out=pathlib.Path(os.environ.get('BAI_ATELIER_OUT','/tmp/bai-atelier-short')); out.mkdir(parents=True,exist_ok=True)
H=768; W=round(H*1055/1491); pad=16
names=['A-mid-reading.png','A-mid.png','A-offer.png']
# Premultiplied source, stable fixed layer silhouette outside the authored action region.
orig=[]
for n in names:
 a=np.asarray(Image.open(p/n).convert('RGBA').resize((W,H),Image.Resampling.LANCZOS)).astype('float32')/255
 a[:,:,:3]*=a[:,:,3:4]; orig.append(a)
x,y=np.meshgrid(np.arange(W,dtype='float32'),np.arange(H,dtype='float32'))
def ease(v):
 v=np.clip(v,0,1);return v*v*(3-2*v)
# Face and upper garment motion confined to genuine new drawings; the lower skirt/legs/tail stay the original plate.
X=x/W*1055;Y=y/H*1491
head=ease((X-330)/40)*ease((720-X)/55)*ease((Y-150)/45)*ease((427-Y)/65)
arm=ease((X-225)/90)*ease((855-X)/70)*ease((Y-320)/70)*ease((880-Y)/160)
alpha=np.maximum(head,arm).astype('float32')[:,:,None]
faceonly=head.astype('float32')[:,:,None]
base=orig[1]

def greys(im):
 rgb=im[:,:,:3]+(1-im[:,:,3:4])*.28
 return cv2.cvtColor(np.uint8(np.clip(rgb*255,0,255)),cv2.COLOR_RGB2GRAY)

def flow(a,b):
 d=cv2.DISOpticalFlow_create(cv2.DISOPTICAL_FLOW_PRESET_MEDIUM)
 d.setVariationalRefinementIterations(8);d.setFinestScale(0);d.setGradientDescentIterations(30)
 return d.calc(greys(a),greys(b),None)

def warp(a,dx,dy):
 return cv2.remap(a,x+dx,y+dy,cv2.INTER_LINEAR,borderMode=cv2.BORDER_CONSTANT,borderValue=(0,0,0,0))

# Interpolate locally corresponding surfaces, never fade entire frames; iterative inversion for intermediate coords.
flows=[]
for j in range(2):
 a,b=orig[j:j+2]; ab=flow(a,b); ba=flow(b,a); flows.append((ab,ba));print('flow',j,flush=True)

def inverse(f,amount):
 xx=x.copy(); yy=y.copy()
 for _ in range(4):
  v=cv2.remap(f,xx,yy,cv2.INTER_LINEAR,borderMode=cv2.BORDER_REPLICATE)
  xx=x-amount*v[:,:,0]; yy=y-amount*v[:,:,1]
 return xx,yy

def morph(j,t):
 a,b=orig[j:j+2];m=faceonly if j==0 else alpha
 if t<=.0001:r=a
 elif t>=.9999:r=b
 else:
  ab,ba=flows[j]
  ax,ay=inverse(ab,t);bx,by=inverse(ba,1-t)
  aw=cv2.remap(a,ax,ay,cv2.INTER_LINEAR,borderMode=cv2.BORDER_REPLICATE); bw=cv2.remap(b,bx,by,cv2.INTER_LINEAR,borderMode=cv2.BORDER_REPLICATE)
  # At registered output surface, blend only locally aligned colors. Occlusion risk is visually inspected.
  r=aw*(1-t)+bw*t
 r=r*m+base*(1-m)
 return r

def localwiggle(im,t,feel):
 # Modest distal wing/locks/tail and skirt inertia with anchored root movement, no global bob.
 def b(v,c,r):return ease(1-abs((v-c)/r))
 s=ease(1-abs((Y-390)/370)); wing=(b(X,97,270)+b(X,965,245))*s
 hair=b(X,126,190)*b(Y,810,410);tail=b(X,890,260)*b(Y,1200,270);skirt=b(X,680,245)*b(Y,1170,400)
 ah=b(X,415,92)*ease((160-Y)/150)
 # All distances in source 1055x1491 units; scale to render. Lower alpha output padded later.
 dx=(8*math.sin(t*1.9+.6)*wing + 13*math.sin(t*1.45+1.2)*hair + 8*math.sin(t*1.14-.7)*tail+7*math.sin(t*1.7)*skirt+5*math.sin(t*2.5)*ah)*(W/1055)*(0.6+0.4*feel)
 dy=(8*math.sin(t*1.9)*wing+4*math.sin(t*1.45+.7)*hair + 7*math.sin(t*1.14)*tail+8*math.sin(t*1.7+.2)*skirt+2*math.sin(t*2.5+.4)*ah)*(H/1491)*(0.6+0.4*feel)
 # Taper at source border to prevent clipping newly warped art; optional padding can preserve shape.
 edge=ease(x/18)*ease((W-1-x)/18)*ease(y/18)*ease((H-1-y)/18)
 return warp(im,-dx*edge,-dy*edge)

def state(t):
 if t<.7: j,f=0,0
 elif t<1.85:j,f=0,ease((t-.7)/1.15)
 elif t<2.9:j,f=0,1
 elif t<4.0:j,f=1,ease((t-2.9)/1.1)
 elif t<5.4:j,f=1,1
 elif t<6.4:j,f=1,1-ease((t-5.4)/1)
 elif t<7.1:j,f=0,1
 elif t<8.5:j,f=0,1-ease((t-7.1)/1.4)
 else:j,f=0,0
 return j,float(f)

# render unique high-res keys at intermediate values and proof alongside actual speed video
if __name__=='__main__':
 for j in range(2):
  for q in [0,.25,.5,.75,1]:
   r=morph(j,q); rgb=np.clip(r[:,:,:3]+(1-r[:,:,3:4])*np.array([.13,.16,.22]),0,1); Image.fromarray(np.uint8(rgb*255)).save(out/f'key-{j}-{q}.png')
 fps=24; T=9; charh=386; charw=round(W*charh/H);vw,vh=640,520
 proc=subprocess.Popen(['ffmpeg','-hide_banner','-loglevel','error','-y','-f','rawvideo','-pix_fmt','rgb24','-r',str(fps),'-s',f'{vw}x{vh}','-i','-','-c:v','libx264','-crf','16','-pix_fmt','yuv420p','-movflags','faststart',str(out/'A-short-experiment.mp4')],stdin=subprocess.PIPE)
 last=None;last_frame=None
 for i in range(int(fps*T)):
  t=i/fps;j,f=state(t);key=(j,f)
  if key!=last:last_frame=morph(j,f);last=key
  r=localwiggle(last_frame,t,0.5 if j==0 else 1);r=cv2.resize(r,(charw,charh),interpolation=cv2.INTER_AREA)
  frame=np.zeros((vh,vw,3),np.float32)+np.array([.13,.16,.22],np.float32);yy=(vh-charh)//2;xx=(vw-charw)//2
  frame[yy:yy+charh,xx:xx+charw]=r[:,:,:3]+(1-r[:,:,3:4])*frame[yy:yy+charh,xx:xx+charw]
  proc.stdin.write(np.uint8(np.clip(frame*255,0,255)).tobytes());
  if i%48==0: print(i,flush=True)
 proc.stdin.close();assert proc.wait()==0
