from PIL import Image,ImageDraw,ImageFilter
from scipy.ndimage import label,binary_dilation,gaussian_filter,map_coordinates
import numpy as np,json,pathlib,math,os
ROOT=pathlib.Path(os.environ.get('BAI_RIG_ART','/tmp/bai-rig-art')); OUT=ROOT/'parts'; OUT.mkdir(exist_ok=True)
W,H=1199,1312; PAD=48

def load(name):return Image.open(ROOT/(name+'.png')).convert('RGBA')
def clean(im,minsize=600):
 a=np.array(im); mask=a[:,:,3]>35; lab,n=label(mask);counts=np.bincount(lab.ravel()); keep=counts>minsize;keep[0]=False; m=binary_dilation(keep[lab],iterations=3);a[~m,3]=0;a[a[:,:,3]>=250,3]=255;a[a[:,:,3]==0,:3]=0;return Image.fromarray(a)
def aff(im,sx,sy,ox,oy):
 return im.transform((W,H),Image.Transform.AFFINE,(1/sx,0,-ox/sx,0,1/sy,-oy/sy),Image.Resampling.BICUBIC)
def shape_mask(points,blur=0):
 im=Image.new('L',(W,H));ImageDraw.Draw(im).polygon(points,fill=255)
 return im.filter(ImageFilter.GaussianBlur(blur)) if blur else im

