"""Registered source-plate cutout/texture assembly, not new artwork.
Master/closed/sclera/smile all originate in ImageGen; full irises from independently generated plate.
All masks are geometry/alpha only. No hidden anatomy is invented.
"""
from PIL import Image,ImageDraw,ImageFilter
import numpy as np, json, pathlib, os
from scipy.ndimage import label,gaussian_filter
src=pathlib.Path(os.environ.get('BAI_RIG_ART','/tmp/bai-rig-art'))
dst=src/'parts'/'face';dst.mkdir(exist_ok=True)
P=48
M=Image.open(src/'master-bust.png').convert('RGBA');B=Image.open(src/'blink.png').convert('RGBA');S=Image.open(src/'sclera.png').convert('RGBA');U=Image.open(src/'smile.png').convert('RGBA');I=Image.open(src/'iris-sheet.png').convert('RGBA')
W,H=M.size
assert B.size==S.size==U.size==M.size==(1199,1312)
MA=np.asarray(M)
def smooth(t):t=np.clip(t,0,1);return t*t*(3-2*t)
def poly(points,blur=.0):
 im=Image.new('L',(W*3,H*3));d=ImageDraw.Draw(im)
 d.polygon([(round(x*3),round(y*3)) for x,y in points],fill=255)
 im=im.resize((W,H),Image.Resampling.LANCZOS)
 a=np.asarray(im).astype(float)/255
 if blur:a=gaussian_filter(a,blur)
 return np.clip(a,0,1)
def oval(cx,cy,rx,ry,feather=.12):
 y,x=np.ogrid[:H,:W];v=np.sqrt(((x-cx)/rx)**2+((y-cy)/ry)**2);return 1-smooth((v-(1-feather))/feather)
def bezier(p0,p1,p2,p3,n=50):
 t=np.linspace(0,1,n)[:,None];return (1-t)**3*np.array(p0)+3*(1-t)**2*t*np.array(p1)+3*(1-t)*t*t*np.array(p2)+t**3*np.array(p3)
def opening_mask(o):
 a=bezier(o['left'],o['upper'][0],o['upper'][1],o['right']);b=bezier(o['right'],o['lower'][1],o['lower'][0],o['left'])
 return poly(np.vstack([a,b]),0)
def save_masked(name,img,mask):
 a=np.array(img.convert('RGBA'));a[:,:,3]=np.round(a[:,:,3]*np.clip(mask,0,1)).astype(np.uint8)
 ys,xs=np.where(a[:,:,3]>0);assert len(xs),name
 x,y,w,h=int(xs.min()),int(ys.min()),int(xs.max()+1-xs.min()),int(ys.max()+1-ys.min())
 out=Image.fromarray(a[y:y+h,x:x+w],'RGBA');out.save(dst/(name+'.png'))
 return {'file':'face/'+name+'.png','origin':[x+P,y+P],'size':[w,h]}
def save_crop(name,img,x,y):
 img.save(dst/(name+'.png'));return {'file':'face/'+name+'.png','origin':[x+P,y+P],'size':list(img.size)}
