// Exercise the same Win32 command handlers and persistence code as the application.
// Only the OS boundary is simulated. No application data or keys are read from disk.
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include "../src/bai.cpp"
int checks=0;
#define TEST(expr) do{checks++;if(!(expr)){std::fprintf(stderr,"flow test line %d failed: %s\n",__LINE__,#expr);std::abort();}}while(0)
struct Window {W value[740];int visible,limit;bool checked,enabled;int x,y,w,h;};
Window handles[256];
Window& window(H h){return *static_cast<Window*>(h);}
Q ticks=900000;
Time dateTime{2026,12,0,20,20,10,0,0};
U idleTime=0; L exStyle=EX_LAYER|EX_TOOL|EX_NOACT;
B saved[sizeof(ProfileV2)+16],temporary[sizeof(saved)];
L fileSize=-1;U tmpSize=0;int writes=0;
bool shortRead=false,failMove=false;
int alertCount=0;W lastAlert[256];
extern "C" Q GetTickCount64(){return ticks;}
extern "C" void GetLocalTime(Time* t){*t=dateTime;}
extern "C" int GetLastInputInfo(LastInput* v){v->tick=U(ticks)-idleTime;return 1;}
extern "C" H CreateWindowExW(U,S,S label,U,int x,int y,int w,int h,H parent,H id,H,H){
 auto& c=handles[(Q)id];c={};c.x=x;c.y=y;c.w=w;c.h=h;set(c.value,label);
 return &c;
}
extern "C" int SetWindowTextW(H h,S s){set(window(h).value,s);return 1;}
extern "C" int GetWindowTextW(H h,W* out,int n){copyto(out,window(h).value,n);return len(out);}
extern "C" H GetDlgItem(H,int id){return &handles[id];}
extern "C" int ShowWindow(H h,int value){window(h).visible=!!value;return 1;}
extern "C" int IsWindowVisible(H h){return h&&window(h).visible;}
H fakeForeground=nullptr,fakeExternal=nullptr;bool fakeMinimized=false,fakeExternalValid=true;
Rect fakeExternalRect{450,440,1300,960};
extern "C" H GetForegroundWindow(){return fakeForeground;}
extern "C" int IsWindow(H h){return h&&h==fakeExternal&&fakeExternalValid;}
extern "C" int IsIconic(H h){return h==fakeExternal&&fakeMinimized;}
extern "C" int EnableWindow(H h,int yes){window(h).enabled=yes;return 1;}
extern "C" L SendMessageW(H h,U id,Q w,L){
 auto& c=window(h);
 if(id==0xf1)c.checked=w;
 if(id==0xf0)return c.checked;
 if(id==0xc5)c.limit=w;
 return 0;
}
extern "C" int SetForegroundWindow(H){return 1;}
extern "C" H SetFocus(H h){return h;}
extern "C" int InvalidateRect(H,const Rect*,int){return 1;}
extern "C" int SetWindowPos(H h,H,int x,int y,int w,int v,U flags){
 auto& c=window(h);if(!(flags&1)){c.w=w;c.h=v;}if(!(flags&2)){c.x=x;c.y=y;}return 1;
}
extern "C" H CreateRoundRectRgn(int,int,int,int,int,int){return (H)1;}
extern "C" int SetWindowRgn(H,H,int){return 1;}
extern "C" L SetWindowLongPtrW(H,int,L s){L prev=exStyle;exStyle=s;return prev;}
extern "C" L GetWindowLongPtrW(H,int){return exStyle;}
extern "C" int KillTimer(H,Q){return 1;}
extern "C" Q SetTimer(H,Q n,U,H){return n;}
extern "C" H MonitorFromPoint(Pt,U){return (H)2;}
Rect workRect{0,0,1920,1040};
extern "C" int GetMonitorInfoW(H,Monitor* m){m->work=workRect;return 1;}
extern "C" int GetWindowRect(H h,Rect* r){*r=(h&&h==fakeExternal)?fakeExternalRect:Rect{0,0,536,552};return 1;}
extern "C" int RegOpenKeyExW(H,S,U,U,H*){return 2;}
extern "C" int Shell_NotifyIconW(U,Notify* notice){
 if(notice->flags&16){alertCount++;set(lastAlert,notice->info);}return 1;
}
extern "C" U GetEnvironmentVariableW(S,W* p,U n){copyto(p,L"X:\\FakeUser",n);return len(p);}
extern "C" int CreateDirectoryW(S,H){return 1;}
extern "C" H CreateFileW(S,U mode,U,H,U,U,H){
 if(mode==0x80000000)return fileSize<0?INVALID:(H)1;
 return (H)2;
}
extern "C" U GetLastError(){return 2;}
extern "C" int GetFileSizeEx(H,L* n){*n=fileSize;return 1;}
extern "C" int CloseHandle(H){return 1;}
extern "C" int ReadFile(H,H out,U n,U* result,H){
 *result=shortRead?n-1:n;std::memcpy(out,saved,*result);return 1;
}
extern "C" int WriteFile(H,const void* src,U n,U* bytes,H){
 std::memcpy(temporary,src,n);*bytes=tmpSize=n;return 1;
}
extern "C" int MoveFileExW(S,S,U){
 if(failMove)return 0;
 std::memcpy(saved,temporary,tmpSize);fileSize=tmpSize;writes++;return 1;
}
extern "C" int DeleteFileW(S){return 1;}
#ifdef BAI_CAPTURE
#include "../obj/capture-apis.inc"
#else
#include "../obj/unexpected.inc"
#endif
void advance(int ms){ticks+=ms;PetProc(pet,0x113,2,0);}
void buttonClick(int id){PanelProc(panel,0x111,id,(L)item(id));}
void submit(S s){writeField(INPUT_EDIT,s);buttonClick(SEND);}
void checkLayout(int density){
 dpi=density;nWidgets=0;makeWidgets();
 bool ok=nWidgets>40&&nWidgets<count(widgets);
 for(int i=0;i<nWidgets;i++){
  auto& a=widgets[i];auto& v=window(a.hwnd);
  if(v.x<0||v.y<0||v.x+v.w>scaled(PW)||v.y+v.h>scaled(PH))ok=false;
  for(int j=0;j<i;j++){
   auto& b=widgets[j];auto& u=window(b.hwnd);
   if(a.id==b.id)ok=false;
   if(a.page!=b.page&&a.page>=0&&b.page>=0)continue;
   if(v.x<u.x+u.w&&u.x<v.x+v.w&&v.y<u.y+u.h&&u.y<v.y+v.h)ok=false;
  }
 }
 TEST(ok);
}
int main(){
 pet=&handles[1];tip=&handles[2];panel=&handles[3];badgeWindow=&handles[4];
 haveTray=true;hidden=true;now=ticks;wall=dateTime;nextEvent=~0ULL;
 frame.setup(386);
 checkLayout(72);checkLayout(120);checkLayout(144);checkLayout(192);checkLayout(96);
 TEST(!loadSettings()&&storageReady&&book.goal==100&&cfg.focus==25);
 defaults(cfg);cfg.xp=97;cfg.visits=8;cfg.total=23;cfg.outfit=Homewear;
 cfg.day=20261220;cfg.doneToday=2;cfg.x=1560;cfg.y=590;cfg.quiet=1;
 std::memcpy(saved,&cfg,sizeof(cfg));fileSize=sizeof(cfg);cfg={};
 TEST(loadSettings()&&cfg.xp==97&&cfg.total==23&&cfg.doneToday==2&&cfg.visits==8&&cfg.outfit==1);
 TEST(book.get(today()).minutes==0);
 alerts.reset(now,cfg);populateTime();populateModel();room(0);
 TEST(activePage==0&&IsWindowVisible(item(SILVER))&&!IsWindowVisible(item(SEND)));
 buttonClick(AUTO_LOOK);TEST(cfg.outfit==Star&&book.automatic);
 dateTime.hour=22;advance(1000);TEST(cfg.outfit==Homewear&&book.automatic);
 buttonClick(NIGHT);TEST(cfg.outfit==Star&&!book.automatic);
 buttonClick(JOURNAL);writeInt(GOAL_EDIT,0);buttonClick(GOAL_SAVE);TEST(book.goal==100);
 writeInt(GOAL_EDIT,25);buttonClick(GOAL_SAVE);TEST(book.goal==25&&fileSize==sizeof(ProfileV2));
 buttonClick(TIMEPAGE);writeInt(REST_EDIT,8);writeField(BED_EDIT,L"25:77");buttonClick(SAVE_TIME);
 TEST(cfg.rest==5);writeField(BED_EDIT,L"23:15");buttonClick(SAVE_TIME);TEST(cfg.rest==8&&cfg.bedtime==1395);
 buttonClick(CHAT);
 TEST(IsWindowVisible(item(SEND))&&!IsWindowVisible(item(GOAL_EDIT)));
 submit(L"/称呼 阿星");TEST(same(book.nickname,L"阿星"));
 submit(L"专注 25 分钟 大学物理");
 TEST(focus.phase==1&&!focus.paused&&same(book.task,L"大学物理")&&same(handles[QUICK_GO].value,L"暂停计时"));
 TEST(has(chatlog,L"阿星，开始专注")&&focus.remain(now)==1500000&&handles[STOP].enabled);
 Q deadline=focus.due;
 submit(L"专注 12 分钟 英语");TEST(focus.due==deadline&&same(book.task,L"大学物理"));
 int before=writes;advance(61001);TEST(writes==before+1&&focus.remain(now)==1438999);
 buttonClick(QUICK_GO);TEST(focus.paused&&same(handles[QUICK_GO].value,L"继续计时"));
 advance(600000);TEST(focus.paused&&focus.remain(now)==1438999);
 submit(L"继续");advance(10001);
 PetProc(pet,0x11,0,0);
 TEST(focus.remain(now)==1428998);
 cfg={};book={};focus.stop();ticks+=3700000;now=ticks;
 TEST(loadSettings()&&focus.paused&&focus.remain(now)==1428998);
 TEST(same(book.task,L"大学物理")&&same(book.nickname,L"阿星")&&cfg.outfit==Star&&cfg.total==23);
 alerts.reset(now,cfg);submit(L"继续");advance(1001);
 PetProc(pet,0x218,4,0);TEST(focus.paused&&focus.remain(now)==1427997);
 hidden=false;badge(true);TEST(IsWindowVisible(badgeWindow));
 buttonClick(THROUGH);TEST(passThrough&&(exStyle&32)&&!IsWindowVisible(badgeWindow));
 PetProc(pet,CALLBACK_TRAY,1,0x202);TEST(!passThrough&&!(exStyle&32)&&IsWindowVisible(badgeWindow));
 hidden=true;badge(true);buttonClick(CHAT);
 submit(L"继续");advance(1427996);TEST(cfg.total==23&&focus.phase==1);
 advance(1);TEST(cfg.total==24&&cfg.doneToday==3&&focus.phase==2&&book.get(today()).minutes==25);
 TEST(has(lastAlert,L"大学物理")&&has(lastAlert,L"目标达成")&&focus.remain(now)==480000);
 TEST(cfg.xp==105);submit(L"今日进度");TEST(has(chatlog,L"已记 25 分钟")&&has(chatlog,L"近七天 25 分钟"));
 advance(480001);TEST(!focus.phase&&!book.task[0]&&cfg.total==24&&!handles[STOP].enabled);
 submit(L"专注 40 分钟 阅读");advance(14000);submit(L"结束本轮");
 TEST(!focus.phase&&!book.task[0]&&book.get(today()).minutes==25&&cfg.total==24);
 buttonClick(QUICK_DRINK);buttonClick(QUICK_DRINK);TEST(cfg.waterToday==1);
 submit(L"我卡住了");TEST(has(chatlog,L"书签")||has(chatlog,L"答案遮起来"));
 cfg.online=1;TEST(!localAction(L"继续")&&!localAction(L"你在吗"));
 TEST(localAction(L"/继续")&&localAction(L"换上月白机能")&&cfg.outfit==Moon);
 cfg.online=0;submit(L"/称呼 清除");TEST(!book.nickname[0]);
 buttonClick(CLEAR);TEST(!chatlog[0]&&net.turns==0);
 int messages=alertCount;pending.add(1);pending.add(2);pending.add(3);
 bubbleUntil=noticeUntil=0;advance(1000);TEST(alertCount==messages+1&&has(lastAlert,L"睡觉"));
 advance(5000);TEST(alertCount==messages+1);
 advance(5000);TEST(alertCount==messages+2&&has(lastAlert,L"起来接一杯水"));
 dateTime.day=21;dateTime.hour=0;advance(1000);TEST(!cfg.doneToday&&cfg.total==24&&cfg.visits==9);
 Entry history[7];TEST(week(book,today(),history)==25&&history[5].minutes==25&&history[6].minutes==0);
 before=writes;failMove=true;saveNow();TEST(writeError&&writes==before);failMove=false;
 TEST(loadSettings()&&book.goal==25&&cfg.total==24);
 shortRead=true;TEST(!loadSettings()&&!storageReady&&badProfile);saveNow();TEST(writes==before);
 shortRead=false;fileSize++;TEST(!loadSettings()&&!storageReady);saveNow();TEST(writes==before);
 // A sidecar is independent of the main snapshot. Test I/O here using the same single-file stub.
 badProfile=false;storageReady=true;shortRead=false;dir.pref.reset();dir.pref.view=CloseUp;
 TEST(appearanceIO(true)&&fileSize==16);dir.pref.reset();TEST(appearanceIO(false)&&dir.pref.view==CloseUp);
 saved[0]=0;TEST(!appearanceIO(false)&&dir.pref.view==Smart);
 TEST(!loadSettings()&&!storageReady);storageReady=true;
 buttonClick(SCENES);TEST(activePage==6&&IsWindowVisible(item(FLY)));
 buttonClick(VIEW_PEEK);TEST(dir.pref.view==CloseUp);
 buttonClick(ROAM);buttonClick(REDUCE);
 TEST(dir.pref.reduce&&dir.pref.roam&&!handles[ROAM].enabled);
 buttonClick(REDUCE);buttonClick(VIEW_AUTO);
 buttonClick(CHAT);cfg.online=1;submit(L"坐好");TEST(dir.pref.view==Classic&&!busy);
 submit(L"探头");TEST(dir.pref.view==CloseUp&&!busy);
 submit(L"自动视图");TEST(dir.pref.view==Smart&&!busy);

 buttonClick(STARMAP);TEST(activePage==7&&IsWindowVisible(item(PIN_SAVE)));
 buttonClick(SLOT_B);TEST(chosen==1&&readInt(PIN_MIN)==cfg.focus);
 writeField(PIN_TITLE,L"电磁感应");writeInt(PIN_MIN,181);buttonClick(PIN_SAVE);
 TEST(!pins.slots[1].minutes);
 writeInt(PIN_MIN,35);buttonClick(PIN_SAVE);
 TEST(fileSize==sizeof(StarBook)&&pins.slots[1].minutes==35);
 pins={};TEST(pinsIO(pins,false)&&same(pins.slots[1].title,L"电磁感应"));
 failMove=true;writeInt(PIN_MIN,10);buttonClick(PIN_SAVE);TEST(pins.slots[1].minutes==35);failMove=false;
 buttonClick(PIN_START);TEST(!focus.phase);
 buttonClick(SLOT_A);buttonClick(SLOT_B);TEST(readInt(PIN_MIN)==35);
 buttonClick(PIN_CLEAR);TEST(pins.slots[1].minutes==35);
 ticks+=5000;buttonClick(PIN_CLEAR);TEST(pins.slots[1].minutes==35);
 buttonClick(SLOT_B);TEST(!eraseUntil);
 buttonClick(PIN_START);TEST(focus.phase==1&&same(book.task,L"电磁感应")&&focus.span==2100000&&activePage==1);
 Q due=focus.due;ticks+=1000;buttonClick(STARMAP);buttonClick(PIN_START);TEST(focus.due==due);
 buttonClick(PIN_CLEAR);buttonClick(PIN_CLEAR);TEST(!pins.slots[1].minutes&&focus.due==due);
 saved[0]=0;TEST(!pinsIO(pins,false));pinsDamaged=true;TEST(!pinsIO(pins,true));pinsDamaged=false;
 buttonClick(STOP);hidden=true;
 buttonClick(CLOSET);TEST(activePage==8&&IsWindowVisible(item(LOOK_C)));
 int currentLook=cfg.outfit;
 for(int i=0;i<4;i++){buttonClick(TRY_IDLE+i);TEST(poseTab==i&&cfg.outfit==currentLook);}
 buttonClick(LOOK_B);TEST(cfg.outfit==currentLook&&fitting==1);
 buttonClick(WEAR);TEST(cfg.outfit==Homewear&&!book.automatic);
 buttonClick(MEMORIES);TEST(activePage==9&&IsWindowVisible(item(NOTE_EDIT)));
 keeps={0x34494142};buttonClick(NOTE_A);writeField(NOTE_EDIT,L"把错题讲给我听");
 buttonClick(NOTE_SAVE);TEST(fileSize==sizeof(Keepsakes)&&keeps.notes[0].due==dayAfter(today()));
 Keepsakes onDisk{};TEST(keepFile(onDisk,false)&&same(onDisk.notes[0].text,L"把错题讲给我听"));
 writeField(NOTE_EDIT,L"mA");buttonClick(NOTE_B);
 TEST(identicalText(drafts[0],L"mA")&&identicalText(keeps.notes[0].text,L"把错题讲给我听"));
 writeField(NOTE_EDIT,L"初稿");buttonClick(CHAT);buttonClick(MEMORIES);
 TEST(identicalText(handles[NOTE_EDIT].value,L"初稿"));writeField(NOTE_EDIT,L"");
 buttonClick(NOTE_A);TEST(!*drafts[1]&&identicalText(handles[NOTE_EDIT].value,L"mA"));
 buttonClick(NOTE_SAVE);TEST(!*drafts[0]&&identicalText(keeps.notes[0].text,L"mA"));
 writeField(NOTE_EDIT,L"MA");buttonClick(NOTE_SAVE);
 TEST(keepFile(onDisk,false)&&identicalText(onDisk.notes[0].text,L"MA"));
 buttonClick(NOTE_DONE);TEST(!keeps.reviews);
 for(int step=0;step<3;step++){
  int d=keeps.notes[0].due;dateTime.year=d/10000;dateTime.month=d/100%100;dateTime.day=d%100;
  TEST(keeps.firstDue(d)==0);buttonClick(NOTE_DONE);
  TEST(keeps.reviews==step+1&&keeps.notes[0].step==step+1);
  buttonClick(NOTE_DONE);TEST(keeps.reviews==step+1);
 }
 TEST(!keeps.notes[0].due);buttonClick(NOTE_AGAIN);TEST(keeps.notes[0].due==dayAfter(today()));
 buttonClick(NOTE_ERASE);buttonClick(NOTE_B);buttonClick(NOTE_A);
 buttonClick(NOTE_ERASE);TEST(keeps.notes[0].date);
 failMove=true;buttonClick(NOTE_ERASE);TEST(keeps.notes[0].date&&keepsError);failMove=false;
 buttonClick(NOTE_ERASE);buttonClick(NOTE_ERASE);TEST(!keeps.notes[0].date);
 saved[0]=0;TEST(!keepFile(onDisk,false));keepsDamaged=true;TEST(!keepFile(keeps,true));keepsDamaged=false;
 TEST(!validDate(20250229)&&validDate(20240229)&&dayAfter(20240228)==20240229);
 TEST(later(20261229,7)==20270105&&dayAfter(20240229)==20240301);
 TEST(!shortLine(L"")&&!shortLine(L"\\n\t")&&!shortLine(L"1234567890123456789012345678901234567890123456789"));
 int day=20261201;
 for(int i=0;i<35;i++){keeps.merge({day,35,1},day);TEST(keeps.read(day)==35&&keeps.valid());day=dayAfter(day);}
 TEST(!keeps.read(20261205)&&keeps.read(20261206)==35);
 buttonClick(CHAT);cfg.online=1;
 submit(L"/记住 星图|月亮的背面");TEST(!busy&&keeps.notes[0].date&&!has(chatlog,L"月亮的背面"));
 submit(L"/记住 星图|月亮的背面");TEST(!keeps.notes[1].date);
 submit(L"回忆");TEST(masked&&activePage==9&&same(handles[NOTE_EDIT].value,L"星图"));
 TEST(!handles[NOTE_SAVE].enabled&&!handles[NOTE_DONE].enabled&&handles[NOTE_SHOW].enabled);
 buttonClick(NOTE_SHOW);TEST(!masked&&has(handles[NOTE_EDIT].value,L"月亮的背面"));
 buttonClick(NOTE_SHOW);TEST(masked&&!has(handles[NOTE_EDIT].value,L"背面"));
 buttonClick(NOTE_C);writeField(NOTE_EDIT,L"保留的草稿");buttonClick(CHAT);
 submit(L"／ 记下：第二页");TEST(!busy&&identicalText(keeps.notes[1].text,L"第二页"));
 submit(L"记住 第三页");TEST(!keeps.notes[2].date&&!*drafts[1]&&*drafts[2]);
 buttonClick(MEMORIES);buttonClick(NOTE_C);writeField(NOTE_EDIT,L"");buttonClick(CHAT);
 submit(L"记住 第三页");submit(L"/记住 第四页");
 TEST(!busy&&has(hint,L"写满")&&same(keeps.notes[2].text,L"第三页"));
 submit(L"心情");TEST(!busy&&has(chatlog,L"我现在"));submit(L"陪我五分钟");TEST(focus.phase==1&&focus.span==300000);
 Q protect=focus.due;submit(L"先学五分钟");TEST(focus.due==protect);
 TEST(has(companionReply(L"不想学").text,L"先不加任务"));
 TEST(companionReply(L"抱抱").pose==Happy&&temper.get(now)==Cozy);
 TEST(cueSplit(L"题｜答")==1&&!cueSplit(L"")&&!cueSplit(L"题|"));
 std::printf("PASS  %d flow checks: simulated Win32 controls at 5 densities, v1 migration, chat, suspend, restart, completion, alerts, passthrough, failed save.\n",checks);return 0;
}
