from PIL import Image,ImageDraw,ImageFilter
from scipy.ndimage import label,binary_dilation
import numpy as np,pathlib,json,os
R=pathlib.Path(os.environ.get('BAI_FULLBODY','/tmp/bai-fullbody'));O=R/'model';W,H=1055,1491;P=48

def clean(im,minsize=500):
 a=np.array(im.convert('RGBA'));lab,n=label(a[:,:,3]>35);cnt=np.bincount(lab.ravel());keep=cnt>minsize;keep[0]=False;mask=binary_dilation(keep[lab],iterations=3);a[~mask,3]=0;a[a[:,:,3]>=250,3]=255;a[a[:,:,3]==0,:3]=0;return Image.fromarray(a)
def masked(im,points,blur=1):
 mask=Image.new('L',im.size);ImageDraw.Draw(mask).polygon(points,fill=255);mask=mask.filter(ImageFilter.GaussianBlur(blur));a=np.array(im);a[:,:,3]=(a[:,:,3].astype(np.uint16)*np.array(mask,dtype=np.uint16)//255).astype(np.uint8);a[a[:,:,3]==0,:3]=0;return Image.fromarray(a)
# True complete back-hair plate; remove duplicate ahoge, preserve proximal crown and reduce lower hanging length to seated scale.
raw=clean(Image.open(R/'rear-hair.png'));rear=Image.new('RGBA',(W,H));upper=raw.crop((0,82,W,340)).resize((980,258),Image.Resampling.LANCZOS);lower=raw.crop((0,340,W,H)).resize((980,770),Image.Resampling.LANCZOS)
# Width central align; root is behind face/fringe, lower area fully repainted original hair.
rear.alpha_composite(upper,(37,82));rear.alpha_composite(lower,(37,340));rear=clean(rear)
# Source garment generator drew hanging extra sleeves despite instruction; isolate core along real armhole seam.
# Full hidden chest/shoulder material exists; no fake skin or inferred cloth. Cut outside sleeve and waist overlap.
raw=clean(Image.open(R/'torso-skirt.png'));pts=[(488,346),(570,346),(578,372),(593,389),(635,405),(667,419),(690,426),(686,454),(680,484),(662,509),(651,542),(644,580),(634,616),(622,650),(620,680),(630,704),(638,728),(609,745),(568,745),(535,735),(484,745),(427,745),(415,727),(434,697),(441,680),(434,652),(420,622),(412,590),(401,555),(394,521),(382,488),(370,457),(356,429),(389,415),(437,406),(475,382)]
torso=masked(raw,pts,1.1)
# Garment plate had painted empty collar interior. The real complete neck plate sits behind it;
# remove only the collar interior (not the white pointed lapels), allowing true neck paint to show.
c=Image.new('L',(W,H));ImageDraw.Draw(c).polygon([(497,357),(559,357),(567,364),(565,375),(552,386),(531,393),(510,384),(496,372),(491,365)],fill=255);c=c.filter(ImageFilter.GaussianBlur(1.2));a=np.array(torso);a[:,:,3]=(a[:,:,3].astype(np.uint16)*(255-np.array(c,dtype=np.uint16))//255).astype(np.uint8);a[a[:,:,3]==0,:3]=0;torso=Image.fromarray(a)
layers=[]
def add(n,im,pivot,order,group):
 bb=im.getchannel('A').getbbox();assert bb;im.crop(bb).save(O/(n+'.png'));layers.append({'id':n,'file':n+'.png','origin':[bb[0]+P,bb[1]+P],'pivot':[pivot[0]+P,pivot[1]+P],'group':group,'order':order})
add('BackHair',rear,(530,185),10,'rearHair');add('TorsoCore',torso,(527,802),48,'body')
(Path if False else O/'body-layers.json').write_text(json.dumps({'layers':layers,'groups':[{'id':'rearHair','pivot':[530+P,185+P],'motion':{'rotate':{'hairX':.95},'dx':{'headX':2.4},'dy':{'headY':1.6}}}]},indent=2));print('body',layers)
