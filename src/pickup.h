#pragma once
// Seated book transition. Phase is reversible, independent of render rate.
// All geometry is in 1055x1491 source coordinates. The book folds about
// the spine while both wrists follow the outer edges of their covers.
struct Pickup {
 static constexpr int duration=1520;
 int phase=0,dir=0,suit=0;Q stamp=0;
 U* canvas=nullptr;
 void clear(){release(canvas);canvas=nullptr;dir=0;stamp=0;phase=0;}
 void update(Q now,int previous,int target,int outfit,bool allowed){
  int idle=resourceBase(outfit),read=idle+1;
  if(!allowed||(dir&&suit!=outfit)||(target!=idle&&target!=read)){clear();return;}
  if(dir){
   int dt=int(small<Q>(now-stamp,duration));
   phase=limit(phase+dt*dir,0,duration);stamp=now;
  }
  if(previous!=target){
   if(previous!=idle&&previous!=read){clear();return;}
   if(!dir)phase=previous==read?duration:0;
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
  int nod=ease(t-35,640),change=ease(t-332,125);
  int take=ease(t-118,387),grip=ease(t-457,66);
  int lift=ease(t-468,698),open=ease(t-535,765);
  int settle=peak(t-990,460);
  int finish=ease(t-1180,340);
  int span=546+478*open/1024;
  int tall=443+581*lift/1024;
  int mid=suit==1?321:337;
  int dx=-32*(1024-open)/1024;
  int dy=(suit==1?22:43)*(1024-lift)/1024-13*settle/1024;
  int lo=suit==1?143:163,hi=suit==1?536:suit==2?512:534;
  int pivot=suit==1?707:665;
  int chin[3]={32,43,24},shift[3]={-10,-7,-5};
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
     if(nod<1024&&change<1024)a=f.sample(idle,(x-mx*nod/1024)*f.w/1055-128,(y-my*nod/1024)*f.h/1491-128);
     if(nod<1024&&change)b=f.sample(read,(x+mx*(1024-nod)/1024)*f.w/1055-128,(y+my*(1024-nod)/1024)*f.h/1491-128);
    }
    int core=small(small(ease(u-92,60),ease(747-u,123)),small(ease(v-512,38),ease(911-v,70)));
    U out=mix(a,b,change/4);
    if(core&&t>118&&finish<1024){
     int inside=small(small(u-144,668-u),small(v-568-limit(254-u,0,60),890-v));
     int uncover=ease(t-118,100);
     U base=a;
     if(inside>0)base=mix(a,art.sample(0,x-128,y-128),small(256,inside*10)*uncover/1024);
     // Compress the book in perspective. Outside the covers each hand
     // retains its width and the sleeve motion falls off at the elbow.
     int left=mid+dx+(lo-mid)*span/1024,right=mid+dx+(hi-mid)*span/1024;
     int sx=mid*256+(x-(mid+dx)*256)*1024/span;
     if(u<left)sx=x+(lo-left)*256;
     if(u>right)sx=x+(hi-right)*ease(700-u,700-right)/4;
     int edge=small(u-left,right-u);
     // Protect the straight top edge from the local wrist correction.
     int palm=limit(1024-edge*15,0,1024)*ease(v-dy-pivot+63,45)/1024;
     int py=pivot*256+(y-(pivot+dy)*256)*1024/tall;
     int sy=py+(y-dy*256-py)*palm/1024;
     int unfold=limit((u-right)*9,0,1024);
     sy+=(y-sy)*unfold/1024;
     int roof=pages(suit,(sx/256-lo)*2048/(hi-lo));
     int top=ease(sy/256-roof+10,12);
     int side=ease(edge+3,8);
     if(edge<5)side=big(side,small(ease(sy/256-(pivot-49),26),ease(pivot+112-sy/256,48))*ease(edge+21,16)/1024);
     int mask=small(top,side);
     if(u>right)mask=big(mask,small(ease(v-620,59),ease(878-v,70)));
     mask=small(mask,ease(u-left+46,32));
     int floor=ease(862-v,74);
     // The knees occlude the lower corners as the book rises.
     int knee=small(ease(u-159,71),ease(424-u,70));
     floor=small(floor,1024-knee*ease(v-707,34)/1024*(1024-open)/1024);
     // Both grips enter with the page edge. The old wrist masks the
     // near fingers until they coincide with the new grip.
     int visible=small(mask,floor)*ease(t-331,138)/1024;
     visible=visible*(1024-ease(u-mid-17,58)*(1024-grip)/1024)/1024;
     if(visible){
      U book=f.sample(read,sx*f.w/1055-128,sy*f.h/1491-128);
      base=mix(base,book,visible*int(book>>24)/1020);
     }
     if(grip<1024){
      int wrist=ease(605-u,202);
      int reach=take*wrist/1024;
      U sleeve=art.sample(1,x-128-reach*40,y-128+peak(t-125,368)*wrist/16384-reach*5);
      base=overPM(mix(0,sleeve,uncover*(1024-grip)/4096),base);
     }
     out=mix(out,base,core*(1024-finish)/4096);
    }
    row[i]=out;
   }
  }
 }
 static int clampAngle(int look){return look==1?174:look==2?126:169;}
};