def pad(p):return [p[0]+P,p[1]+P]
# Explicit anatomical aperture control points measured from master/sclera 6x coordinate inspection.
data={
'L':{
'o':{'left':[496,385],'right':[565,391],'upper':[[514,369.0],[545,372.0]],'lower':[[512,407],[548,401]],'closed':[[516,398],[544,398]]},
'box':[465,352,108,61],'skin':[524,382,53,31],
'upper':[(468,375),(486,376),(483,372),(495,373),(502,368),(501,364),(514,369),(520,365),(529,369),(541,370),(549,372),(557,378),(568,391),(559,388),(551,384),(541,380),(530,378),(518,378),(509,380),(499,386),(490,386),(478,383)],
'lower':[(491,382),(500,389),(508,395),(522,398),(539,398),(555,395),(565,391),(559,399),(541,403),(523,406),(510,402),(500,396),(493,390)],
'closed':[(479,383),(490,386),(501,388),(513,391),(529,392),(541,390),(552,388),(565,390),(560,395),(548,397),(539,401),(531,405),(517,403),(508,399),(496,397),(485,392)],
'iris':[512,363,41,40],
'originalIris':[(514,380),(521,378),(532,377),(543,378),(549,380),(551,385),(549,391),(545,395),(539,397),(532,398),(523,397),(518,393),(515,388)],
'closedCenter':[530,392], 'upperPivot':[530,378],'lowerPivot':[530,398],'travel':[8.5,4.0]
},
'R':{
'o':{'left':[631,385],'right':[695,376],'upper':[[646,365.5],[675,365.5]],'lower':[[644,399],[680,399]],'closed':[[651,395],[680,392]]},
'box':[620,347,104,66],'skin':[670,380,50,34],
'upper':[(625,386),(632,376),(642,370),(650,365),(649,361),(657,365),(667,363),(674,358),(672,355),(682,361),(691,363),(697,358),(702,363),(709,364),(720,366),(709,373),(699,378),(688,376),(678,373),(664,372),(653,374),(644,378),(636,384)],
'lower':[(630,384),(637,390),(651,393),(668,392),(684,389),(692,381),(698,376),(696,386),(687,397),(670,398),(652,398),(637,394)],
'closed':[(627,387),(637,385),(649,387),(661,390),(674,389),(686,384),(701,381),(709,382),(698,390),(686,397),(673,397),(662,402),(650,400),(642,397),(631,394)],
'iris':[640,354,39,40],
'originalIris':[(641,379),(647,373),(656,371),(667,371),(673,374),(677,379),(674,385),(668,389),(661,390),(652,389),(646,387),(642,384)],
'closedCenter':[665,389], 'upperPivot':[664,372],'lowerPivot':[664,391],'travel':[8.5,4.0]
}}
# Two independently drawn full iris circles. Keep largest alpha components only; actual source pixels unchanged.
ia=np.array(I);lab,n=label(ia[:,:,3]>100);sizes=np.bincount(lab.ravel());sizes[0]=0;ids=np.argsort(-sizes)[:2];bbs=[]
for k in ids:
 ys,xs=np.where(lab==k);bbs.append((int(xs.min()-3),int(ys.min()-3),int(xs.max()+4),int(ys.max()+4)))
