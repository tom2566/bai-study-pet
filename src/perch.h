#pragma once
// Desktop interaction geometry. No external window content, title, process
// identity or screenshots are inspected; the handle and rectangle are
// ephemeral. The original seated illustration's hip point rests on an edge.
struct Perch {
 H target{};
 int across{};                 // normalized Q16 position along target
 Pt from{};
 Q begin{};
 static Pt hip(const Frame& f){
  return {f.pad+f.w*455/1000,f.pad+f.h*714/1000};
 }
 static int absI(int x){return x<0?-x:x;}
 static bool position(Rect edge,Rect work,const Frame& f,int desiredX,Pt& out){
  int ww=edge.r-edge.l,wh=edge.b-edge.t;
  if(ww<120||wh<80||edge.t<work.t||edge.t>=work.b)return false;
  Pt anchor=hip(f);
  // Window must expose adequate usable space for the whole sprite.
  int y=edge.t-anchor.y;
  if(y<work.t||y+f.totalH()>work.b||work.r-work.l<f.pitch)return false;
  int margin=small(ww/4,big(14,f.w/9));
  int lo=big(edge.l+margin,work.l+anchor.x),hi=small(edge.r-margin,work.r-f.pitch+anchor.x);
  if(lo>hi)return false;
  int x=limit(desiredX,lo,hi)-anchor.x;
  out={x,y};return true;
 }
 bool attach(H hwnd,Rect edge,Rect work,const Frame& f,Pt chair,Q now,bool magnetic){
  if(!hwnd)return false;
  Pt a=hip(f);int dx=chair.x+a.x,dy=chair.y+a.y;
  if(magnetic&&(absI(dy-edge.t)>big(14,f.h/14)||dx<edge.l-8||dx>edge.r+8))return false;
  Pt p{};if(!position(edge,work,f,dx,p))return false;
  target=hwnd;across=limit(int(L(p.x+a.x-edge.l)*65536/(edge.r-edge.l)),0,65536);
  from=chair;begin=now;return true;
 }
 bool follow(Rect edge,Rect work,const Frame& f,Q now,Pt& out)const{
  if(!target)return false;
  Pt at{};
  int desired=edge.l+int(L(edge.r-edge.l)*across/65536);
  if(!position(edge,work,f,desired,at))return false;
  int t=begin&&now>=begin?int(small<Q>(now-begin,300)):300;
  int u=ease(t,300);
  out={from.x+(at.x-from.x)*u/1024,from.y+(at.y-from.y)*u/1024};
  // The glide itself must not exceed the current monitor work bounds.
  out.x=clampAxis(out.x,work.l,work.r,f.pitch);
  out.y=clampAxis(out.y,work.t,work.b,f.totalH());return true;
 }
 void clear(){*this={};}
};

// One round trip from a *real attached window*. All targets are ephemeral;
// only geometry is retained. A bad target does not jerk a flying pet back.
struct PerchFlight {
 H target{};
 Pt planned{};
 Q checked{};
 bool active{},released{};
 void begin(H hwnd,Pt chair){*this={};target=hwnd;planned=chair;active=hwnd!=nullptr;}
 void clear(){*this={};}
};
