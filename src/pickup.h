#pragma once
// Seated book transition. Phase is reversible, independent of render rate.
// All geometry is in 1055x1491 source coordinates. The book folds about
// the spine while both wrists follow the outer edges of their covers.
struct Pickup {
 static constexpr int duration=1520;
 Q studyStart=0;
 int phase=0,dir=0,suit=0;Q stamp=0;
 U* canvas=nullptr;
 void clear(){release(canvas);canvas=nullptr;dir=0;stamp=0;phase=0;}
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
 void compose(const Frame& f,const U* idle,const U* read,const SnowPose& art){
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
  int chin[3]={33,41,25},shift[3]={-12,-9,-7};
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
  for(int j=0;j<f.h;j++){
   int y=(2*j+1)*1491*128/f.h;
   int v=y/256;
   U* row=canvas+j*f.w;
   // The bottom of the skirt is common to both poses.
   if(v>930){for(int i=0;i<f.w;i++)row[i]=mix(idle[j*f.w+i],read[j*f.w+i],open/4);continue;}
   int head=ease(518-v,141);
   int tilt=clampAngle(suit)*head/1024;
   for(int i=0;i<f.w;i++){
    int x=(2*i+1)*1055*128/f.w,u=x/256;
    U a=idle[j*f.w+i],b=read[j*f.w+i];
    if(head&&u>170&&u<844){
     int pin=small(ease(u-170,141),ease(844-u,161));
     int mx=(shift[suit]*head/4-(y-312*256)*tilt/1024)*pin/1024;
     int my=(chin[suit]*head/4+(x-480*256)*tilt/1024)*pin/1024;
     // Register the chin independently. In the reading illustration
     // the lower jaw moves less than the irises when she looks down.
     int jaw=ease(v-350,62)*small(ease(u-352,55),ease(595-u,55))/1024;
     my-=jaw*(suit==1?21:suit==2?14:19)/4;
     mx-=jaw*(suit==1?6:suit==2?1:7)/4;
     if(nod&&nod<1024&&change<1024)a=f.detail(idle,i*256-mx*nod/1024*f.w/1055,j*256-my*nod/1024*f.h/1491);
     if(nod<1024&&change)b=f.detail(read,i*256+mx*(1024-nod)/1024*f.w/1055,j*256+my*(1024-nod)/1024*f.h/1491);
    }
    int core=small(small(ease(u-92,60),ease(747-u,123)),small(ease(v-512,38),ease(911-v,70)));
    int blend=change;
    if(head&&u>355&&u<604&&v>241&&v<443){
     int face=small(small(ease(u-355,39),ease(604-u,41)),small(ease(v-241,31),ease(443-v,36)));
     blend+=(eyeChange-change)*face/1024;
    }
    U out=mix(a,b,blend/4);
    if(core&&t>118&&finish<1024){
     int inside=small(small(u-144,668-u),small(v-568-limit(254-u,0,60),890-v));
     int uncover=ease(t-118,100);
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
     int visible=small(mask,floor)*ease(t-326,112)/1024;
     // Reveal the board under the reaching hand first. A single
     // opacity ramp on the foreground sleeve avoids a translucent gap.
     int joining=ease(t-402,60);
     visible=visible*(1024-ease(u-right+43,46)*(1024-joining)/1024)/1024;
     if(visible){
      U book=f.detail(read,i*256+(sx-x)*f.w/1055,j*256+(sy-y)*f.h/1491);
      base=mix(base,book,visible*int(book>>24)/1020);
     }
     if(grip<1024){
      // The lap wrist is at (338,670). Lead with the elbow,
      // rotate the palm around its cuff and leave the far seam pinned.
      int wx=338+(palmX-338)*take/1024;
      int wy=670+(palmY-670)*take/1024-19*peak(t-134,328)/1024;
      int qx=x-wx*256,qy=y-wy*256;
      int follow=ease(685-u,685-wx-30);
      int turn=ease(wx+38-u,63);
      int rx=(qx*(cosine-1024)+qy*sine)/1024;
      int ry=(qy*(cosine-1024)-qx*sine)/1024;
      int ax=x-(wx-338)*follow/4+rx*turn/1024;
      int ay=y-(wy-670)*follow/4+ry*turn/1024;
      U sleeve=art.sample(1,ax-128,ay-128);
      int cuff=small(ease(u-wx-8,70),ease(t-365,92));
      base=overPM(mix(0,sleeve,uncover*(1024-big(grip,cuff))/4096),base);
     }
     out=mix(out,base,core*(1024-finish)/4096);
    }
    row[i]=out;
   }
  }
 }
 static int clampAngle(int look){return look==1?174:look==2?126:169;}
};
