#pragma once
constexpr int PW=536,PH=552;
enum {
 NAV=100,HOME=100,TIMEPAGE,CHAT,PREFS,MODEL,JOURNAL,SCENES,STARMAP,CLOSET,MEMORIES,
 SILVER=110,KNIT,WATER,NAP,DRINK,BOOK,START,STOP,SMALLER,LARGER,RESET_POS,SHOW,EXITAPP,
 TOPMOST,ECO,QUIET,AUTOSTART,
 SAVE_TIME=140,SEND,CLEAR,SAVE_MODEL,FORGET,
 FOCUS_EDIT=150,REST_EDIT,WATER_EDIT,STAND_EDIT,BED_EDIT,WATER_CHECK,STAND_CHECK,BED_CHECK,
 LOG_EDIT,INPUT_EDIT,ONLINE_CHECK,URL_EDIT,MODEL_EDIT,KEY_EDIT,
 TEMP_HAPPY=180,TEMP_ANGRY,TEMP_IDLE,
 NIGHT=190,AUTO_LOOK,FOLLOW,EASY_CLOCK,THROUGH,GOAL_EDIT,GOAL_SAVE,
 QUICK_GO,QUICK_PROGRESS,QUICK_COMMAND,QUICK_DRINK,QUICK_SWITCH,
 VIEW_AUTO=210,VIEW_BODY,VIEW_PEEK,FLY,LOUNGE,SLUMBER,ROAM,REDUCE,PLAY_REEL,HOME_GESTURES,HELLO_WAVE,
 SLOT_A=230,SLOT_B,SLOT_C,PIN_TITLE,PIN_MIN,PIN_SAVE,PIN_CLEAR,PIN_START,
 LOOK_A=238,LOOK_B,LOOK_C,TRY_IDLE,TRY_READ,TRY_CUP,TRY_PEEK,WEAR,
 NOTE_A,NOTE_B,NOTE_C,NOTE_EDIT,NOTE_SAVE,NOTE_DONE,NOTE_AGAIN,NOTE_ERASE,NOTE_SHOW,
 PERCH_WINDOW=260, AUTHORED_REACH=261, AUTHORED_FLIGHT=262,
 ATELIER_MODE=263, ATELIER_PAUSE=264, ATELIER_REVERSE=265, ATELIER_REPLAY=266, ATELIER_RETURN=267, MOONLIGHT=268, STARGIFT=269, STARGIFT_DEFAULT=270
};
struct Widget{H hwnd;int page,id;};
Widget widgets[100];int nWidgets;
W chatlog[29500],hint[96];Q hintUntil;
bool startupEnabled;
H previewBmp;U* previewPixels;int previewSuit=-1;
S navTitles[]={L"陪伴",L"专注",L"聊天",L"设置",L"模型",L"手帐",L"动作",L"星笺",L"衣橱",L"回忆"};
Rect box(int x,int y,int w,int h){return {scaled(x),scaled(y),scaled(x+w),scaled(y+h)};}
void label(H dc,int x,int y,int w,int h,S text,H f=nullptr,U color=ink,U mode=0x824){
 textIn(dc,box(x,y,w,h),text,f?f:baseFont,color,mode);
}
H item(int id){return GetDlgItem(panel,id);}
void writeField(int id,S value){SetWindowTextW(item(id),value);}
void writeInt(int id,int value){W t[20]{};num(t,value);writeField(id,t);}
template<int N> void readField(int id,W(&text)[N]){
 GetWindowTextW(item(id),text,N);trim(text);
}
int readInt(int id){W t[16];readField(id,t);return number(t);}
void check(int id,bool enabled){SendMessageW(item(id),0xf1,enabled?1:0,0);}
bool checked(int id){return SendMessageW(item(id),0xf0,0,0)!=0;}
void control(int page,int id,int x,int y,int w,int h,S title,int type=0,int length=0){
 U style=0x40010000; // child, tab stop
 if(type==0)style|=11;
 if(type==1)style|=3;
 if(type==2)style|=128;
 if(type==3)style|=128|0x2000;
 if(type==4)style|=128|32;
 if(type==5)style=0x40000000|0x00200000|4|64|0x800;
 H hctl=CreateWindowExW(0,type<2?L"BUTTON":L"EDIT",title,style,
  scaled(x),scaled(y),scaled(w),scaled(h),panel,(H)(Q)id,instance,nullptr);
 SendMessageW(hctl,0x30,(Q)((id>=NAV&&id<=MEMORIES)?boldFont:baseFont),0);
 if(type>=2){
  if(length)SendMessageW(hctl,0xc5,length,0);
  int margin=scaled(7);SendMessageW(hctl,0xd3,3,margin|(margin<<16));
 }
 widgets[nWidgets++]={hctl,page,id};
}
void makeWidgets(){
 for(int i=0;i<3;i++)control(7,SLOT_A+i,42+153*i,319,145,35,L"");
 control(7,PIN_TITLE,48,395,306,25,L"",2,32);
 control(7,PIN_MIN,382,395,102,25,L"",3,3);
 control(7,PIN_SAVE,42,445,116,38,L"保存");
 control(7,PIN_CLEAR,168,445,105,38,L"删除");
 control(7,PIN_START,283,445,208,38,L"开始这轮专注");
 for(int i=0;i<10;++i)control(-1,NAV+i,19+50*i,72,48,36,navTitles[i]);
 for(int i=0;i<3;i++){
  control(8,LOOK_A+i,35+158*i,174,150,244,lookName(i));
  control(9,NOTE_A+i,40+154*i,299,146,36,L"");
 }
 S actions[]={L"坐姿",L"阅读",L"咖啡",L"近景"};
 for(int i=0;i<4;i++)control(8,TRY_IDLE+i,37+78*i,443,71,36,actions[i]);
 control(8,WEAR,361,441,138,40,L"穿上这套");
 control(9,NOTE_EDIT,45,352,343,25,L"",2,48);
 control(9,NOTE_SHOW,406,346,89,37,L"看答案");
 control(9,NOTE_SAVE,40,430,111,44,L"记住");
 control(9,NOTE_DONE,160,430,127,44,L"我记得");
 control(9,NOTE_AGAIN,296,430,98,44,L"再练");
 control(9,NOTE_ERASE,403,430,91,44,L"忘记");
 control(0,SILVER,246,255,78,34,L"月白机能");
 control(0,KNIT,328,255,78,34,L"霜雪居家");
 control(0,NIGHT,410,255,78,34,L"星轨夜航");
 control(0,AUTO_LOOK,246,294,245,27,L"按早晚自动换装",1);
 control(0,HOME_GESTURES,48,443,164,34,L"动作与近景  ›");
 control(0,BOOK,246,357,115,36,L"陪我看书");
 control(0,DRINK,369,357,115,36,L"喝咖啡");
 control(0,NAP,246,402,115,36,L"睡一会儿");
 control(0,WATER,369,402,115,36,L"记一杯水");
 control(1,START,317,145,99,38,L"开始专注");
 control(1,STOP,424,145,65,38,L"结束");
 control(1,FOCUS_EDIT,124,229,65,25,L"",3,3);
 control(1,REST_EDIT,346,229,65,25,L"",3,2);
 control(1,WATER_CHECK,45,311,160,31,L"喝水提醒",1);
 control(1,WATER_EDIT,296,316,77,25,L"",3,3);
 control(1,STAND_CHECK,45,351,160,31,L"久坐提醒",1);
 control(1,STAND_EDIT,296,356,77,25,L"",3,3);
 control(1,BED_CHECK,45,391,160,31,L"睡觉提醒",1);
 control(1,BED_EDIT,296,396,77,25,L"",2,5);
 control(1,SAVE_TIME,338,448,149,38,L"保存时间设置");
 control(2,CLEAR,407,135,80,30,L"清空");
 control(2,LOG_EDIT,42,185,451,185,L"",5,30000);
 control(2,QUICK_GO,36,394,109,32,L"开始专注");
 control(2,QUICK_PROGRESS,151,394,108,32,L"今日进度");
 control(2,QUICK_DRINK,265,394,108,32,L"记一杯水");
 control(2,QUICK_COMMAND,379,394,111,32,L"更多指令");
 control(2,INPUT_EDIT,42,461,347,25,L"",2,700);
 control(2,SEND,403,452,88,39,L"发送");
 control(3,SMALLER,292,146,56,36,L"－");
 control(3,LARGER,430,146,56,36,L"＋");
 control(3,TOPMOST,45,210,205,33,L"桌宠始终置顶",1);
 control(3,FOLLOW,272,210,210,33,L"目光跟随和眨眼彩蛋",1);
 control(3,EASY_CLOCK,45,260,205,33,L"悬浮倒计时",1);
 control(3,THROUGH,272,260,210,33,L"鼠标穿透，托盘恢复",1);
 control(3,ECO,45,310,205,32,L"省电模式",1);
 control(3,QUIET,272,310,210,32,L"安静陪伴，保留提醒",1);
 control(3,AUTOSTART,45,363,441,32,L"登录 Windows 后自动启动",1);
 control(3,RESET_POS,45,449,152,37,L"恢复大小和位置");
 control(3,SHOW,210,449,128,37,L"隐藏桌宠");
 control(3,EXITAPP,351,449,135,37,L"退出程序");
 control(4,ONLINE_CHECK,44,134,425,32,L"启用在线对话　·　Chat Completions 兼容接口",1);
 control(4,URL_EDIT,47,203,439,26,L"",2,511);
 control(4,MODEL_EDIT,47,270,439,26,L"",2,127);
 control(4,KEY_EDIT,47,337,439,26,L"",4,512);
 control(4,FORGET,44,451,132,37,L"清除密钥");
 control(4,SAVE_MODEL,340,451,148,37,L"保存模型设置");
 control(5,GOAL_EDIT,143,451,75,27,L"",3,4);
 control(5,GOAL_SAVE,331,444,150,38,L"保存每日目标");
 for(int i=0;i<3;i++){
  control(6,VIEW_AUTO+i,40+154*i,170,146,34,i==0?L"随大小切换":i==1?L"经典坐姿":L"探头近景");
  control(6,FLY+i,40+154*i,337,146,34,i==0?L"飞一圈":i==1?L"趴着读星图":L"抱星入眠");
 }
 control(6,ROAM,42,389,235,30,L"闲暇时偶尔飞一圈",1);
 control(6,REDUCE,289,389,190,30,L"减少动态",1);
 control(6,HELLO_WAVE,40,443,220,37,L"挥手问候");
 control(6,PLAY_REEL,274,443,220,37,L"演示全部动作");
}
void editSlot(int i){
 chosen=limit(i,0,2);eraseUntil=0;
 auto& entry=pins.slots[chosen];
 writeField(PIN_TITLE,entry.title);writeInt(PIN_MIN,entry.minutes?entry.minutes:cfg.focus);
 for(int k=0;k<3;++k){
  W name[22]{};num(name,k+1);add(name,L"   ");
  W shortName[7]{};copyto(shortName,pins.slots[k].title,7);
  add(name,*shortName?shortName:L"空白");if(len(pins.slots[k].title)>6)add(name,L"…");
  writeField(SLOT_A+k,name);InvalidateRect(item(SLOT_A+k),nullptr,0);
 }
}
void populateTime(){
 writeInt(FOCUS_EDIT,cfg.focus);writeInt(REST_EDIT,cfg.rest);writeInt(WATER_EDIT,cfg.water);writeInt(STAND_EDIT,cfg.stand);
 W t[10]{};num(t,cfg.bedtime/60,2);add(t,L":");num(t,cfg.bedtime%60,2);writeField(BED_EDIT,t);
 check(WATER_CHECK,cfg.drinkOn);check(STAND_CHECK,cfg.standOn);check(BED_CHECK,cfg.bedOn);
}
void populateModel(){
 check(ONLINE_CHECK,cfg.online);writeField(URL_EDIT,cfg.url);writeField(MODEL_EDIT,cfg.model);writeField(KEY_EDIT,L"");
}
void logToEdit(){
 writeField(LOG_EDIT,chatlog);SendMessageW(item(LOG_EDIT),0xb1,len(chatlog),len(chatlog));SendMessageW(item(LOG_EDIT),0xb7,0,0);
}
void appendChat(S role,S s){
 if(len(chatlog)+len(s)+32>=count(chatlog)){
  W* keep=chatlog+9000;while(*keep&&*keep!='\n')keep++;
  if(*keep)keep++;
  copyto(chatlog,keep,count(chatlog));
 }
 add(chatlog,role);add(chatlog,L"  ·  ");num(chatlog,wall.hour,2);add(chatlog,L":");num(chatlog,wall.minute,2);add(chatlog,L"\r\n");
 for(int i=0,n=len(chatlog);s[i]&&n<count(chatlog)-6;++i){
  if(s[i]==10&&(!i||s[i-1]!=13))chatlog[n++]=13;
  chatlog[n++]=s[i];chatlog[n]=0;
 }
 add(chatlog,L"\r\n\r\n");logToEdit();
}
void updatePanel(){if(panel&&IsWindowVisible(panel))InvalidateRect(panel,nullptr,0);}
void syncPanel(){
 if(!panel)return;
 if(activePage==8)for(int i=LOOK_A;i<=LOOK_C;++i)InvalidateRect(item(i),nullptr,0);
 check(ROAM,dir.pref.roam);check(REDUCE,dir.pref.reduce);
 writeField(PLAY_REEL,reelStart?L"停止演示":L"演示全部动作");
 writeField(FLY,dir.route.active?L"回到原位":L"飞一圈");
 EnableWindow(item(ROAM),!dir.pref.reduce);
 for(int id=VIEW_AUTO;id<=VIEW_PEEK;id++)InvalidateRect(item(id),nullptr,0);
 check(AUTO_LOOK,book.automatic);check(FOLLOW,book.follow);check(THROUGH,passThrough);check(EASY_CLOCK,book.badge);
 writeField(QUICK_GO,!focus.phase?L"开始专注":focus.paused?L"继续计时":L"暂停计时");
 check(TOPMOST,cfg.top);check(ECO,cfg.eco);check(QUIET,cfg.quiet);check(AUTOSTART,startupEnabled);
 writeField(NAP,asleep?L"叫醒小白":L"睡一会儿");
 writeField(START,!focus.phase?L"开始专注":focus.paused?L"继续":L"暂停");
 writeField(SHOW,hidden?L"显示桌宠":L"隐藏桌宠");
 writeField(SEND,busy?L"回复中":L"发送");
 EnableWindow(item(SEND),!busy);EnableWindow(item(CLEAR),!busy);
 EnableWindow(item(FORGET),!busy);EnableWindow(item(SAVE_MODEL),!busy);
 EnableWindow(item(STOP),!!focus.phase);
 for(int i=0;i<nWidgets;++i)if(widgets[i].id==SILVER||widgets[i].id==KNIT||widgets[i].id==NIGHT)InvalidateRect(widgets[i].hwnd,nullptr,0);
 updatePanel();
}
void note(S s){
 set(hint,s);hintUntil=GetTickCount64()+5500;updatePanel();
}
struct Thumbnail {
 H bitmap;U* pixels;
 void clear(){if(bitmap)GdipDisposeImage(bitmap);release(pixels);bitmap=nullptr;pixels=nullptr;}
 void show(H dc,int id,int x,int y,int w,int h){
  if(!bitmap){
   clear();pixels=raster(id,w*2,h*2);
   if(pixels)GdipCreateBitmapFromScan0(w*2,h*2,w*8,0xe200b,(B*)pixels,&bitmap);
  }
  H g=nullptr;
  if(bitmap&&!GdipCreateFromHDC(dc,&g)){
   GdipSetInterpolationMode(g,7);
   GdipDrawImageRectI(g,bitmap,scaled(x),scaled(y),scaled(w),scaled(h));
   GdipDeleteGraphics(g);
  }
 }
} examples[3];
void clearGallery();
void releasePreview(){
 clearGallery();
 for(auto& p:examples)p.clear();
 if(previewBmp)GdipDisposeImage(previewBmp);
 previewBmp=nullptr;release(previewPixels);previewPixels=nullptr;previewSuit=-1;
}
void portrait(H dc){
 if(previewSuit!=cfg.outfit){
  releasePreview();previewPixels=raster(resourceBase(cfg.outfit),424,600);
  if(previewPixels&&!GdipCreateBitmapFromScan0(424,600,424*4,0xe200b,(B*)previewPixels,&previewBmp))previewSuit=cfg.outfit;
 }
 H g=nullptr;
 if(previewBmp&&!GdipCreateFromHDC(dc,&g)){
  GdipSetInterpolationMode(g,7);
  GdipDrawImageRectI(g,previewBmp,scaled(37),scaled(155),scaled(186),scaled(263));GdipDeleteGraphics(g);
 }
}
#include "gallery.h"
void button(const DrawItem& d){
 int id=d.id;bool nav=id>=NAV&&id<=MEMORIES;
 if(id>=LOOK_A&&id<=LOOK_C){lookButton(d,id-LOOK_A);return;}
 bool on=id==TRY_IDLE+poseTab||id==WEAR||id==NOTE_A+leaf||id==NOTE_SAVE||id==PIN_START||id==SLOT_A+chosen||(id==VIEW_AUTO+dir.pref.view)||id==PLAY_REEL||id==HOME_GESTURES||(nav&&id-NAV==activePage)||(id==SILVER&&!cfg.outfit)||(id==KNIT&&cfg.outfit==Homewear)||(id==NIGHT&&cfg.outfit==Star)||id==GOAL_SAVE||
  id==SEND||id==SAVE_MODEL||id==SAVE_TIME||id==START;
 bool disabled=(d.state&4)!=0,down=(d.state&1)!=0;
 U background=down?RGBX(207,193,239):disabled?mist:on?plum:nav?mist:lilac;
 U textColor=disabled?RGBX(173,168,186):down?ink:on?white:id==EXITAPP?RGBX(148,68,94):nav?muted:plum;
 fill(d.dc,d.rect,nav?mist:white);pill(d.dc,d.rect,background,background,scaled(11));
 W title[48];GetWindowTextW(d.win,title,count(title));
 textIn(d.dc,d.rect,title,nav||on?boldFont:baseFont,textColor,0x825);
 if((d.state&16)&&!(d.state&0x200)){
  Rect r=d.rect;r.l+=4;r.t+=4;r.r-=4;r.b-=4;DrawFocusRect(d.dc,&r);
 }
}
void panelContent(H dc){
 fill(dc,box(0,0,PW,PH),mist);
 U skyTop=RGBX(43,39,78),skyLight=RGBX(212,206,247);
 fill(dc,box(0,0,PW,66),skyTop);
 for(int k=0;k<22;k++){
  int x=235+k*89%289,y=4+k*k*13%57;
  if(x>=359&&x<512&&y>=12&&y<=55)continue;
  if(k%4==0){fill(dc,box(x-3,y,7,1),skyLight);fill(dc,box(x,y-3,1,7),skyLight);}
  else fill(dc,box(x,y,2,2),RGBX(135,129,177));
 }
 roomPortrait.show(dc,120,13,2,64,64);
 label(dc,85,7,180,31,L"小白的房间",titleFont,white);
 W sub[88]=L"BAI     /     4.0   PREVIEW   14";
 if(*book.nickname){set(sub,book.nickname);add(sub,L"，欢迎回来");}
 label(dc,86,37,239,20,sub,baseFont,skyLight,0x8824);
 pill(dc,box(365,17,145,33),RGBX(69,63,109),RGBX(99,92,142),scaled(16));
 label(dc,365,18,145,33,busy?L"正在回复…":cfg.online?L"在线模型已启用":L"离线陪伴",boldFont,white,0x825);
 pill(dc,box(18,121,500,390),white,edge,scaled(17));
 W t[128]{};S footer=L"";
 if(activePage==0){
  pill(dc,box(31,138,199,295),RGBX(51,46,81),RGBX(61,53,93),scaled(14));portrait(dc);
  label(dc,35,135,190,23,lookName(cfg.outfit),baseFont,RGBX(232,220,255),0x825);
  set(t,L"Lv. ");num(t,level(cfg.xp)+1);add(t,L"   ");add(t,bond(cfg.xp));
  label(dc,246,144,246,32,t,titleFont);
  set(t,L"好感度  ");num(t,cfg.xp);
  if(level(cfg.xp)<4){add(t,L"  /  ");num(t,nextLevel(cfg.xp));}else add(t,L"  ·  满级");
  label(dc,246,182,247,23,t,baseFont,muted);
  pill(dc,box(246,213,238,7),lilac,lilac,scaled(3));
  pill(dc,box(246,213,big(6,238*small(cfg.xp,180)/nextLevel(cfg.xp)),7),plum,plum,scaled(3));
  label(dc,246,226,103,26,L"快捷换装",boldFont);
  label(dc,349,226,139,26,temper.status(now),baseFont,plum,0x826);
  label(dc,246,322,235,30,L"一起做点什么",boldFont);
  set(t,L"今天  ·  专注 ");num(t,cfg.doneToday);add(t,L" 轮     喝水 ");num(t,cfg.waterToday);add(t,L" 杯");
  label(dc,246,451,256,27,t,baseFont,muted);
  set(t,L"相伴 ");num(t,cfg.visits);add(t,L" 天    /    累计完成 ");num(t,cfg.total);add(t,L" 轮专注    /    完成一轮好感 +8");
  footer=t;
 }else if(activePage==1){
  W clock[24];formatClock(clock);
  label(dc,43,133,150,49,clock,timerFont,plum);
  label(dc,196,140,110,38,focus.paused?L"已暂停":focus.phase==1?L"正在专注":focus.phase==2?L"休息中":L"准备开始",boldFont);
  if(focus.phase&&book.task[0]){set(t,L"本轮  ·  ");add(t,book.task);}
  else set(t,L"倒计时左键暂停或继续，右键回到此页。");
  label(dc,44,183,450,25,t,baseFont,muted,0x8824);
  label(dc,45,224,79,32,L"专注时长");
  label(dc,200,224,53,32,L"分钟",baseFont,muted);label(dc,266,224,79,32,L"休息时长");label(dc,422,224,65,32,L"分钟",baseFont,muted);
  pill(dc,box(119,223,75,35),mist,edge,scaled(8));pill(dc,box(341,223,75,35),mist,edge,scaled(8));
  fill(dc,box(44,272,444,1),edge);
  label(dc,44,278,390,26,L"日常提醒",boldFont);
  for(int i=0;i<3;i++){pill(dc,box(291,310+40*i,87,35),mist,edge,scaled(8));
   label(dc,232,310+40*i,56,34,i==2?L"每天":L"每隔",baseFont,muted);
   label(dc,391,310+40*i,98,34,i==2?L"时 : 分":L"分钟",baseFont,muted);}
  label(dc,44,450,274,30,L"离开电脑 3 分钟后重新计算久坐。",baseFont,muted);
  footer=L"修改专注时长将在下一轮生效。提醒按电脑的本地时间触发。";
 }else if(activePage==2){
  label(dc,43,133,344,34,cfg.online?L"与小白对话  ·  在线":L"与小白对话  ·  本地预设",boldFont);
  pill(dc,box(35,175,466,205),mist,edge,scaled(11));
  pill(dc,box(35,451,361,40),mist,edge,scaled(11));
  footer=cfg.online?L"发送时附带最近 3 轮在线对话。按 Enter 发送，退出后清空。":L"例  /  专注 25 分钟 大学物理。按 Enter 发送，快捷指令在本机执行。";
 }else if(activePage==3){
  label(dc,44,145,210,35,L"桌宠大小",boldFont);
  num(t,cfg.height);add(t,L" px");label(dc,348,145,82,36,t,boldFont,plum,0x825);
  fill(dc,box(44,197,442,1),edge);fill(dc,box(44,421,442,1),edge);
  footer=L"鼠标穿透仅本次有效。左键点托盘图标或再次启动即可恢复。";
 }else if(activePage==4){
  label(dc,44,170,445,25,L"服务地址    HTTPS 或本机 HTTP",boldFont,muted);
  label(dc,44,237,445,25,L"模型名称    按服务商提供的名称填写",boldFont,muted);
  label(dc,44,304,445,25,cfg.keySize?L"API Key    已保存，留空沿用同一地址的密钥":L"API Key    本机免密服务可留空",boldFont,muted);
  for(int i=0;i<3;i++)pill(dc,box(41,197+67*i,452,36),mist,edge,scaled(8));
  label(dc,45,376,444,62,L"只向所填地址发送聊天内容和角色设定。密钥由 Windows 当前用户加密保存。服务商可能按使用量计费。",baseFont,muted,0x810);
  footer=L"支持 /v1 或完整的 /chat/completions 地址。保存后去聊天页发送。";
 }else if(activePage==5){
  Entry rows[7];int total=week(book,today(),rows),minutes=rows[6].minutes;
  int tallest=1;for(auto& d:rows)tallest=big(tallest,d.minutes);
  label(dc,43,134,150,30,L"今日专注",boldFont);
  num(t,minutes);add(t,L" / ");num(t,book.goal);add(t,L" 分钟");
  label(dc,190,133,299,33,t,titleFont,plum,0x826);
  pill(dc,box(44,178,444,10),lilac,lilac,scaled(5));
  if(minutes)pill(dc,box(44,178,limit(minutes*444/book.goal,6,444),10),plum,plum,scaled(5));
  set(t,L"近七天  ·  ");num(t,total);add(t,L" 分钟");label(dc,44,205,258,28,t,boldFont);
  label(dc,287,205,201,28,minutes>=book.goal?L"今天的目标完成啦":L"按完成日记录",baseFont,minutes>=book.goal?mint:muted,0x826);
  for(int i=0;i<7;i++){
   int x=46+i*63,bar=limit(104*rows[i].minutes/tallest,4,104);
   U color=rows[i].minutes?(i==6?plum:RGBX(171,149,217)):edge;
   pill(dc,box(x+12,377-bar,33,bar),color,color,scaled(6));
   *t=0;num(t,rows[i].minutes);label(dc,x,350-bar,57,23,t,baseFont,rows[i].minutes?ink:muted,0x825);
   *t=0;if(i==6)set(t,L"今天");else{num(t,rows[i].date/100%100);add(t,L"/");num(t,rows[i].date%100);}
   label(dc,x,382,57,25,t,i==6?boldFont:baseFont,i==6?plum:muted,0x825);
  }
  fill(dc,box(44,421,444,1),edge);
  label(dc,44,446,96,32,L"每日目标",boldFont);
  pill(dc,box(136,444,88,38),mist,edge,scaled(8));label(dc,236,446,72,32,L"分钟",baseFont,muted);
  footer=L"只记已完成的专注分钟。升级前的轮数保留，旧记录不折算时间。";
 }else if(activePage==6){
  label(dc,40,130,454,34,L"日常姿势",boldFont);
  label(dc,168,130,322,34,L"自动时缩到 260 px 就会探头",baseFont,muted,0x826);
  for(int i=0;i<3;i++)pill(dc,box(40+154*i,222,146,106),RGBX(54,48,83),RGBX(59,54,90),scaled(13));
  examples[0].show(dc,130,65,227,96,96);
  examples[1].show(dc,125,199,241,136,68);
  examples[2].show(dc,124,353,241,136,68);
  fill(dc,box(40,432,454,1),edge);
  label(dc,43,483,450,28,reelStart?L"演示时点一下小白就能结束。":dir.pref.reduce||cfg.quiet||cfg.eco?L"完整互动请关闭省电、安静和减少动态。":stage==WindowSeat?L"待机时按住额头，等她闭眼再松开。":
        focus.phase?L"计时结束后可体验掌心动作。":cfg.outfit==Star?L"挥手或按住膝上手背，送出行星。":
        cfg.outfit==Homewear?L"挥手或按住膝上手背，让蝴蝶飞走。":L"挥手或按住膝上手背，送出雪花。",baseFont,muted);
  footer=L"飞行、星图和抱星动作使用月白机能装。自动巡游会避开专注时段。";
 }else if(activePage==7){
  Entry weekDays[7];int total=week(book,today(),weekDays),days=0;
  for(auto& d:weekDays)if(d.minutes)++days;
  U sky=RGBX(41,37,74),ice=RGBX(221,218,255),gold=RGBX(255,225,161);
  pill(dc,box(34,136,468,143),sky,sky,scaled(16));
  label(dc,53,146,170,29,L"七夜星图",boldFont,white);
  num(t,days);add(t,L" 天  ·  ");num(t,total);add(t,L" 分钟");
  label(dc,220,146,261,29,t,baseFont,ice,0x826);
  for(int i=0;i<7;++i){
   int x=73+65*i,minutes=weekDays[i].minutes;
   int y=223-28*small(minutes,book.goal)/book.goal;
   U c=minutes>=book.goal?gold:minutes?ice:RGBX(112,106,152);
   int r=minutes>=book.goal?10:minutes?7:3;
   if(minutes){
    pill(dc,box(x-r-4,y-r-4,2*r+8,2*r+8),RGBX(66,58,102),RGBX(66,58,102),scaled(18));
    fill(dc,box(x-r,y-1,2*r,2),c);fill(dc,box(x-1,y-r,2,2*r),c);
   }
   pill(dc,box(x-3,y-3,6,6),c,c,scaled(4));
   *t=0;if(i==6)set(t,L"今天");else{num(t,weekDays[i].date/100%100);add(t,L"/");num(t,weekDays[i].date%100);}
   label(dc,x-30,242,60,24,t,baseFont,i==6?white:ice,0x825);
  }
  label(dc,43,286,200,28,L"常用学习任务",boldFont);
  label(dc,214,286,275,28,L"专注点亮星星，达标变金色",baseFont,muted,0x826);
  label(dc,45,362,270,26,L"任务名称",baseFont,muted);
  label(dc,378,362,113,26,L"时长（分钟）",baseFont,muted);
  pill(dc,box(42,389,320,37),mist,edge,scaled(8));
  pill(dc,box(376,389,117,37),mist,edge,scaled(8));
  footer=pinsDamaged?L"星笺文件读取异常，已保护原文件。":L"仅保存在本机。选择一个位置，填入任务后点保存。";
 }else if(activePage==8){
  galleryContent(dc);footer=L"试穿不改变桌面姿势。回到「陪伴」可重新开启自动换装。";
 }else if(activePage==9){
  memoriesContent(dc);
  footer=keepsDamaged?L"文件异常，已保护原件。":keepsError?L"回忆保存失败，请检查写入权限。":L"最多 48 个字，明文保存在本机，不会发送给模型。";
 }
 bool flash=now<hintUntil;
 label(dc,22,516,496,30,flash?hint:writeError?L"无法保存设置，请检查当前用户的本地目录写入权限。":footer,baseFont,flash?mint:muted,0x8824);
}


