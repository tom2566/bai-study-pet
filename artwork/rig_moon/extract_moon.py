#!/usr/bin/env python3
"""Deterministic visible-pixel extraction from original silver_idle.png.
Disjoint ownership, no redraw/inpainting. Masks are authored conservative visible polygons.
Unknown underlay masks are warnings, not texture or inferred complete anatomy.
"""
from pathlib import Path
import argparse,json,hashlib
from PIL import Image,ImageDraw
import numpy as np
from scipy.ndimage import binary_dilation,distance_transform_edt

W,H=1055,1491
# Foreground-first ownership. Screen coordinates are original pixel-edge values.
# A few cut-edge guard regions intentionally stay with base to avoid false independent art.
# Entries are name, bone, pivot, draw order, motion policy, RGB legend, polygons.
PARTS=[
("head_face_guard","head",(500,390),80,"rigid head group; includes inseparable front fringe around eyes, never independently rotate facial plate",(248,130,128),[[(383,276),(405,267),(435,253),(462,229),(467,216),(489,231),(524,253),(555,256),(578,265),(595,279),(617,267),(641,250),(626,278),(612,297),(603,310),(588,315),(583,340),(571,363),(550,385),(528,416),(507,407),(483,399),(458,389),(436,371),(416,348),(402,323)]]),
("horn_left","horn_left",(326,212),72,"parent head only; buried root unknown",(255,177,76),[[(274,91),(291,81),(315,82),(333,93),(348,118),(354,145),(350,181),(339,214),(322,244),(303,225),(298,200),(302,160),(309,132),(309,113),(296,99)]]),
("horn_right","horn_right",(562,170),73,"parent head only; buried root unknown",(255,211,92),[[(516,31),(529,28),(556,28),(572,34),(555,45),(553,64),(567,83),(580,103),(594,130),(598,157),(585,183),(562,193),(537,181),(530,157),(530,132),(523,108),(518,83),(516,60)]]),
("ahoge","ahoge",(406,137),76,"small tilt around crown; fixed root",(242,232,94),[[(396,139),(371,120),(356,95),(352,72),(354,50),(366,30),(387,13),(414,4),(447,2),(466,11),(484,24),(491,42),(483,55),(465,64),(462,55),(476,45),(478,35),(468,21),(450,12),(427,12),(410,24),(399,43),(394,63),(393,85),(398,110),(415,127)]]),
("hair_bow","head",(637,253),78,"ribbon tip motion only; roots and hair unknown",(240,110,204),[[(555,187),(580,172),(609,171),(629,190),(641,174),(665,191),(683,174),(706,168),(710,200),(749,228),(738,274),(723,296),(697,300),(727,322),(764,343),(791,371),(797,393),(775,377),(758,377),(779,414),(784,450),(772,477),(749,494),(734,489),(750,463),(742,436),(722,408),(703,389),(695,357),(674,347),(660,328),(640,309),(620,318),(603,300),(596,275),(585,253),(570,239),(555,221)]]),
("hair_braid","hair_braid",(595,322),77,"small delayed motion; face/hair root fixed",(236,124,164),[[(580,310),(598,305),(612,316),(624,336),(628,358),(630,385),(626,417),(621,446),(618,471),(610,499),(601,526),(586,555),(567,578),(550,585),(545,567),(557,544),(571,515),(577,485),(581,450),(578,421),(578,390),(581,359)]]),
("hair_crown_front","head",(502,392),75,"same head transform as face_guard, front fringe cannot separate near eyes",(204,101,223),[[(311,228),(324,189),(346,145),(365,119),(395,108),(427,96),(468,92),(504,94),(535,105),(554,120),(570,149),(591,175),(597,201),(579,229),(574,266),(554,283),(530,267),(505,250),(483,234),(465,216),(464,239),(470,257),(482,274),(494,294),(513,309),(502,323),(471,306),(455,291),(439,279),(423,295),(408,311),(399,329),(399,352),(389,362),(373,344),(365,318),(357,291),(352,267),(341,278),(329,308),(314,333),(298,343),(279,344),(269,337),(290,330),(300,312),(304,287)]]),
("hair_front_locks","hair_lock",(383,330),70,"only tip-local deformation; neck/face mixed hair uncertain",(169,121,235),[[(309,264),(327,231),(350,217),(367,249),(378,291),(386,338),(404,371),(425,393),(442,408),(446,440),(459,467),(450,501),(436,532),(414,558),(386,580),(357,593),(333,601),(303,617),(289,646),(272,665),(248,673),(227,665),(211,650),(207,628),(225,606),(251,589),(277,574),(312,553),(344,525),(366,492),(379,461),(384,429),(382,402),(366,388),(350,366),(344,342),(340,320),(330,337),(317,361),(313,391),(322,418),(331,440),(323,456),(310,435),(303,407),(301,379),(302,348),(308,322)]]),
("front_hand","hand_near",(343,684),92,"locked to front forearm until hidden palm provided",(255,126,101),[[(201,711),(208,692),(219,675),(239,664),(263,657),(286,655),(309,659),(327,664),(341,672),(347,690),(342,707),(326,710),(306,704),(288,703),(270,710),(252,723),(233,735),(217,736),(207,731)]]),
("back_hand_visible","hand_far",(288,672),91,"only partial visible fingers; not a whole second hand",(255,155,109),[[(185,710),(196,692),(209,675),(221,668),(235,667),(233,680),(221,693),(215,711),(206,720),(195,724),(189,719)]]),
("front_sleeve","arm_near",(645,568),90,"coupled shoulder/elbow/cuff; original near sleeve only, arm underlay missing",(118,193,242),[[(612,530),(640,534),(676,545),(692,561),(716,580),(747,607),(777,629),(793,643),(772,676),(750,707),(730,737),(737,765),(731,792),(704,807),(676,810),(649,798),(625,782),(606,800),(595,816),(579,830),(550,846),(530,847),(500,839),(475,826),(448,804),(425,784),(416,760),(390,757),(363,751),(354,735),(347,714),(352,694),(342,674),(365,654),(382,649),(403,658),(425,667),(450,664),(482,663),(509,659),(533,636),(557,608),(574,582),(587,561)]]),
("rear_sleeve","arm_far",(362,575),88,"only visible forearm/sleeve behind lap. Missing full shoulder and palm",(87,168,230),[[(278,605),(316,579),(346,557),(371,556),(393,572),(405,595),(417,622),(434,642),(447,662),(432,671),(411,662),(386,657),(361,660),(340,673),(321,663),(294,661),(264,665),(240,671),(222,664),(237,644),(257,625)]]),
("near_boot","boot_near",(379,1175),87,"visible boot nearly complete; hidden medial overlap remains",(99,226,153),[[(337,1172),(344,1152),(356,1146),(381,1135),(409,1120),(425,1123),(429,1141),(427,1156),(437,1175),(435,1192),(451,1214),(470,1237),(487,1264),(493,1285),(482,1301),(468,1311),(455,1308),(448,1322),(460,1343),(465,1366),(466,1393),(454,1415),(432,1445),(411,1470),(398,1481),(386,1471),(376,1456),(370,1439),(365,1417),(368,1390),(370,1364),(373,1340),(373,1319),(373,1284),(366,1256),(354,1224),(345,1202)]]),
("far_boot","boot_far",(326,1180),86,"inner overlap hidden by near boot; independent lift needs underlay",(75,204,117),[[(285,1173),(297,1162),(325,1162),(350,1180),(354,1208),(368,1231),(375,1261),(382,1281),(382,1319),(382,1342),(380,1361),(377,1390),(377,1419),(381,1440),(372,1452),(353,1460),(340,1467),(329,1462),(320,1445),(316,1420),(315,1390),(315,1359),(322,1330),(320,1310),(312,1287),(307,1267),(301,1235),(294,1210),(286,1193)]]),
("near_shin","shin_near",(285,748),85,"visible knee-to-sock only; independent spread constrained by thigh/skirt underlay",(134,237,190),[[(248,738),(272,711),(289,703),(312,708),(334,722),(356,744),(371,774),(379,809),(387,848),(386,891),(390,930),(398,968),(405,1012),(393,1030),(392,1050),(401,1078),(401,1104),(409,1135),(392,1151),(374,1164),(352,1173),(337,1155),(328,1125),(316,1095),(305,1064),(294,1038),(281,1006),(267,973),(256,943),(245,913),(239,880),(235,850),(232,818),(234,786),(238,761)]]),
("far_shin","shin_far",(205,755),84,"visible shin only; hidden near-side contour incomplete",(107,217,171),[[(158,760),(173,737),(196,721),(221,718),(242,730),(248,753),(242,791),(239,821),(245,857),(250,887),(263,923),(277,959),(290,992),(304,1029),(313,1058),(322,1083),(332,1110),(337,1140),(328,1163),(309,1174),(298,1166),(289,1148),(282,1124),(271,1096),(255,1071),(237,1045),(220,1015),(205,985),(188,953),(175,922),(162,888),(155,850),(154,822),(150,794)]]),
("torso_chest","thorax",(522,665),65,"front chest/neck including fixed bow; hidden skin beneath braid/sleeve unknown",(86,160,216),[[(414,405),(448,412),(471,423),(488,438),(500,427),(518,410),(540,415),(557,433),(575,431),(597,421),(623,420),(650,423),(673,432),(694,448),(704,467),(702,497),(693,520),(682,541),(674,558),(658,577),(638,598),(615,620),(592,641),(568,658),(541,675),(514,681),(476,677),(445,662),(424,640),(411,614),(401,583),(393,554),(385,525),(384,484),(397,455)]]),
("skirt_front_left","pelvis",(260,826),59,"cloth panel, only tip swing; inner lining unknown",(106,200,225),[[(161,766),(140,789),(119,818),(91,853),(75,888),(61,916),(82,936),(94,964),(81,1002),(91,1034),(117,1055),(120,1086),(104,1115),(83,1140),(66,1172),(85,1199),(110,1212),(108,1241),(133,1265),(159,1285),(182,1325),(194,1327),(193,1292),(183,1259),(194,1225),(217,1191),(237,1165),(249,1133),(261,1101),(252,1063),(231,1023),(211,980),(190,942),(176,904),(162,859),(151,818)]]),
("skirt_front_right","pelvis",(572,827),60,"front jacket and skirt lower drape; fixed inner seams",(80,187,220),[[(385,773),(420,768),(451,789),(477,817),(507,836),(536,842),(560,840),(599,808),(631,807),(658,823),(677,845),(700,875),(714,906),(724,942),(741,965),(751,995),(760,1011),(747,1026),(720,1039),(697,1047),(677,1067),(681,1100),(700,1134),(706,1171),(720,1203),(733,1218),(724,1240),(699,1260),(670,1285),(645,1318),(628,1346),(623,1296),(614,1267),(584,1243),(548,1218),(511,1192),(489,1157),(470,1130),(465,1101),(451,1064),(436,1031),(422,992),(412,950),(405,911),(400,868),(398,827)]]),
("wing_left_distal","wing_left",(256,480),15,"outer membrane/wing tip only; root must stay fixed; inner wing/hair occlusion unknown",(122,134,249),[[(68,695),(72,665),(84,634),(106,596),(132,553),(158,520),(183,478),(218,447),(251,420),(281,401),(310,386),(313,391),(295,410),(285,436),(286,461),(293,481),(298,489),(278,505),(263,526),(249,550),(232,568),(219,587),(209,606),(194,629),(183,624),(187,608),(174,597),(160,590),(144,592),(127,604),(109,621),(91,645),(77,671)]]),
("wing_right_distal","wing_right",(828,482),16,"outer membrane/wing tip only; hair crossings pinned",(115,154,249),[[(770,390),(789,387),(816,393),(844,403),(871,420),(901,447),(926,478),(953,511),(977,549),(998,587),(1016,629),(1030,667),(1034,708),(1027,690),(1016,673),(1004,655),(987,636),(969,619),(952,607),(934,601),(917,602),(900,607),(887,622),(880,645),(881,666),(870,650),(858,621),(848,603),(830,582),(814,561),(807,541),(813,517),(816,492),(805,467),(794,445),(782,421),(772,407)]]),
("tail_distal","tail",(855,1031),10,"rotate distal arc around inner root; root hidden under coat and hair; do not swing whole isolated layer",(196,168,244),[[(874,718),(889,705),(913,697),(942,700),(970,711),(995,728),(1014,752),(1033,784),(1045,821),(1052,858),(1052,901),(1043,944),(1027,982),(1004,1019),(978,1052),(944,1083),(906,1107),(865,1132),(819,1154),(774,1167),(727,1172),(690,1170),(681,1152),(689,1129),(699,1114),(720,1097),(752,1082),(786,1060),(816,1032),(850,1009),(879,984),(909,954),(927,927),(943,894),(952,860),(953,829),(949,797),(937,771),(923,749),(904,735),(888,729)]]),
("hair_back_left","hair_back",(348,430),30,"visible rear hair strand loops only; mixed wing intersections",(167,139,223),[[(308,426),(331,421),(350,435),(361,453),(350,484),(318,521),(290,552),(262,583),(234,610),(224,634),(239,652),(254,659),(273,650),(287,633),(288,658),(269,680),(243,686),(213,678),(193,662),(176,661),(138,678),(109,700),(86,720),(76,737),(78,757),(98,776),(117,781),(134,771),(145,748),(151,768),(143,792),(120,800),(96,797),(73,783),(57,763),(53,737),(66,713),(89,691),(111,673),(143,655),(175,646),(195,634),(204,616),(224,592),(254,563),(282,537),(304,512),(314,483)]]),
("hair_back_right","hair_back",(659,382),31,"long curls outside silhouette can lag; near-shoulder crossings stay fixed",(172,149,213),[[(654,352),(680,345),(707,358),(728,390),(747,444),(770,472),(797,486),(821,487),(816,504),(803,516),(796,536),(807,563),(829,589),(850,622),(863,655),(859,685),(842,707),(820,718),(806,710),(808,692),(829,681),(835,667),(832,646),(821,627),(797,602),(773,573),(751,552),(727,525),(704,495),(687,460),(669,428)]]),
("hair_back_curls","hair_back",(724,649),32,"distal curls only; coat/tail overlaps need hidden art",(186,149,222),[[(746,640),(773,645),(799,665),(818,686),(847,706),(856,732),(852,758),(834,778),(813,787),(793,784),(791,800),(823,804),(862,814),(891,834),(910,858),(917,886),(907,903),(887,909),(866,906),(846,896),(830,884),(812,875),(787,866),(777,881),(789,905),(813,922),(842,932),(867,929),(883,917),(881,946),(862,963),(839,970),(802,963),(773,942),(752,913),(743,882),(746,852),(760,824),(766,791),(762,759),(752,723),(741,688)]]),
]
# Missing underlay masks: conservative regions where original flat plate is obstructed.
# Coordinates are NOT claims of hidden shape, and are never used as alpha/pixels.
MISSING={
"head_face_guard":[[(399,205),(475,200),(558,221),(598,261),(602,326),(567,383),(533,425),(462,412),(412,363),(388,308)]],
"horn_left":[[(305,207),(355,174),(357,251),(315,273)]],
"horn_right":[[(533,151),(591,140),(599,210),(545,221)]],
"ahoge":[[(383,111),(417,99),(445,129),(424,155),(391,149)]],
"hair_bow":[[(596,223),(699,232),(724,345),(651,383),(598,327)]],
"hair_braid":[[(548,309),(621,299),(632,454),(581,534),(548,514)]],
"hair_front_locks":[[(334,291),(450,316),(458,485),(374,588),(302,594)]],
"hair_crown_front":[[(350,200),(579,199),(598,323),(416,351),(361,305)]],
"front_hand":[[(184,654),(349,649),(367,728),(222,758),(184,723)]],
"back_hand_visible":[[(184,651),(330,649),(369,733),(199,741)]],
"front_sleeve":[[(540,515),(707,513),(782,664),(713,840),(416,851),(351,739),(377,652)]],
"rear_sleeve":[[(257,551),(430,504),(474,639),(412,721),(253,707)]],
"near_boot":[[(306,1153),(375,1118),(425,1200),(418,1461),(348,1482),(317,1426)]],
"far_boot":[[(315,1138),(394,1133),(432,1240),(413,1479),(336,1477),(322,1332)]],
"near_shin":[[(220,693),(352,672),(422,805),(445,1028),(426,1158),(306,1164),(246,1007)]],
"far_shin":[[(177,694),(300,669),(390,786),(398,1098),(346,1182),(277,1170),(237,1031)]],
"torso_chest":[[(375,386),(672,379),(718,575),(655,696),(393,706)]],
"skirt_front_left":[[(128,730),(279,700),(337,1030),(262,1260),(157,1323),(104,1188)]],
"skirt_front_right":[[(360,740),(730,736),(772,1002),(717,1217),(629,1347),(489,1199)]],
"wing_left_distal":[[(260,387),(399,373),(421,484),(352,610),(228,647),(236,553)]],
"wing_right_distal":[[(652,360),(813,382),(873,573),(831,648),(714,548)]],
"tail_distal":[[(585,956),(852,936),(913,1040),(783,1178),(623,1191)]],
"hair_back_left":[[(188,388),(420,361),(441,595),(272,706),(101,802)]],
"hair_back_right":[[(610,331),(795,365),(858,605),(822,739),(673,532)]],
"hair_back_curls":[[(697,612),(849,641),(912,875),(865,986),(721,907)]],
}
# Skeleton coordinates in px. IDs topological order and intentionally conservative.
BONES=[
("root",None,(523,805)),("pelvis","root",(523,805)),("thorax","pelvis",(510,662)),("head","thorax",(500,390)),
("horn_left","head",(326,212)),("horn_right","head",(562,170)),("ahoge","head",(406,137)),
("hair_braid","head",(595,322)),("hair_lock","head",(383,330)),("hair_back","head",(660,405)),
("arm_near","thorax",(645,568)),("hand_near","arm_near",(343,684)),
("arm_far","thorax",(362,575)),("hand_far","arm_far",(288,672)),
("shin_near","pelvis",(285,748)),("boot_near","shin_near",(379,1175)),
("shin_far","pelvis",(205,755)),("boot_far","shin_far",(326,1180)),
("wing_left","thorax",(256,480)),("wing_right","thorax",(828,482)),("tail","pelvis",(855,1031)),
]
def poly_mask(polys):
 im=Image.new("1",(W,H));d=ImageDraw.Draw(im)
 for poly in polys:d.polygon(poly,fill=1)
 return np.asarray(im,dtype=bool)
