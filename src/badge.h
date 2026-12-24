#pragma once
constexpr S CLASS_BADGE=L"Bai.Clock.2";
int badgeSecond=-1;
void badge(bool reposition){
 if(!badgeWindow)return;
 if(hidden||dir.route.active||reelStart||!focus.phase||!book.badge||dragging||passThrough){
  if(IsWindowVisible(badgeWindow))ShowWindow(badgeWindow,0);
  badgeSecond=-1;return;
 }
 int second=int((focus.remain(now)+999)/1000);
 if(reposition||!IsWindowVisible(badgeWindow)){
  Rect bounds=work();
  int w=scaled(156),h=scaled(49);
  int x=displayAt.x+frame.pitch-w+scaled(4),y=displayAt.y+frame.totalH()-h-frame.pad;
  if(frame.w<scaled(285)){
   x=displayAt.x+frame.pitch-frame.pad;
   if(x+w>bounds.r)x=displayAt.x-w+frame.pad;
   if(x<bounds.l)x=displayAt.x+frame.pitch-w;
  }
  if(stage==Daybed||stage==WindowSeat){
   y=displayAt.y-h;
   if(y<bounds.t)y=displayAt.y+frame.totalH();
  }
  x=limit(x,bounds.l,big(bounds.l,bounds.r-w));
  y=limit(y,bounds.t,big(bounds.t,bounds.b-h));
  SetWindowPos(badgeWindow,cfg.top?TOP:NOTOP,x,y,w,h,0x10);
  H shape=CreateRoundRectRgn(0,0,w+1,h+1,scaled(32),scaled(32));
  if(shape&&!SetWindowRgn(badgeWindow,shape,0))DeleteObject(shape);
  ShowWindow(badgeWindow,4);
 }
 if(reposition||badgeSecond!=second){InvalidateRect(badgeWindow,nullptr,0);badgeSecond=second;}
}
L BadgeProc(H h,U msg,Q wp,L lp){
 switch(msg){
 case 0x21:return 3;
 case 0x201:if(focus.phase)act(START);return 0;
 case 0x205:room(1);return 0;
 case 0x14:return 1;
 case 15:{
  Paint ps{};H dc=BeginPaint(h,&ps);Rect r;GetClientRect(h,&r);
  U accent=focus.paused?RGBX(255,219,149):focus.phase==2?RGBX(144,234,217):RGBX(210,188,255);
  fill(dc,r,RGBX(42,37,69));
  W t[24];formatClock(t);
  label(dc,10,5,40,29,focus.paused?L"暂停":focus.phase==1?L"专注":L"休息",baseFont,accent,0x825);
  label(dc,47,3,73,32,t,badgeFont,white,0x825);
  if(focus.paused)label(dc,119,4,30,30,L"▶",baseFont,accent,0x825);
  else{fill(dc,box(129,14,3,11),accent);fill(dc,box(135,14,3,11),accent);}
  int used=focus.span?int(128*(focus.span-small(focus.span,focus.remain(now)))/focus.span):0;
  pill(dc,box(14,36,128,4),RGBX(89,80,124),RGBX(89,80,124),scaled(2));
  pill(dc,box(14,36,big(4,used),4),accent,accent,scaled(2));
  EndPaint(h,&ps);return 0;}
 }
 return DefWindowProcW(h,msg,wp,lp);
}
void passthrough(bool enabled){
 passThrough=enabled;
 L ex=GetWindowLongPtrW(pet,-20);
 SetWindowLongPtrW(pet,-20,enabled?(ex|32):(ex&~32LL));
 SetWindowPos(pet,nullptr,0,0,0,0,0x37);
 if(enabled){ShowWindow(tip,0);bubbleUntil=0;fx.reset();}
 badge(true);tray(1);
}