void closeRoom(){
 if(activePage==9&&IsWindowVisible(panel))stashLeaf();
 ShowWindow(panel,0);releasePreview();roomPortrait.clear();writeField(KEY_EDIT,L"");
 populateTime();populateModel();hintUntil=0;
}
void room(int page){
 if(!panel)return;
 bool closed=!IsWindowVisible(panel);
 if(!closed&&activePage==9&&page!=9)stashLeaf();
 if(page==7&&(closed||activePage!=7))editSlot(chosen);
 if(page==8&&(closed||activePage!=8)){fitting=cfg.outfit;poseTab=0;}
 if(page==9&&(closed||activePage!=9)){int due=keeps.firstDue(today());chooseCard(due<0?leaf:due);}
 activePage=limit(page,0,9);eraseUntil=removeBy=0;hintUntil=0;
 if(closed){
  Rect r=work(),bounds{};GetWindowRect(panel,&bounds);
  int w=bounds.r-bounds.l,h=bounds.b-bounds.t;
  int x=displayAt.x-scaled(18)-w;
  if(x<r.l)x=displayAt.x+frame.pitch+scaled(12);
  if(x+w>r.r)x=r.l+(r.r-r.l-w)/2;
  int y=limit(displayAt.y+(frame.totalH()-h)/2,r.t,big(r.t,r.b-h));
  SetWindowPos(panel,cfg.top?TOP:NOTOP,x,y,0,0,0x11);
  startupEnabled=startup();writeInt(GOAL_EDIT,book.goal);
 }
 for(int i=0;i<nWidgets;i++){
  auto& v=widgets[i];
  ShowWindow(v.hwnd,v.page<0||v.page==activePage?5:0);
  if(v.page<0)InvalidateRect(v.hwnd,nullptr,0);
 }
 if(activePage!=0)releasePreview();
 syncPanel();ShowWindow(panel,5);SetForegroundWindow(panel);
 if(activePage==2){SetFocus(item(INPUT_EDIT));logToEdit();}
 else SetFocus(panel);
 updatePanel();
}
bool saveTime(){
 int a=readInt(FOCUS_EDIT),b=readInt(REST_EDIT),c=readInt(WATER_EDIT),d=readInt(STAND_EDIT);
 W v[12];readField(BED_EDIT,v);
 if(a<1||a>180||b<1||b>60){note(L"请把专注设为 1–180 分钟，休息设为 1–60 分钟。");return false;}
 if(c<1||c>240||d<1||d>240){note(L"喝水和久坐间隔均需在 1–240 分钟内。");return false;}
 int i=0;while(v[i]&&v[i]!=L':'&&v[i]!=L'：')++i;
 if((i!=1&&i!=2)||len(v)!=i+3){note(L"睡觉时间请按 23:10 这样的 24 小时格式填写。");return false;}
 v[i]=0;int h=number(v),m=number(v+i+1);
 if(h<0||h>=24||m<0||m>=60){note(L"请输入有效的 24 小时时间，例如 23:10。");return false;}
 if(cfg.bedtime!=h*60+m||!cfg.bedOn)cfg.bedDay=0;
 if(c!=cfg.water||(cfg.drinkOn!=0)!=checked(WATER_CHECK))alerts.drink=now+c*60000ULL;
 if(d!=cfg.stand||(cfg.standOn!=0)!=checked(STAND_CHECK))alerts.stand=now+d*60000ULL;
 cfg.focus=a;cfg.rest=b;cfg.water=c;cfg.stand=d;cfg.bedtime=h*60+m;
 cfg.drinkOn=checked(WATER_CHECK);cfg.standOn=checked(STAND_CHECK);cfg.bedOn=checked(BED_CHECK);
 pending.filter(cfg);saveNow();populateTime();note(writeError?L"只对本次运行生效，未能保存到本机。":L"时间设置已保存。");return true;
}
void saveModel(){
 if(busy)return;
 static Config fresh;static Url target;
 W value[513];fresh=cfg;fresh.online=checked(ONLINE_CHECK);
 readField(URL_EDIT,fresh.url);readField(MODEL_EDIT,fresh.model);
 if(fresh.online&&(!*fresh.model||!parseUrl(fresh.url,target))){
  note(L"请填写有效的 HTTPS 服务地址和模型名。本机可用 HTTP。");return;
 }
 // Endpoint changes invalidate the old credential, including changes to case-sensitive paths.
 int j=0;while(cfg.url[j]&&cfg.url[j]==fresh.url[j])j++;
 bool changed=cfg.url[j]!=fresh.url[j];
 readField(KEY_EDIT,value);
 if(*value&&(!validKey(value)||!parseUrl(fresh.url,target))){
  wipe(value,sizeof(value));note(L"请检查服务地址，密钥不能包含空格或换行。");return;
 }
 if((*value||changed)&&!protectKey(fresh,value)){
  wipe(value,sizeof(value));note(L"Windows 未能保护密钥，本次设置没有更改。");return;
 }
 wipe(value,sizeof(value));cfg=fresh;
 wipe(&net,sizeof(net));saveNow();populateModel();syncPanel();
 note(writeError?L"本次生效，无法写入本机。":cfg.online?L"已启用在线对话。到「聊天」发送第一条消息。":L"已切换到本地对话。");
}
bool localAction(S s);
Reply companionReply(S question){
 Reply r=localTalk(question,wall.hour,level(cfg.xp),conversation++);
 if(has(question,L"学不进去")||has(question,L"不想学")||has(question,L"拖延")){
  r=focus.phase?Reply{Read,L"先不加任务。我们只做眼前最容易的那一步。"}:
    Reply{Idle,L"先把书翻到要看的那页就算开始。想试试短短一轮，发「陪我五分钟」。"};
 }else if(has(question,L"还记得")||has(question,L"复习什么")){
  r=keeps.firstDue(today())>=0?Reply{Read,L"有一页到了回顾日。发「回忆」，先想想上次你写了什么。"}:
    Reply{Idle,L"可以把想留住的事写成「/记住 一句话」。它会只待在本机的回忆簿里。"};
 }else if(has(question,L"抱抱")){r={Happy,L"把翅膀往这边挪一点。来，咱们安静待一会儿。"};temper.change(Cozy,now,220);}
 else if(has(question,L"龙角")&&temper.get(now)==Grumpy)r={Angry,L"还惦记着我的角？这次只许摸摸头发。"};
 return r;
}
void sendChat(){
 W question[701];readField(INPUT_EDIT,question);if(!question[0])return;
 if(localAction(question)){writeField(INPUT_EDIT,L"");SetFocus(item(INPUT_EDIT));wipe(question,sizeof(question));return;}
 if(busy){note(L"上一条回复还没到，输入的文字会保留。");wipe(question,sizeof(question));return;}
 writeField(INPUT_EDIT,L"");appendChat(L"你",question);asleep=false;autoSleep=false;
 if(cfg.online&&requestModel(pet,cfg,question)){syncPanel();note(L"小白正在等模型回复，桌宠仍可正常互动。");}
 else{
  if(cfg.online)appendChat(L"系统",L"模型设置或密钥不可用，这条消息用本地台词回复。");
  Reply r=companionReply(question);
  if(r.pose==Sleep)asleep=true;
  appendChat(L"小白 · 本地",r.text);speak(r.text,r.pose);syncPanel();
 }
 if(now-lastXP>30000){gain(cfg,1);lastXP=now;needWrite=true;}
 SetFocus(item(INPUT_EDIT));wipe(question,sizeof(question));
}
void respondOnline(){
 busy=false;hintUntil=0;
 if(net.success){
  rememberReply();appendChat(L"小白",net.answer);
  Pose emotion=has(net.answer,L"晚安")?Sleep:has(net.answer,L"咖啡")?Coffee:has(net.answer,L"开心")?Happy:Idle;
  speak(net.answer,emotion);
 }else{
  appendChat(L"连接提示",net.answer);
  Reply r=companionReply(net.question);if(r.pose==Sleep)asleep=true;
  appendChat(L"小白 · 本地",r.text);speak(r.text,r.pose);
  note(L"在线请求未成功，已使用本地回复。");
 }
 syncPanel();
}
L PanelProc(H h,U msg,Q wp,L lp){
 switch(msg){
 case 0x10:closeRoom();return 0;
 case 0x14:return 1;
 case 0x100:if(wp==27){closeRoom();return 0;}break;
 case 0x111:if((wp>>16)==0x300&&(wp&65535)==NOTE_EDIT)removeBy=0;
  if((wp>>16)==0x300&&((wp&65535)==PIN_TITLE||(wp&65535)==PIN_MIN))eraseUntil=0;
  if(lp&&(wp>>16)==0){act(int(wp&65535));return 0;}break;
 case 0x2b:if(lp){button(*(DrawItem*)lp);return 1;}break;
 case 0x133:case 0x138:{
  int id=GetDlgCtrlID((H)lp);
  bool soft=id==NOTE_EDIT||id==PIN_TITLE||id==PIN_MIN||id==GOAL_EDIT||id==LOG_EDIT||id==INPUT_EDIT||id==URL_EDIT||id==MODEL_EDIT||id==KEY_EDIT||(id>=FOCUS_EDIT&&id<=BED_EDIT);
  SetTextColor((H)wp,ink);SetBkColor((H)wp,soft?mist:white);return (L)(soft?softBrush:whiteBrush);}
 case 0x318:if(wp){panelContent((H)wp);return 0;}break;
 case 15:{
  Paint p{};H dc=BeginPaint(h,&p);panelContent(dc);EndPaint(h,&p);return 0;}
 }
 return DefWindowProcW(h,msg,wp,lp);
}