def bounds(m):
 ys,xs=np.nonzero(m)
 if not len(xs):return None
 return int(xs.min()),int(ys.min()),int(xs.max()+1),int(ys.max()+1)
def mesh_for(roi,bone_id,name,bone_lookup):
 x,y,w,h=roi
 # Correct source rectangles, each vertex carries one bone weight in v1.
 # Runtime can choose finer resolution or dual-weight mesh. No claim of rig-ready hidden geometry.
 xx=np.linspace(x,x+w, min(9,max(2,(w+49)//50+1))).tolist()
 yy=np.linspace(y,y+h, min(13,max(2,(h+49)//50+1))).tolist()
 def smooth(v):
  v=max(0.,min(1.,v));return v*v*(3-2*v)
 def weights(a,b):
  parent=None; k=1.0
  if name=="wing_left_distal":
   parent="thorax";k=smooth((260-a)/105)
  elif name=="wing_right_distal":
   parent="thorax";k=smooth((a-800)/145)
  elif name=="tail_distal":
   parent="pelvis";k=smooth(((1115-b)+(max(0,a-790)*.6))/255)
  elif name=="ahoge":
   parent="head";k=smooth((118-b)/74)
  if parent is None:
   return [{"boneId":bone_id,"weight":1.0}]
  return [{"boneId":bone_lookup[parent],"weight":round(1-k,7)},{"boneId":bone_id,"weight":round(k,7)}]
 vertices=[{"source":[round(a,5),round(b,5)],"uv":[round(a-x,5),round(b-y,5)],"weights":weights(a,b)} for b in yy for a in xx]
 cols=len(xx);tri=[]
 for j in range(len(yy)-1):
  for i in range(cols-1):
   a=j*cols+i;b=a+1;c=a+cols+1;d=a+cols;tri.extend([[a,b,c],[a,c,d]])
 return {"vertices":vertices,"triangles":tri,"note":"source rectangle grid; distal wings/tail/ahoge have conservative inherited parent weights; other layers have one-bone structural reference, not inferred anatomical mesh"}
def main():
 ap=argparse.ArgumentParser()
 ap.add_argument("--source",type=Path,default=Path(__file__).resolve().parents[2]/"assets"/"silver_idle.png")
 ap.add_argument("--out",type=Path,default=Path(__file__).resolve().parent/"generated")
 ap.add_argument("--fringe",action="store_true",help="Capture conservative nearest residual outer antialias fringe for the four safe distal plates")
 args=ap.parse_args()
 out=args.out;out.mkdir(parents=True,exist_ok=True);(out/"layers").mkdir(exist_ok=True);(out/"unknown").mkdir(exist_ok=True)
 original=np.array(Image.open(args.source).convert("RGBA"));assert original.shape==(H,W,4)
 active=original[:,:,3]>0
 owners=np.zeros((H,W),np.uint8)
 specs=[]
 for i,(name,bone,pivot,z,policy,color,polys) in enumerate(PARTS,1):
  owned=poly_mask(polys)&active&(owners==0);owners[owned]=i
  specs.append((i,name,bone,pivot,z,policy,color,polys,owned))
 fringe_pixels=0
 if args.fringe:
  # The hand-traced polygons deliberately err on the safe side. Attach
  # nearby previously-unclassified silhouettes to the closest safe plate
  # only at the original outer alpha boundary; never steal already-owned
  # pixels or invent material under another component.
  z,idx=distance_transform_edt(owners==0,return_indices=True)
  nearest=owners[idx[0],idx[1]]
  safeids=[a[0] for a in specs if a[1] in {"wing_left_distal","wing_right_distal","tail_distal","ahoge"}]
  exterior=distance_transform_edt(original[:,:,3]>=20)
  capture=active&(owners==0)&np.isin(nearest,safeids)&(z<=18)&(exterior<=13)
  owners[capture]=nearest[capture]
  fringe_pixels=int(capture.sum())
  specs=[(*v[:8],owners==v[0]) for v in specs]
 residual=active&(owners==0);rid=len(specs)+1;owners[residual]=rid
 specs.append((rid,"base_guard_unclassified","pelvis",(523,805),40,"conservative catch-all includes ambiguous hair/coats/roots; keep fixed until separately traced", (94,105,130),[],residual))
 bones=[{"id":i,"name":n,"parent":next((j for j,(v,_,__) in enumerate(BONES) if v==p),-1),"bindPivot":list(pivot),"localRotation":0,"localTranslation":[0,0],"scale":[1,1]} for i,(n,p,pivot) in enumerate(BONES)]
 bone_lookup={v["name"]:v["id"] for v in bones}
 comp=np.zeros_like(original);layers=[];guard=np.zeros_like(active);unknown_union=np.zeros_like(active)
 legend_y=0
 for i,name,bone,pivot,z,policy,color,polys,own in specs:
  b=bounds(own)
  if b is None:continue
  x0,y0,x1,y1=b;roi=[x0,y0,x1-x0,y1-y0]
  mask=own[y0:y1,x0:x1];tile=original[y0:y1,x0:x1].copy();tile[~mask]=0
  path=f"layers/{name}.png";Image.fromarray(tile,"RGBA").save(out/path)
  comp[y0:y1,x0:x1][mask]=tile[mask]
  # Potential missing underlay is just the part of hand-traced warning polygon
  # occupied by other original visible components. Interior shared edge warning
  # separately: partition boundary within the existing rendered silhouette.
  missing=poly_mask(MISSING.get(name,[]))&active&~own
  edge=(binary_dilation(own,iterations=4)&active&~own)
  unknown=missing|edge
  if name=="base_guard_unclassified":unknown=edge
  guard|=edge;unknown_union|=unknown
  um=f"unknown/{name}.png";Image.fromarray(unknown.astype(np.uint8)*255,"L").save(out/um)
  meta={"id":name,"boneId":bone_lookup[bone],"drawOrder":z,"roi":dict(zip(["x","y","w","h"],roi)),"sourceOrigin":[x0,y0],"restPivot":list(pivot),"png":path,"visiblePixels":int(own.sum()),"rgbaSha256":hashlib.sha256(tile.tobytes()).hexdigest(),"policy":policy,"legendRGB":color,"boundary":{"unknownOcclusionMask":um,"unknownOcclusionWarningPixels":int(unknown.sum()),"interpretation":"warning footprint on other visible components, NOT hidden-pixel recovery or proof of anatomical silhouette","fixedCutEdgeWarningPixels":int(edge.sum()),"tracedPolygons":polys},"safeMotionCandidate":name in {"wing_left_distal","wing_right_distal","tail_distal","ahoge"},"mesh":mesh_for(roi,bone_lookup[bone],name,bone_lookup)}
  layers.append(meta)
 # verify independent rest reconstruction from actual cropped PNG files and nonoverlap
 reread=np.zeros_like(original);occupancy=np.zeros_like(owners)
 for layer in sorted(layers,key=lambda k:k["drawOrder"]):
  q=layer["roi"];x,y,w,h=(q[k] for k in ("x","y","w","h"));img=np.array(Image.open(out/layer["png"]).convert("RGBA"));m=img[:,:,3]>0;occupancy[y:y+h,x:x+w]+=m.astype(np.uint8);reread[y:y+h,x:x+w][m]=img[m]
 expected=original.copy();expected[~active]=0
 assert np.array_equal(comp,expected) and np.array_equal(reread,expected)
 assert np.array_equal(occupancy,active.astype(np.uint8))
 pm=lambda arr: np.concatenate(((arr[:,:,:3].astype(np.uint16)*arr[:,:,3:4].astype(np.uint16)+127)//255,arr[:,:,3:4]),axis=2).astype(np.uint8)[:,:, [2,1,0,3]]
 assert np.array_equal(pm(reread),pm(original))
 # Reconstruct exact fixed base excluding only the four conservative runtime candidates.
 fixed=np.zeros_like(original)
 safe=[layer for layer in layers if layer["safeMotionCandidate"]]
 for layer in layers:
  if layer["safeMotionCandidate"]:continue
  q=layer["roi"];x,y,w,h=(q[k] for k in ("x","y","w","h"));img=np.array(Image.open(out/layer["png"]).convert("RGBA"));m=img[:,:,3]>0;fixed[y:y+h,x:x+w][m]=img[m]
 Image.fromarray(fixed,"RGBA").save(out/"safe_base.png")
 fixed_rest=fixed.copy()
 for layer in safe:
  q=layer["roi"];x,y,w,h=(q[k] for k in ("x","y","w","h"));img=np.array(Image.open(out/layer["png"]).convert("RGBA"));m=img[:,:,3]>0;fixed_rest[y:y+h,x:x+w][m]=img[m]
 assert np.array_equal(fixed_rest,reread)
 Image.fromarray(reread,"RGBA").save(out/"rest_reconstruction.png")
 Image.fromarray(owners,"L").save(out/"ownership.png")
 Image.fromarray(unknown_union.astype(np.uint8)*255,"L").save(out/"unknown_union.png")
 # Exact premultiplied byte copy, optional runtime-friendly single full reference.
 (out/"rest.pmbgra").write_bytes(pm(reread).tobytes())
 manifest={"schema":"bai.visible-layer-rig.v1","source":str(args.source.name),"sourceSHA256":hashlib.sha256(args.source.read_bytes()).hexdigest(),"canvas":{"w":W,"h":H,"coordinateSystem":"source pixel-edge, x right y down"},"layerPixelFormat":"straight RGBA PNG; runtime decode to premultiplied BGRA (round(c*a/255))","safeBase":"safe_base.png","safeMovingLayerIds":[layer["id"] for layer in safe],"ownershipPolicy":"each visible pixel assigned once, foreground-first traced polygons, residual guard unchanged. Pixels partly covered in source are baked composite and not recovered.","bones":bones,"layers":sorted(layers,key=lambda k:k["drawOrder"]),"fringeCapturePixels":fringe_pixels,"verification":{"visiblePixels":int(active.sum()),"overlapPixels":int((occupancy>1).sum()),"restVisibleRGBAUnequalPixels":int((reread!=expected).any(-1).sum()),"restPremultipliedBGRAUnequalPixels":int((pm(reread)!=pm(original)).any(-1).sum()),"sourceInvisibleRGBIgnoredPixels":int((~active&original[:,:,:3].any(-1)).sum()),"unknownUnionWarnings":int(unknown_union.sum())}}
 (out/"manifest.json").write_text(json.dumps(manifest,ensure_ascii=False,indent=2),encoding="utf-8")
 # ownership overlay and contact sheet, nonproduction diagnostic only
 col=np.zeros((H,W,4),np.uint8)
 for i,name,bone,pivot,z,policy,color,polys,own in specs:
  col[own,:3]=color;col[own,3]=154
 bg=Image.new("RGBA",(W,H),(30,35,45,255));bg.alpha_composite(Image.fromarray(expected));bg.alpha_composite(Image.fromarray(col))
 d=ImageDraw.Draw(bg)
 for i,name,bone,pivot,z,policy,color,polys,own in specs:
  if not own.any():continue
  px,py=pivot;d.ellipse((px-5,py-5,px+5,py+5),fill=color+(255,),outline=(255,255,255,255),width=2);d.text((px+6,py+6),str(i),fill=(255,255,255))
 bg=bg.convert("RGB");bg.thumbnail((700,1000))
 legend=Image.new("RGB",(1020,1000),(24,29,39));legend.paste(bg,(0,0));d=ImageDraw.Draw(legend)
 for j,(i,name,bone,pivot,z,policy,color,polys,own) in enumerate(specs):
  y=8+j*37;d.rectangle((710,y,726,y+16),fill=color);d.text((732,y),f"{i:02} {name}",fill="white")
  d.text((732,y+16),f"{int(own.sum()):,} source pixels",fill="#bac6d7")
 legend.save(out/"ownership_overlay.jpg",quality=92)
 cols=5;cw,ch=244,280;sheet=Image.new("RGB",(cols*cw,((len(layers)+cols-1)//cols)*ch),(28,32,41));d=ImageDraw.Draw(sheet)
 for j,layer in enumerate(layers):
  x=j%cols*cw;y=j//cols*ch
  tile=Image.open(out/layer["png"]).convert("RGBA");tile.thumbnail((cw-12,ch-38));sheet.paste(tile,(x+(cw-tile.width)//2,y+25+(ch-25-tile.height)//2),tile)
  d.text((x+4,y+3),layer["id"],fill="white")
 sheet.save(out/"layer_contact.jpg",quality=92)
 print(json.dumps({"layers":len(layers),"sourceSHA256":manifest["sourceSHA256"],**manifest["verification"],"residualPixels":int(residual.sum())},indent=2))

if __name__=="__main__":main()