bbs.sort(key=lambda x:x[0]);L=[]
for i,(side,d) in enumerate(data.items()):
 o=d['o'];ap=opening_mask(o)
 # Genuine white/makeup from exact-generation sclera-only plate. Generous 1px texture border, then live curved aperture.
 from scipy.ndimage import maximum_filter
 white=save_masked('Sclera_'+side,S,maximum_filter(ap,5))
 # Actual visible master eyelid contours; remove any skin/hair pixels from upper cut-out with luminance-based alpha.
 lumin=MA[:,:,0]*.2126+MA[:,:,1]*.7152+MA[:,:,2]*.0722
 dark=1-smooth((lumin-115)/90)
 um=poly(d['upper'],.28)*dark
 lm=poly(d['lower'],.45)*(1-smooth((lumin-150)/90))
 upper=save_masked('UpperLid_'+side,M,um);lower=save_masked('LowerLid_'+side,M,lm)
 # Open skin plate preserves authored surrounding crease/blush, excluding moving aperture and actual lid shapes.
 skin=oval(*d['skin'],feather=.25)
 skin*=1-np.maximum.reduce([maximum_filter(ap,5),maximum_filter(poly(d['upper']),5),maximum_filter(poly(d['lower']),4)])
 skin*=smooth((MA[:,:,0].astype(float)-MA[:,:,2].astype(float)+4)/24)
 sk=save_masked('EyeSkin_'+side,M,skin)
 # Closed lash, genuine authored separate exact-canvas blink. The surrounding actual closed eyelid skin remains
 # within the soft oval; avoid a rectangular patch or artificially drawn black line.
 clm=poly(d['closed'],.55)
 BA=np.array(B)
 closed_mask=np.maximum(clm,oval(d['closedCenter'][0],d['closedCenter'][1],43,18,feather=.24)*smooth((BA[:,:,0].astype(float)-BA[:,:,2].astype(float)+2)/23))
 closed=save_masked('ClosedLid_'+side,B,closed_mask)
 # Independent full iris, preserving authored texture from separate image. Variant also incorporates master-visible
 # iris pixels into the registered full circle where they exist, with short antialias overlap (not made-up hidden paint).
 x,y,w,h=d['iris'];ir=I.crop(bbs[i]).resize((w,h),Image.Resampling.LANCZOS)
 pure=save_crop('IrisFull_'+side,ir,x,y)
 A=np.array(ir).astype(float);visible=poly(d['originalIris'],.7)[y:y+h,x:x+w]*ap[y:y+h,x:x+w]
 # Avoid copying any source eyelash and sclera into moving iris.
 visible*=1-maximum_filter(um,3)[y:y+h,x:x+w]
 visible*=A[:,:,3]/255
 original=MA[y:y+h,x:x+w].astype(float)
 A[:,:,:3]=A[:,:,:3]*(1-visible[:,:,None])+original[:,:,:3]*visible[:,:,None]
 registered=save_crop('IrisRegistered_'+side,Image.fromarray(np.rint(A).astype(np.uint8),'RGBA'),x,y)
 upper['pivot']=pad(d['upperPivot']);upper['blinkDown']=15 if side=='L' else 17;upper['blinkSquash']=False
 lower['pivot']=pad(d['lowerPivot']);lower['blinkDown']=4;lower['blinkSquash']=False
 po={k:([pad(x) for x in v] if k in ['upper','lower','closed'] else pad(v)) for k,v in o.items()}
 L.append({'id':'Eye_'+side,'kind':'eye','group':'head','side':side,'order':60+i,'box':[d['box'][0]+P,d['box'][1]+P,*d['box'][2:]],'opening':po,'white':white,'iris':registered,'alternateIris':pure,'skin':sk,'upper':upper,'lower':lower,'closed':closed,'travel':d['travel']})
# Actual open-mouth cavity, separately extracted lip regions, neutral source plate.
# Cavity includes visible teeth/tongue drawn in source; not an independent tongue-underpaint claim.
cavityPts=[(577,464),(585,463),(596,461),(608,461),(618,462),(628,463),(625,468),(619,474),(612,479),(603,481),(593,479),(585,473),(580,468)]
ca=poly(cavityPts,.25)
mouthCavity=save_masked('MouthCavity',U,ca)
upperM=oval(603,463,31,9,feather=.28)*(1-ca)
lowerM=oval(603,478,30,12,feather=.25)*(1-ca)
# Preserve actual lip boundary at edges; overlap one antialiased pixel only.
upperM=np.maximum(upperM,poly([(575,464),(589,460),(602,459),(619,460),(630,462),(627,466),(617,464),(603,463),(590,464),(580,466)],.4))
lowerM=np.maximum(lowerM,poly([(580,468),(590,478),(602,481),(614,479),(624,470),(628,466),(630,468),(626,474),(619,480),(603,484),(589,481),(581,474)],.4))
mouthUpper=save_masked('UpperLip',U,upperM)
mouthLower=save_masked('LowerLip',U,lowerM)
mouthClosed=save_masked('ClosedMouth',M,oval(604,469,34,17,feather=.24))
L.append({'id':'Mouth','kind':'mouth','group':'head','order':65,'box':[570+P,450+P,70,48],'center':pad([603,468]),'cavity':mouthCavity,'upper':mouthUpper,'lower':mouthLower,'closed':mouthClosed,'travel':[0,0]})
(src/'parts'/'eye-mouth.json').write_text(json.dumps(L,indent=2))
print('prepared',len(list(dst.glob('*.png'))),'actual artwork-derived component textures and 3 semantic layers')
