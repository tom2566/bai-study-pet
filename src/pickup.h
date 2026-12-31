#pragma once
// Seated book transition. Phase is reversible, independent of render rate.
// All geometry is in 1055x1491 source coordinates. The book folds about
// the spine while both wrists follow the outer edges of their covers.
struct Pickup {
 static constexpr int duration=1520;
 Q studyStart=0;
 int phase=0,dir=0,suit=0;Q stamp=0;
 U* canvas=nullptr;
 // Registration is determined only by artwork, outfit and surface size.
 // Compress offsets into signed Q8 shorts; even the largest 46-source-pixel
 // correction fits. Allocate only while a book transition is in progress.
 struct MapPixel {short x,y;};
 struct Column {int x,u,core,face;};
 MapPixel* map=nullptr;
 Column* columns=nullptr;
 int mapW=0,mapH=0,mapSuit=-1;
 void freeMap(){
  release(map);release(columns);map=nullptr;columns=nullptr;
  mapW=mapH=0;mapSuit=-1;
 }
 void clear(){release(canvas);canvas=nullptr;freeMap();dir=0;stamp=0;phase=0;}
 void update(Q now,int previous,int target,int outfit,bool allowed,Q readingStart){
  int idle=resourceBase(outfit),read=idle+1;
  if(!allowed||(dir&&suit!=outfit)||(target!=idle&&target!=read)){clear();return;}
  if(dir){
   int dt=int(small<Q>(now-stamp,duration));
   phase=limit(phase+dt*dir,0,duration);stamp=now;
  }
  if(previous!=target){
   if(previous!=idle&&previous!=read){clear();return;}
   if(!dir){
    phase=previous==read?duration:0;
    studyStart=previous==read?readingStart:now;
   }
   dir=target==read?1:-1;suit=outfit;stamp=now;
  }
  if((dir>0&&phase==duration)||(dir<0&&!phase))clear();
 }
 // Upper edge of the loose pages and the two boards, traced by outfit.
 static int pages(int look,int x){
  static constexpr int edge[3][9]={
   {575,560,563,579,622,584,571,568,579},
   {625,600,606,625,662,621,599,601,623},
   {566,550,564,587,619,578,569,566,583}};
  int r=limit(x,0,2047),i=r/256;
  return edge[look][i]+(edge[look][i+1]-edge[look][i])*(r%256)/256;
 }
 // Correspondences measured on the unchanged idle/study drawings. Use
 // a small, conservative displacement field instead of rotating the
 // entire head as a rigid card. At the horn/tuft tips the actual motion
 // is much smaller than at the eyes. Each paired inverse map meets at
 // the same interpolated landmark before blending the source colours.
 struct Offset {int x,y;};
 static Offset lerp(Offset a,Offset b,int k){
  return {a.x+(b.x-a.x)*k/1024,a.y+(b.y-a.y)*k/1024};
 }
 // Columns are x=230,310,...,790; rows y=60,130,...,480.
 // Entries are source-pixel movement from idle to reading.
 static Offset headAt(int look,int u,int v){
  static constexpr Offset map[3][7][8]={
   {{{0,0},{-8,4},{-5,15},{3,4},{-10,-1},{0,4},{0,0},{0,0}},
    {{0,0},{-8,5},{-15,16},{-14,20},{-11,9},{-5,6},{0,5},{0,0}},
    {{0,0},{-11,15},{-10,28},{-15,30},{-11,26},{-4,11},{-5,13},{0,0}},
    {{0,0},{-8,16},{-12,28},{-17,31},{-18,29},{-8,16},{-9,13},{0,0}},
    {{0,0},{-2,9},{-11,15},{-14,29},{-17,24},{-6,8},{0,17},{-10,5}},
    {{-2,3},{0,1},{-10,18},{-9,13},{-12,9},{-5,8},{-3,9},{-10,0}},
    {{0,0},{0,0},{-6,6},{-4,5},{-6,3},{0,5},{4,5},{-5,2}}},
   {{{0,0},{-7,-4},{-12,11},{-7,1},{-11,-3},{0,3},{0,0},{0,0}},
    {{0,0},{-8,4},{-16,16},{-11,22},{-12,6},{-3,5},{0,2},{0,0}},
    {{0,0},{-8,7},{-8,28},{-16,25},{-6,28},{-4,1},{0,5},{0,0}},
    {{0,0},{-7,14},{-10,24},{-17,29},{-17,28},{-1,13},{1,8},{0,0}},
    {{0,0},{-6,9},{-14,20},{-13,28},{-12,30},{-4,14},{-1,8},{-5,-2}},
    {{-5,-4},{-5,-1},{-6,18},{-8,21},{-1,14},{-2,13},{-3,0},{-8,-6}},
    {{0,0},{-2,1},{-7,12},{-5,6},{-2,6},{4,0},{4,7},{-2,2}}},
   {{{0,0},{-4,3},{-9,14},{-6,4},{-12,-6},{0,2},{0,0},{0,0}},
    {{0,0},{-3,2},{-12,18},{-8,21},{-12,5},{0,2},{0,1},{0,0}},
    {{0,0},{-3,0},{-8,24},{-4,27},{2,17},{4,2},{2,2},{0,0}},
    {{0,0},{2,7},{-8,21},{-5,26},{-7,30},{1,2},{2,2},{0,0}},
    {{0,0},{6,1},{-3,11},{-6,19},{-9,18},{1,3},{5,6},{2,-3}},
    {{2,-2},{1,1},{1,-1},{0,5},{1,-1},{2,3},{3,0},{3,3}},
    {{0,0},{2,-5},{4,3},{0,1},{2,-1},{4,4},{3,2},{2,-3}}}};
  int x=limit(u-230,0,559),y=limit(v-60,0,419),i=x/80,j=y/70;
  int k=(x%80)*1024/80,l=(y%70)*1024/70;
  auto q8=[](Offset d){return Offset{d.x*256,d.y*256};};
  Offset a=lerp(q8(map[look][j][i]),q8(map[look][j][i+1]),k);
  Offset b=lerp(q8(map[look][j+1][i]),q8(map[look][j+1][i+1]),k);
  Offset d=lerp(a,b,l);
  int mask=small(small(ease(u-180,50),ease(850-u,60)),ease(535-v,55));
  return {d.x*mask/1024,d.y*mask/1024}; // Q8 source displacement
 }
 // Knee and ankle correspondence changes sign in the silver costume:
 // the knee shifts right, while the shoes settle left. Register both
 // instead of showing two translucent sets of legs/shoes.
 static Offset lowerAt(int look,int u,int v){
  static constexpr int rows[]={850,950,1050,1150,1250,1350,1450};
  static constexpr Offset motion[3][7]={
   {{29,12},{18,34},{11,8},{-2,1},{-9,-2},{-14,0},{-22,3}},
   {{21,26},{18,46},{8,18},{2,12},{0,6},{0,1},{1,0}},
   {{-2,2},{-2,2},{-1,-2},{0,0},{0,0},{1,0},{0,1}}};
  int j=limit((v-850)/100,0,5);
  int k=limit((v-rows[j])*1024/100,0,1024);
  Offset a=motion[look][j],b=motion[look][j+1];
  Offset d=lerp({a.x*256,a.y*256},{b.x*256,b.y*256},k);
  if(look==0){
   // Silver's rear heel additionally travels left as the calf
   // settles. Keep the outer heel and the forward boot independent.
   int heel=small(ease(v-1170,95),ease(1390-v,105));
   d.x-=15*256*heel/1024*ease(u-382,71)/1024;
   d.x-=7*256*heel/1024*ease(350-u,55)/1024;
  }
  // Above the ankles, include the knee/stocking edge; below, narrow
  // the field to the two adjacent boots. Keep skirt and tail largely
  // anchored to their own illustration rather than dragging them.
  int taper=ease(v-1020,150),l=90+130*taper/1024,r=670-100*taper/1024;
  int mask=small(small(ease(u-l,90),ease(r-u,72)),ease(v-800,100));
  return {d.x*mask/1024,d.y*mask/1024};
 }
 void registration(const Frame& f){
  if(mapW==f.w&&mapH==f.h&&mapSuit==suit)return;
  freeMap();mapW=f.w;mapH=f.h;mapSuit=suit;
  map=(MapPixel*)alloc(sizeof(MapPixel)*Q(f.w)*f.h);
  columns=(Column*)alloc(sizeof(Column)*Q(f.w));
  if(!map||!columns){release(map);release(columns);map=nullptr;columns=nullptr;return;}
  for(int i=0;i<f.w;i++){
   int x=(2*i+1)*1055*128/f.w,u=x/256;
   columns[i]={x,u,small(ease(u-92,60),ease(747-u,123)),
                    small(ease(u-355,39),ease(604-u,41))};
  }
  for(int j=0;j<f.h;j++){
   int v=((2*j+1)*1491*128/f.h)/256;
   MapPixel* row=map+j*f.w;
   for(int i=0;i<f.w;i++){
    const int u=columns[i].u;
    Offset d{};
    if(v<535&&u>180&&u<850)d=headAt(suit,u,v);
    else if(v>800&&u>90&&u<670)d=lowerAt(suit,u,v);
    row[i]={short(d.x),short(d.y)};
   }
  }
 }
 void compose(const Frame& f,const U* idle,const U* read,const SnowPose& art){
  registration(f);
  const int t=phase;
  int nod=ease(t-35,640),change=ease(t-322,117);
  int take=ease(t-115,361),grip=ease(t-458,48);
  int lift=ease(t-470,695),open=ease(t-528,705);
  int settle=peak(t-878,358);
  int finish=ease(t-1236,284);
  int span=664+360*open/1024;
  int tall=604+420*lift/1024;
  int mid=suit==1?321:337;
  int dx=-18*(1024-open)/1024;
  int dy=(suit==1?9:27)*(1024-lift)/1024-8*settle/1024;
  int lo=suit==1?143:163,hi=suit==1?536:suit==2?512:534;
  int pivot=suit==1?707:665;
  int left=mid+dx+(lo-mid)*span/1024,right=mid+dx+(hi-mid)*span/1024;
  // Translate both grips without scaling the fingers. Distribute the
  // shortening across the paper between them, pinning its centre fold.
  int lip=small(57,(right-left)/4);
  int oldLeft=lo+lip,oldRight=hi-lip;
  int hinge=mid+dx;
  int eyeChange=ease(t-354,52);
  int wristTurn=take*525/1024,cosine,sine;
  SnowPose::rotation(wristTurn,cosine,sine);
  int palmX=right+(suit==2?66:78),palmY=pivot+dy+(suit==1?15:17);
  const int uncover=ease(t-118,100),entry=ease(t-326,112),joining=ease(t-402,60);
  const int wx=338+(palmX-338)*take/1024;
  const int wy=670+(palmY-670)*take/1024-19*peak(t-134,328)/1024;
  const int cuffTime=ease(t-365,92);
  for(int j=0;j<f.h;j++){
   int y=(2*j+1)*1491*128/f.h;
   int v=y/256;
   U* row=canvas+j*f.w;
   // Feather the change from torso timing to the lower-body track;
   // a hard cut at source y=930 used to slice both knees horizontally.
   int lower=ease(v-815,165);
   bool head=v<535;
   int lowerMix=change+(open-change)*lower/1024;
   const int coreY=small(ease(v-512,38),ease(911-v,70));
   const int faceY=small(ease(v-241,31),ease(443-v,36));
   const MapPixel* mapped=map?map+j*f.w:nullptr;
   for(int i=0;i<f.w;i++){
    int x=columns?columns[i].x:(2*i+1)*1055*128/f.w,u=x/256;
    U a=idle[j*f.w+i],b=read[j*f.w+i];
    if(head&&u>180&&u<850&&nod&&nod<1024){
     Offset d=mapped?Offset{mapped[i].x,mapped[i].y}:headAt(suit,u,v);
     if(change<1024)
      a=f.detail(idle,i*256-d.x*nod/1024*f.w/1055,j*256-d.y*nod/1024*f.h/1491);
     if(change||eyeChange)
      b=f.detail(read,i*256+d.x*(1024-nod)/1024*f.w/1055,j*256+d.y*(1024-nod)/1024*f.h/1491);
    }else if(v>800&&lowerMix&&lowerMix<1024){
     Offset d=mapped?Offset{mapped[i].x,mapped[i].y}:lowerAt(suit,u,v);
     if(d.x||d.y){
      a=f.sample(idle,i*256-d.x*lowerMix/1024*f.w/1055,j*256-d.y*lowerMix/1024*f.h/1491);
      b=f.sample(read,i*256+d.x*(1024-lowerMix)/1024*f.w/1055,j*256+d.y*(1024-lowerMix)/1024*f.h/1491);
     }
    }
    int core=small(coreY,columns?columns[i].core:small(ease(u-92,60),ease(747-u,123)));
    int blend=lowerMix;
    if(head&&u>355&&u<604&&v>241&&v<443){
     int face=small(faceY,columns?columns[i].face:small(ease(u-355,39),ease(604-u,41)));
     blend+=(eyeChange-change)*face/1024;
    }
    U out=mix(a,b,blend/4);
    if(core&&t>118&&finish<1024){
     int inside=small(small(u-144,668-u),small(v-568-limit(254-u,0,60),890-v));
     U base=a;
     if(inside>0)base=mix(a,art.sample(0,x-128,y-128),small(256,inside*10)*uncover/1024);
     // Compress the book in perspective. Outside the covers each hand
     // retains its width and the sleeve motion falls off at the elbow.
     int sx;
     if(u<left+lip)sx=x+(lo-left)*256;
     else if(u<hinge)sx=mid*256+(x-hinge*256)*(mid-oldLeft)/(hinge-left-lip);
     else if(u<right-lip)sx=mid*256+(x-hinge*256)*(oldRight-mid)/(right-lip-hinge);
     else if(u<=right)sx=x+(hi-right)*256;
     else sx=x+(hi-right)*ease(712-u,712-right)/4;
     int edge=small(u-left,right-u);
     // Protect the straight top edge from the local wrist correction.
     int palm=ease(96-edge,56)*ease(v-dy-pivot+65,36)/1024;
     int py=pivot*256+(y-(pivot+dy)*256)*1024/tall;
     int sy=py+(y-dy*256-py)*palm/1024;
     int unfold=ease(u-right-38,122);
     sy+=(y-sy)*unfold/1024;
     int roof=pages(suit,(sx/256-lo)*2048/(hi-lo));
     int top=ease(sy/256-roof+10,12);
     int side=ease(edge+4,7);
     if(edge<5)side=big(side,small(ease(sy/256-(pivot-49),26),ease(pivot+112-sy/256,48))*ease(edge+27,13)/1024);
     int mask=small(top,side);
     if(u>right)mask=big(mask,small(ease(v-620,59),ease(878-v,70)));
     mask=small(mask,ease(u-left+46,32));
     int floor=ease(862-v,74);
     // The knees occlude the lower corners as the book rises.
     int knee=small(ease(u-175,71),ease(408-u,70));
     floor=small(floor,1024-knee*ease(v-(suit==1?743:720),33)/1024*(1024-open)/1024);
     // Both grips enter with the page edge. The old wrist masks the
     // near fingers until they coincide with the new grip.
     int visible=small(mask,floor)*entry/1024;
     // Reveal the board under the reaching hand first. A single
     // opacity ramp on the foreground sleeve avoids a translucent gap.
     visible=visible*(1024-ease(u-right+43,46)*(1024-joining)/1024)/1024;
     if(visible){
      U book=f.detail(read,i*256+(sx-x)*f.w/1055,j*256+(sy-y)*f.h/1491);
      base=mix(base,book,visible*int(book>>24)/1020);
     }
     if(grip<1024){
      // The lap wrist is at (338,670). Lead with the elbow,
      // rotate the palm around its cuff and leave the far seam pinned.
      int qx=x-wx*256,qy=y-wy*256;
      int follow=ease(685-u,685-wx-30);
      int turn=ease(wx+38-u,63);
      int rx=(qx*(cosine-1024)+qy*sine)/1024;
      int ry=(qy*(cosine-1024)-qx*sine)/1024;
      int ax=x-(wx-338)*follow/4+rx*turn/1024;
      int ay=y-(wy-670)*follow/4+ry*turn/1024;
      U sleeve=art.sample(1,ax-128,ay-128);
      int cuff=small(ease(u-wx-8,70),cuffTime);
      base=overPM(mix(0,sleeve,uncover*(1024-big(grip,cuff))/4096),base);
     }
     out=mix(out,base,core*(1024-finish)/4096);
    }
    row[i]=out;
   }
  }
 }
};