def alpha_mask(im,m):
 a=np.array(im);a[:,:,3]=(a[:,:,3].astype(np.uint16)*np.array(m,dtype=np.uint16)//255).astype(np.uint8);a[a[:,:,3]==0,:3]=0;return Image.fromarray(a)
def crop_box(im,box):
 o=Image.new('RGBA',im.size);o.paste(im.crop(box),box[:2]);return o

def place_fit(im,box):
 im=clean(im);bb=im.getchannel('A').getbbox();im=im.crop(bb);x,y,w,h=box;im=im.resize((w,h),Image.Resampling.LANCZOS);o=Image.new('RGBA',(W,H));o.alpha_composite(im,(x,y));return o

# Authored complete wings, anchored behind torso; each source sheet half is a separate independent texture.
w=load('wings'); wl=place_fit(w.crop((0,0,w.width//2,w.height)),(2,502,345,430));wr=place_fit(w.crop((w.width//2,0,w.width,w.height)),(852,502,345,430))
rear=clean(load('rear-hair'));body=clean(load('body-underpaint'))
# Complete generated head underpainting, affine calibrated from both ear tips, chin, nose, and neck.
head=aff(clean(load('head-underpaint')),0.415,0.350,371,176)
# Preserve actual approved master visible skin, most notably nose, cheek shape and chin, with an interior-only feathered registration mask.
master=clean(load('master-bust'));m=np.array(master); h=np.array(head)
poly=shape_mask([(477,403),(496,399),(526,405),(551,408),(575,404),(600,397),(626,402),(650,403),(680,398),(704,399),(701,425),(688,444),(673,458),(651,482),(627,503),(607,525),(580,514),(549,496),(526,477),(507,459),(489,438)],4)
r,g,b=m[:,:,0].astype(float),m[:,:,1].astype(float),m[:,:,2].astype(float)
# original hair is violet (B>R); original skin is red/pink. Soft color confidence prevents baking moving hair into base face.
conf=np.clip((r-b-2)/18,0,1)*np.clip((r-g-3)/12,0,1)
# generate eyes and mouth separately: do not retain any of original ink lines in these regions.
mask=np.array(poly).astype(float)/255*conf
for x0,y0,x1,y1 in [(465,350,575,415),(618,344,727,410),(575,452,633,488)]:mask[y0:y1,x0:x1]=0
mask=gaussian_filter(mask,1.5);mask*=np.minimum(1,h[:,:,3]/230.0)
# original clean skin wherever visible, generated complete face wherever occluded
hm=h.copy();hm[:,:,:3]=np.uint8(np.clip(h[:,:,:3]*(1-mask[:,:,None])+m[:,:,:3]*mask[:,:,None],0,255));head=Image.fromarray(hm)
# The complete neck underpainting extends below collar; constrain only the exposed lateral tips in canonical rest pose.
neckmask=shape_mask([(0,0),(1198,0),(1198,546),(681,546),(675,571),(672,625),(530,625),(533,572),(540,546),(0,546)],1.4)
head=alpha_mask(head,neckmask)
# Newly authored complete pair of eyebrows, separated from skin/hair.
br=load('brows-sheet');browL=place_fit(br.crop((0,0,br.width//2,br.height)),(490,334,67,13));browR=place_fit(br.crop((br.width//2,0,br.width,br.height)),(620,330,77,13));brows=Image.new('RGBA',(W,H));brows.alpha_composite(browL);brows.alpha_composite(browR)
# Complete front hair sheet registered independently for crown, viewer-left long lock, and right braid.
f=clean(load('hair-front'));fc=aff(f,0.80,0.742,111,87)
# Full proximal roots overlap crown; left/right lock independently anchored and upper raw seams hidden under the crown.
left=alpha_mask(f,shape_mask([(0,340),(520,340),(550,570),(560,1312),(0,1312)],0))
right=alpha_mask(f,shape_mask([(700,320),(1198,320),(1198,1311),(690,1311),(735,520)],0))
left=aff(left,0.80,0.742,111,87);right=aff(right,0.80,0.742,111,87)
def bend_registered(img,amount):
 a=np.array(img,dtype=np.float32)/255;a[:,:,:3]*=a[:,:,3:4]
 yy,xx=np.indices((H,W),dtype=np.float32);t=np.clip((yy-495)/260,0,1);t=t*t*(3-2*t);dx=amount*t
 r=np.stack([map_coordinates(a[:,:,i],[yy,xx-dx],order=1,mode='constant',cval=0,prefilter=False) for i in range(4)],-1);r[:,:,:3]=np.divide(r[:,:,:3],r[:,:,3:4],out=np.zeros_like(r[:,:,:3]),where=r[:,:,3:4]>1e-6);return Image.fromarray(np.uint8(np.clip(np.round(r*255),0,255)))
left=bend_registered(left,37);right=bend_registered(right,-18)
# crown includes actual authored side fringes but not long dangling locks.
capmask=shape_mask([(0,0),(1198,0),(1198,530),(800,530),(750,540),(710,550),(650,560),(550,560),(500,540),(445,520),(0,520)],1.2)
front=alpha_mask(fc,capmask)
# Smoothly reposition existing front-fringe strands away from the original lash line;
# no rectangular removal or destructive cut through an individual lock.
def open_fringe(img):
 a=np.array(img,dtype=np.float32)/255;a[:,:,:3]*=a[:,:,3:4]
 yy,xx=np.indices((H,W),dtype=np.float32)
 # Compact smooth inverse-map, tied at scalp and cheeks. Shared for all overlapping front layers.
 def bump(x,c,r):
  t=np.clip(1-np.abs(x-c)/r,0,1);return t*t*(3-2*t)
 dx=-29*bump(xx,489,103)*bump(yy,382,91)-18*bump(xx,625,87)*bump(yy,383,90)
 r=np.stack([map_coordinates(a[:,:,i],[yy,xx-dx],order=1,mode='constant',cval=0,prefilter=False) for i in range(4)],-1)
 r[:,:,:3]=np.divide(r[:,:,:3],r[:,:,3:4],out=np.zeros_like(r[:,:,:3]),where=r[:,:,3:4]>1e-6)
 return Image.fromarray(np.uint8(np.clip(np.round(r*255),0,255)))
front=open_fringe(front);left=open_fringe(left);right=open_fringe(right)
# Actual isolated new accessory sheet; combined right horn+bow is honestly one complete piece, not two independent motion parts.
acc=load('accessories')
hornL=place_fit(acc.crop((180,150,440,660)),(370,55,125,242))
ahoge=place_fit(acc.crop((435,18,790,365)),(476,0,196,153))
# Source right horn and bow are connected; maintain rigid same-head relationship in this prototype.
hornBow=place_fit(acc.crop((780,145,1312,1199)),(684,55,235,633))
# Same authored combined plate split strictly by visual depth at the bow/rosette; both halves remain in same head group.
bowMask=shape_mask([(728,276),(751,259),(785,268),(798,286),(827,260),(882,257),(925,278),(940,340),(940,700),(715,700),(717,466),(708,363)],1)
bowAll=alpha_mask(hornBow,bowMask)
hornBow=alpha_mask(hornBow,Image.fromarray(255-np.array(bowMask)))
# Tail ribbons hang behind the front braid; rosette and tied bow remain in front.
# Same generated plate, exact registration, fixed same-head relationship.
bowTail=alpha_mask(bowAll,shape_mask([(0,405),(1198,405),(1198,1311),(0,1311)],0.8))
bowFront=alpha_mask(bowAll,shape_mask([(0,0),(1198,0),(1198,414),(0,414)],0.8))

# Rendering bounding padding avoids clipped tips. All textures have original registered own paint.
parts=[]
def add(id,img,pivot,group):
 img=clean(img,75);bb=img.getchannel('A').getbbox();
 if not bb:raise RuntimeError(id+' empty')
 crop=img.crop(bb);name=id+'.png';crop.save(OUT/name)
 parts.append({'id':id,'png':name,'origin':[bb[0]+PAD,bb[1]+PAD],'pivot':[pivot[0]+PAD,pivot[1]+PAD],'group':group})
add('Wing_L',wl,(320,682),'wingL');add('Wing_R',wr,(880,682),'wingR');add('BackHair',rear,(596,230),'rearHair')
add('FaceFull',head,(605,547),'head');add('BodyFull',body,(605,1110),'body');add('Brow_L',browL,(525,341),'head');add('Brow_R',browR,(659,337),'head')
add('Horn_L',hornL,(444,240),'head');add('HornBow_R',hornBow,(747,240),'head');add('BowTail',bowTail,(782,360),'head')
add('LongLock_L',left,(470,430),'frontL');add('Braid_R',right,(735,430),'frontR');add('FrontBang',front,(600,170),'head');add('Ahoge',ahoge,(544,127),'ahoge');add('BowFront',bowFront,(782,360),'head')
manifest={'canvas':[W+2*PAD,H+2*PAD],'padding':PAD,'master':[W,H],'parts':parts,'note':'part model independently generated complete underlying head, body, hair and wings; visible master details preserved; complete new accessories; right horn plus ornament are one combined plate.'};(OUT/'model.json').write_text(json.dumps(manifest,indent=2))
comp=Image.new('RGBA',tuple(manifest['canvas']));
for p in parts:comp.alpha_composite(Image.open(OUT/p['png']),tuple(p['origin']))
comp.save(ROOT/'body-composite-noeyes.png')
# For assembly only, add original visible eyes and lips into a test composite by tightly cropping exact regions and masking to skin; not final renderer.
# Reader must use independent generated eyes, mouth; this is neutral alignment visual proof only.
z=Image.new('RGBA',(W,H))
# Exact visible neutral eye/lip source patches only inside actual tiny face polygons; final renderer will replace with registered independent plates.
for pts in [[(472,378),(484,369),(508,363),(537,365),(555,374),(574,388),(568,399),(544,405),(507,402),(480,393)],[(622,379),(640,367),(661,361),(685,357),(720,369),(712,384),(699,395),(670,401),(643,401),(624,392)],[(576,464),(604,461),(631,464),(633,477),(602,481),(575,477)]]:
 z.alpha_composite(alpha_mask(master,shape_mask(pts,1.2)))
cp=comp.copy();cp.alpha_composite(z,(PAD,PAD));cp.alpha_composite(front,(PAD,PAD));cp.alpha_composite(bowFront,(PAD,PAD));cp.save(ROOT/'alignment-preview.png')
print('parts',len(parts),manifest['canvas'])
