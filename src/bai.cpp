#include "win.h"
#include "core.h"
#include "journal.h"
#include "json.h"
#include "network.h"
#include "motion.h"
#include "performance.h"
#include "desktop.h"
#include "panel.h"
#include "badge.h"
#include "commands.h"

int animMs;
bool haveTray,needTrayRefresh;
int idleSequence,routineGreeting;
Pose lastRoutine=Idle;
void setTimers(){
 int delay=dir.delay(hidden,cfg.eco!=0,visibleState(),now);
 if(reelStart&&!hidden)delay=cfg.eco?70:15;
 if(delay&&!cfg.eco&&!dir.pref.reduce){
  if((perch.target&&now-perch.begin<350)||pickup.dir||pressed||fx.reaching(now)||fx.greeting(now)||fx.snowing(now)||fx.stretching(now)||fx.living(now)||fx.stepping(now)||now<fx.trackingUntil||fx.press.active(now)||fx.wink(now)||fx.gleam(now)<2200||
     fx.petting.age(now)<1460||now-blinkStart<265||(nextBlink>=now&&nextBlink-now<85))delay=15;
  // Bound the redraw cost on very large surfaces.
  if(frame.h>=700&&delay<30)delay=30;
 }
 if(artStage.active()&&!hidden)delay=artStage.playing()?(frame.h>=700?30:15):45;
 if(moonlight.on&&!hidden){
  bool active=moonlight.busy(now);
  bool hover=moonlight.gift.enabled&&(now-moonlight.start)%6000<3550;
  delay=active?(frame.h>=700?30:16):(hover?32:44);
 }
 if(delay==animMs)return;
 KillTimer(pet,1);
 if(delay)SetTimer(pet,1,delay,nullptr);
 animMs=delay;
}
void endReel(){
 if(reelStart){fx.dismissOffer();reelStart=0;reelScene=-1;expressionUntil=0;dir.lounge=false;badge(true);}
 dir.route.finish();
}
void showPet(bool show){
 if(!show){moonlight.stop();artStage.stop();perch.clear();endReel();fx.reset();if(pressed){pressed=dragging=false;ReleaseCapture();}}
 hidden=!show;
 if(show){
  clampPet();displayAt=chairToWindow(work());draw();ShowWindow(pet,4);movePet();
 }else{
  ShowWindow(tip,0);ShowWindow(pet,0);bubbleUntil=0;prepared.clear();dropTextures();
 }
 badge(true);setTimers();syncPanel();
}
void dismiss(){
 expressionUntil=bubbleUntil=0;ShowWindow(tip,0);
}
void chooseOutfit(int value){
 useWardrobe(value);
 if(!hidden){
  Pose active=visibleState();
  speak(cfg.outfit==Star?L"月亮扣好了。今晚要去哪一片星海？":cfg.outfit==Homewear?L"终于能穿拖鞋了。毛线会勾到角，所以这件是开衫。":L"换好啦。银色在阳光底下最好看。",active,3200);
 }
 syncPanel();
}
void takeFlight(bool authored=false){
 authoredFlight=false;
 if(hidden)showPet(true);
 dismiss();fx.reset();
 followPerch();
 Rect area=work();Frame airborne;airborne.fit(Airborne,nominalHeight,area.r-area.l,true);
 if(stage==Seated&&cfg.outfit==Moon&&!cfg.eco&&!cfg.quiet&&!dir.pref.reduce&&!focus.phase&&!asleep&&!autoSleep&&!reelStart)
  dir.route.launchDirected(now,area,{cfg.x,cfg.y},{cfg.x,cfg.y},frame.w,frame.h,frame.pad,airborne.w,airborne.pad);
 else dir.route.launch(now,area);
 if(authored&&dir.route.directed){
  Rect safe=AppK1::safe(area,nominalHeight,dir.route.space.mirror!=0);
  FlightSpace old=dir.route.space;
  if(AppK1::fitW(nominalHeight)+2*AppK1::gutter(nominalHeight)<1664&&
     dir.route.space.constrainAuthored(safe)&&authoredK1.load()){
   authoredFlight=true;
  }else{dir.route.space=old;authoredK1.clear();note(L"这里空间不足或新骨骼素材不可用，安全使用经典环飞。");}
 }
#ifdef BAI_NATIVE_REEL
 if(authored){
  Rect safe=AppK1::safe(area,nominalHeight,dir.route.space.mirror!=0);
  recordAuthoredPlan(authoredFlight,dir.route.directed,area.r-area.l,area.b-area.t,cfg.x,cfg.y,nominalHeight,safe.l,safe.t,safe.r,safe.b);
 }
#endif
 if(perch.target)perchFlight.begin(perch.target,{cfg.x,cfg.y});
 else perchFlight.clear();
 dir.lastMotion=now;dir.roamAt=now+265000+randomU()%157000;
 draw();setTimers();syncPanel();
}
void doReel(){
 if(!reelStart)return;
 int elapsed=int(small<Q>(now-reelStart,30000));
 int ends[]={2350,5010,6600,7980,13660,17750,20150,23400};
 Pose poses[]={Idle,Idle,Happy,Angry,Idle,Read,Coffee,Sleep};
 int i=0;while(i<count(ends)&&elapsed>=ends[i])i++;
 if(i==reelScene)return;
 if(i>=count(ends)){endReel();syncPanel();setTimers();return;}
 reelScene=i;dir.lounge=i==5||i==7;
 expression=poses[i];poseStart=now;expressionUntil=reelStart+23401;
 dir.lastMotion=now;
 if(i==4){takeFlight();expressionUntil=reelStart+23401;}
 else dir.route.finish();
 if(!i&&!cfg.eco&&!dir.pref.reduce&&!cfg.quiet)fx.offer(now,cfg.outfit,false);
 if(i==1){fx.winkStart=now+1190;fx.ready=now+9000;}
 if((i==2||i==3)&&!dir.pref.reduce&&!cfg.eco&&!cfg.quiet){
  fx.press.down(now-80,i==2?Head:Horn,i==2?383:572,i==2?344:130,false);
  fx.press.release(now);
 }
 if(i==5){dir.pageStart=0;dir.ready=now+920;}
}
void act(int cmd){
 now=GetTickCount64();GetLocalTime(&wall);
 if(cmd!=PIN_CLEAR)eraseUntil=0;
 if(cmd!=NOTE_ERASE)removeBy=0;
 if(cmd==STARGIFT_DEFAULT){
  if(!giftPreference(true,!giftDefault))note(L"没能保存启动造型，当前造型不受影响。");
  return;
 }
 const bool atelierCommand=cmd>=ATELIER_MODE&&cmd<=ATELIER_RETURN;
 bool keepArt=atelierCommand||cmd==SMALLER||cmd==LARGER||cmd==TOPMOST||cmd==SHOW;
 if(moonlight.on&&cmd!=(moonlight.gift.enabled?STARGIFT:MOONLIGHT)&&cmd!=SMALLER&&cmd!=LARGER&&cmd!=TOPMOST){
  moonlight.stop();
  // A direct swap shares the wide window. Do not present a classic
  // portrait and resize twice between these two related scenes.
  if(cmd!=STARGIFT&&cmd!=MOONLIGHT)draw();
 }
 if(artStage.active()&&!keepArt){artStage.stop();bubbleUntil=0;ShowWindow(tip,0);}
 if(cmd>=NAV&&cmd<=MEMORIES){room(cmd-NAV);return;}
 if(cmd!=HELLO_WAVE)fx.finishGreeting();
 if(cmd!=AUTHORED_REACH)fx.reachAt=0;
 if(reelStart&&cmd!=PLAY_REEL){endReel();draw();}
 if(dir.route.active&&cmd!=FLY&&cmd!=AUTHORED_FLIGHT&&cmd!=PLAY_REEL){dir.route.finish();draw();}
 if(cmd!=LOUNGE&&cmd!=SLUMBER&&(cmd==BOOK||cmd==DRINK||cmd==TEMP_IDLE||cmd==NAP||cmd==START||
    cmd==KNIT||cmd==SILVER||cmd==NIGHT||cmd==AUTO_LOOK))dir.lounge=false;
 switch(cmd){
 case STARGIFT:case MOONLIGHT:
  if(moonlight.on){
   if(moonlight.gift.enabled&&giftDefault&&!giftPreference(true,false))note(L"本次回到经典造型，未能保存启动设置。");
   moonlight.stop();draw();break;
  }
  if(hidden)showPet(true);
  if(cfg.eco||cfg.quiet||dir.pref.reduce||focus.phase||passThrough){note(L"请先关闭省电、安静、减弱动画和穿透，并结束专注。");break;}
  endReel();perch.clear();fx.reset();asleep=autoSleep=false;dir.lounge=false;dismiss();
  moonlight.enter(now,cmd==STARGIFT);dir.lastMotion=lastVisit=now;nextEvent=now+155000;draw();break;
 case ATELIER_MODE:
  if(artStage.active()){artStage.stop();bubbleUntil=0;ShowWindow(tip,0);draw();break;}
  if(hidden)showPet(true);
  if(cfg.eco||cfg.quiet||dir.pref.reduce||focus.phase||passThrough){note(L"请在空闲、非省电和非安静模式试试月光来信。");break;}
  endReel();perch.clear();fx.reset();asleep=autoSleep=false;dir.lounge=false;dismiss();
  if(stage!=Seated&&!makeFrame(Seated)){note(L"无法准备新美术窗口。");break;}
  if(!artStage.enter(frame,now)){note(L"新美术素材暂不可用，保留原版。");draw();break;}
  dir.lastMotion=lastVisit=now;nextEvent=now+155000;draw();break;
 case ATELIER_PAUSE:if(artStage.active()){artStage.player.togglePause(now,atelier::data::clip.spec);draw();}break;
 case ATELIER_REVERSE:if(artStage.active()){artStage.player.reverse(now,atelier::data::clip.spec);draw();}break;
 case ATELIER_REPLAY:if(artStage.active()){artStage.player.replay(now,atelier::data::clip.spec);draw();}break;
 case ATELIER_RETURN:if(artStage.active()){artStage.player.cancel(now,atelier::data::clip.spec);draw();}break;
 case LOOK_A:case LOOK_B:case LOOK_C:
 case TRY_IDLE:case TRY_READ:case TRY_CUP:case TRY_PEEK:
 case WEAR:
  if(cmd==WEAR){chooseOutfit(fitting);note(L"换好啦。现在是手动换装。");}
  else if(cmd<=LOOK_C)fitting=cmd-LOOK_A;
  else if(cmd-TRY_IDLE!=poseTab){poseTab=cmd-TRY_IDLE;clearGallery();}
  for(int i=LOOK_A;i<=TRY_PEEK;i++)InvalidateRect(item(i),nullptr,0);
  return;
 case NOTE_A:case NOTE_B:case NOTE_C:stashLeaf();chooseCard(cmd-NOTE_A);hintUntil=0;return;
 case NOTE_SHOW:case NOTE_SAVE:case NOTE_DONE:case NOTE_AGAIN:case NOTE_ERASE:leafAction(cmd);return;
 case HOME_GESTURES:room(6);return;
 case VIEW_AUTO:case VIEW_BODY:case VIEW_PEEK:case ROAM:case REDUCE:{
  if(cmd==ROAM){dir.pref.roam=!dir.pref.roam;dir.roamAt=now+120000;}
  else if(cmd==REDUCE){dir.pref.reduce=!dir.pref.reduce;prepared.clear();fx.reset();}
  else{
   dir.pref.view=cmd-VIEW_AUTO;dir.lounge=false;lastVisit=now;
   asleep=autoSleep=false;dismiss();
   if(focus.phase&&!focus.paused)note(L"本轮结束后，将按你选择的日常姿势显示。");
  }
  if(!appearanceIO(true))note(L"本次设置有效，未能保存到本机。");
  dir.lastMotion=now;draw();break;}
 case AUTHORED_REACH:
  if(hidden)showPet(true);
  if(cfg.outfit!=Moon||stage!=Seated||focus.phase||cfg.eco||cfg.quiet||dir.pref.reduce||passThrough){note(L"请在月白机能经典坐姿、闲暇模式试试伸手。");return;}
  asleep=autoSleep=false;dismiss();fx.reset();fx.reachAt=now;dir.lastMotion=lastVisit=now;nextEvent=now+155000;
  if(!authoredReach.load()){fx.reachAt=0;note(L"伸手素材暂不可用。");break;}
  draw();break;
 case HELLO_WAVE:
  if(hidden)showPet(true);
  if(stage!=Seated||focus.phase||cfg.eco||cfg.quiet||dir.pref.reduce||passThrough){
   note(L"请在经典坐姿、空闲且非省电／安静模式下试试挥手。");return;
  }
  asleep=autoSleep=false;dismiss();fx.waveHello(now,cfg.outfit);
  fx.press.cancel();fx.winkStart=0;dir.lastMotion=lastVisit=now;nextEvent=now+155000;
  draw();break;
 case PLAY_REEL:
  if(reelStart){endReel();draw();break;}
  if(hidden)showPet(true);
  dismiss();reelStart=now;reelScene=-1;doReel();draw();break;
 case AUTHORED_FLIGHT:case FLY:
  if(dir.route.active){dir.route.finish();dir.lastMotion=now;draw();break;}
  takeFlight(cmd==AUTHORED_FLIGHT);return;
 case LOUNGE:case SLUMBER:
  if(hidden)showPet(true);
  asleep=cmd==SLUMBER;dir.lounge=true;autoSleep=false;
  if(asleep)speak(L"借你的桌角睡一会儿。尾巴会收好的。",Sleep,3600);
  else{dir.ready=now+1900;speak(L"这颗星画在书页上。点一下书，我翻给你看。",Read,45000);dir.ready=now+1900;}
  break;
 case SILVER:case KNIT:chooseOutfit(cmd-SILVER);break;
 case NIGHT:chooseOutfit(Star);break;
 case AUTO_LOOK:if(book.automatic){book.automatic=0;needWrite=true;}else chooseOutfit(3);break;
 case FOLLOW:book.follow=!book.follow;fx.reset();needWrite=true;draw();break;
 case EASY_CLOCK:book.badge=!book.badge;needWrite=true;badge(true);break;
 case THROUGH:
  if(!passThrough&&!haveTray){haveTray=tray(0);if(!haveTray){note(L"托盘不可用，已保留鼠标交互。");break;}}
  passthrough(!passThrough);
  if(passThrough)tray(1,L"鼠标现在可以穿过小白。左键点托盘图标即可恢复。");
  break;
 case GOAL_SAVE:{
  int goal=readInt(GOAL_EDIT);
  if(goal<1||goal>1440)note(L"请输入 1 到 1440 的整数分钟。");
  else{book.goal=goal;saveNow();note(writeError?L"手帐仅本次有效。":L"每日目标已保存。");}break;}
 case SLOT_A:case SLOT_B:case SLOT_C:
  editSlot(cmd-SLOT_A);hintUntil=0;break;
 case PIN_SAVE:case PIN_CLEAR:{
  StarBook next=pins;StarCard& entry=next.slots[chosen];entry={};
  if(cmd==PIN_SAVE){
   readField(PIN_TITLE,entry.title);entry.minutes=readInt(PIN_MIN);
   if(!entry.minutes||!entry.valid()){note(L"请填写任务和 1 到 180 分钟的时长。");return;}
  }else{
   if(!pins.slots[chosen].minutes){note(L"这个位置还是空的。");return;}
   if(!eraseUntil||now>=eraseUntil){eraseUntil=now+4000;note(L"只删除所选星笺。请在 4 秒内再点一次删除。");return;}
  }
  eraseUntil=0;
  if(!pinsIO(next,true)){note(L"无法保存星笺，原记录未改变。");return;}
  pins=next;editSlot(chosen);note(cmd==PIN_SAVE?L"星笺已保存，随时可以接着学。":L"已删除这张星笺。");break;
 }
 case PIN_START:{
  if(focus.phase){note(L"已有计时，请先结束或继续当前一轮。");return;}
  W name[33];readField(PIN_TITLE,name);
  auto& entry=pins.slots[chosen];
  if(!entry.minutes||!identicalText(name,entry.title)||readInt(PIN_MIN)!=entry.minutes){note(L"请先保存当前星笺。");return;}
  startOne(entry.minutes,entry.title);dir.lounge=false;refreshClock();saveNow();
  W msg[98]{};set(msg,L"「");add(msg,entry.title);add(msg,L"」翻到这一页了。陪你学 ");num(msg,entry.minutes);add(msg,L" 分钟。");
  if(!hidden&&!passThrough)speak(msg,Read,4500);
  room(1);return;
 }
 case QUICK_GO:localAction(!focus.phase?L"开始专注":focus.paused?L"继续":L"暂停");return;
 case QUICK_PROGRESS:localAction(L"今日进度");return;
 case QUICK_COMMAND:localAction(L"帮助");return;
 case QUICK_DRINK:localAction(L"喝水打卡");return;
 case WATER:{
  if(!waterCheck()){note(L"刚刚已经记好这一杯了。");break;}
  speak(L"这一杯记好了。杯子放手边，待会儿就不会忘了。",Happy,4200);break;}
 case NAP:
  asleep=!asleep;autoSleep=false;
  if(asleep)speak(L"让我抱着星星眯一会儿。点我一下就能叫醒我。",Sleep,3900);
  else speak(L"嗯……我醒了。刚才梦里那道题还差最后一步。",Idle,4000);
  break;
 case DRINK:case BOOK:
  asleep=autoSleep=false;
  if(cmd==DRINK)speak(wall.hour>18||wall.hour<6?L"今晚喝低因的。你也歇一会儿吧。":L"拿铁正好不烫，一起休息一下？",Coffee,9800);
  else speak(L"我看到这页了。你也选一页，我们各读各的。",Read,24000);
  break;
 case TEMP_HAPPY:speak(L"耶，终于解出来了！",Happy);break;
 case TEMP_ANGRY:speak(L"说好只再看五分钟的呢？",Angry);break;
 case TEMP_IDLE:asleep=autoSleep=false;dismiss();draw();break;
 case START:{
  if(!focus.phase&&activePage==1&&IsWindowVisible(panel)&&!saveTime())break;
  asleep=autoSleep=false;
  if(!focus.phase)startOne(0,L"");else focus.toggle(now,cfg);
  refreshClock();saveNow();
  speak(focus.paused?L"先暂停。书签放在这里，随时都能接着来。":focus.phase==1?L"这一轮我陪你。先做手头的一件事。":L"休息时间继续，起来活动一下吧。",
     focus.paused?Idle:focus.phase==1?Read:Coffee,3200);break;}
 case STOP:stopOne();dismiss();draw();refreshClock();saveNow();break;
 case SMALLER:case LARGER:zoom(cfg.height+(cmd==LARGER?32:-32));break;
 case PERCH_WINDOW:
  if(perch.target){perch.clear();needWrite=true;}
  else if(tryPerch(perchMenuTarget?perchMenuTarget:GetForegroundWindow(),false)){fx.press.cancel();dir.lastMotion=now;draw();}
  else note(L"请先让一个非最大化窗口获得焦点，再把小白拖到它的上沿。");
  perchMenuTarget=nullptr;break;
 case RESET_POS:zoom(386);resetPet();movePet();showPet(true);needWrite=true;break;
 case SHOW:
  if(!hidden&&!haveTray){haveTray=tray(0);if(!haveTray){room(3);note(L"系统托盘暂时不可用，请稍后重试。");break;}}
  showPet(hidden);break;
 case EXITAPP:PostMessageW(pet,16,0,0);return;
 case TOPMOST:
  cfg.top=!cfg.top;movePet();
  SetWindowPos(panel,cfg.top?TOP:NOTOP,0,0,0,0,0x13);badge(true);
  needWrite=true;break;
 case QUIET:cfg.quiet=!cfg.quiet;fx.press.cancel();needWrite=true;break;
 case ECO:cfg.eco=!cfg.eco;prepared.clear();fx.press.cancel();needWrite=true;break;
 case AUTOSTART:{
  bool desired=!startupEnabled;
  if(desired&&IsWindowVisible(panel)&&MessageBoxW(panel,L"将把当前程序路径写入此 Windows 用户的启动项。请先把程序放在准备长期使用的文件夹。现在开启吗？",TITLE,0x24)!=6)break;
  if(!startup(desired))note(L"Windows 未能更改启动项，请检查系统权限。");
  startupEnabled=startup();break;}
 case SAVE_TIME:saveTime();break;
 case SEND:sendChat();break;
 case CLEAR:
  if(!busy){wipe(chatlog,sizeof(chatlog));wipe(&net,sizeof(net));logToEdit();note(L"本次会话和模型上下文已清空。");}
  break;
 case SAVE_MODEL:saveModel();break;
 case FORGET:
  if(!busy){
   wipe(cfg.sealedKey,sizeof(cfg.sealedKey));cfg.keySize=0;cfg.online=0;
   wipe(&net,sizeof(net));saveNow();populateModel();
   note(writeError?L"内存已清除，但本地文件更新失败。":L"密钥已清除，已切回本地对话。");
  }
  break;
 }
 syncPanel();setTimers();
}
void option(H menu,int id,S label,bool selected=false){
 AppendMenuW(menu,selected?8:0,id,label);
}
void divider(H menu){AppendMenuW(menu,0x800,0,nullptr);}
void popMenu(){
 H menu=CreatePopupMenu(),looks=CreatePopupMenu(),moves=CreatePopupMenu(),size=CreatePopupMenu();
 bool gift=moonlight.on&&moonlight.gift.enabled;
 option(menu,STARGIFT,gift?(giftDefault?L"回到经典（含下次启动）":L"回到经典造型"):L"掌心接星",gift);
 option(menu,MOONLIGHT,moonlight.on&&!gift?L"退出掌心星航":L"掌心星航",moonlight.on&&!gift);
 if(gift||giftDefault)option(menu,STARGIFT_DEFAULT,L"启动时使用「掌心接星」",giftDefault);
 divider(menu);
 option(menu,HOME,L"小白的房间");option(menu,CHAT,L"聊聊天");
 option(menu,CLOSET,L"月下衣橱…");option(menu,MEMORIES,L"我们的回忆…");
 option(menu,SCENES,L"动作与近景…");option(menu,FLY,dir.route.active?L"回到原位":perch.target?L"离窗环飞 · 再着陆":L"飞一圈");
 divider(menu);
 option(menu,START,!focus.phase?L"开始番茄钟":focus.paused?L"继续计时":L"暂停计时");
 if(focus.phase)option(menu,STOP,L"结束本轮");
 option(menu,TIMEPAGE,L"专注与提醒…");option(menu,STARMAP,L"星笺与常用任务…");option(menu,JOURNAL,L"七天学习手帐");option(menu,WATER,L"记一杯水");
 divider(menu);
 option(looks,SILVER,L"月白机能",!cfg.outfit);option(looks,KNIT,L"霜雪居家",cfg.outfit==Homewear);
 option(looks,NIGHT,L"星轨夜航",cfg.outfit==Star);divider(looks);option(looks,AUTO_LOOK,L"按早晚自动换装",book.automatic);
 AppendMenuW(menu,16,(Q)looks,L"换装");
 if(atelier::data::enabled){
  option(moves,ATELIER_MODE,artStage.active()?L"退出月光来信":L"月光来信",artStage.active());
  if(artStage.active()){
   option(moves,ATELIER_PAUSE,artStage.player.paused?L"继续来信":L"暂停来信");
   option(moves,ATELIER_REVERSE,L"反向播放");option(moves,ATELIER_REPLAY,L"重播来信");option(moves,ATELIER_RETURN,L"收回信封");
  }divider(moves);
 }
 option(moves,HELLO_WAVE,L"挥手问候");option(moves,AUTHORED_REACH,L"伸手邀约");option(moves,AUTHORED_FLIGHT,L"展翼环飞（实验）");option(moves,TEMP_IDLE,L"恢复日常");option(moves,TEMP_HAPPY,L"开心");option(moves,TEMP_ANGRY,L"生气");
 option(moves,BOOK,L"看书");option(moves,LOUNGE,L"趴着读星图");option(moves,SLUMBER,L"抱星入眠");option(moves,DRINK,L"喝咖啡");option(moves,NAP,asleep?L"叫醒":L"睡觉");
 divider(moves);option(moves,PLAY_REEL,reelStart?L"停止演示":L"演示全部动作");
 AppendMenuW(menu,16,(Q)moves,L"表情与动作");
 option(size,VIEW_AUTO,L"随大小切换",dir.pref.view==Smart);
 option(size,VIEW_BODY,L"经典坐姿",dir.pref.view==Classic);
 option(size,VIEW_PEEK,L"探头近景",dir.pref.view==CloseUp);divider(size);
 option(size,PERCH_WINDOW,perch.target?L"离开窗口上沿":L"坐到当前窗口上沿");
 option(size,LARGER,L"放大");option(size,SMALLER,L"缩小");option(size,RESET_POS,L"恢复大小和位置");
 AppendMenuW(menu,16,(Q)size,L"大小与位置");
 option(menu,TOPMOST,L"桌面置顶",cfg.top);option(menu,THROUGH,L"鼠标穿透",passThrough);option(menu,PREFS,L"设置…");
 option(menu,MODEL,L"配置对话模型…");
 divider(menu);option(menu,SHOW,hidden?L"显示小白":L"隐藏到托盘");option(menu,EXITAPP,L"退出小白");
 Pt p;GetCursorPos(&p);
 perchMenuTarget=GetForegroundWindow();
 H owner=IsWindowVisible(panel)?panel:pet;
 SetForegroundWindow(owner);
 int cmd=TrackPopupMenu(menu,0x102,p.x,p.y,0,owner,nullptr);
 PostMessageW(owner,0,0,0);DestroyMenu(menu);
 if(cmd)act(cmd);
 perchMenuTarget=nullptr;
}
void touch(Spot part){
 lastVisit=now;nextEvent=now+155000+(randomU()%150000);
 if(asleep||autoSleep||visibleState()==Sleep){
  dir.lounge=false;
  asleep=autoSleep=false;speak(L"醒啦。梦里那颗星星还挺软的。",Idle,3500);syncPanel();return;
 }
 repeats=part==lastSpot&&now-priorClick<2600?repeats+1:1;
 lastSpot=part;priorClick=now;if(part==Tail)flickStart=now;
 int sequence=clickCounts[part]++%120;
 Reply r=react(part,sequence,level(cfg.xp),repeats);
 bool reconcile=part==Head&&temper.get(now)==Grumpy;
 temper.change(repeats>=4||part==Horn?Grumpy:part==Head?Cozy:Curious,now,repeats>=4?35:95);
 if(activePage==0)updatePanel();
 if(reconcile&&repeats==1)r={Happy,L"好啦，角没事。轻轻摸一下就和好。"};
 // The wing leads a small shoulder response and a wink. Switching to
 // the V-sign drawing here would teleport the hand through the wing.
 if(part==Wing&&stage==Seated&&current==Idle&&fx.press.active(now)){
  if(!cfg.quiet&&!cfg.eco&&!dir.pref.reduce&&!passThrough&&!focus.phase&&
     !reelStart&&!pickup.dir&&!dragging&&!fx.snowing(now)&&
     fx.beginStretch(now,fx.press.x>=463,cfg.outfit)){
   fx.winkStart=0;fx.ready=now+StretchPose::duration;
   r.pose=Idle;
  }else if(fx.stretching(now)){r.pose=Idle;}
  else if(r.pose==Happy){fx.winkStart=now+136;fx.ready=now+1800;r.pose=Idle;}
 }
 if(repeats==4){gain(cfg,-1);needWrite=true;}
 else if(repeats==1&&part!=Horn&&now-lastXP>=12000){gain(cfg,1);lastXP=now;needWrite=true;}
 speak(r.text,r.pose,r.pose==Angry?3300:4750);setTimers();
}
void timedEvent(){
 if(!pending.mask||now<bubbleUntil||now<noticeUntil)return;
 int event=pending.take();
 switch(event){
  case 1:reminder(L"喝口水吧。喝完在右键菜单记一杯，下次从现在开始算。",Idle);break;
  case 2:reminder(L"坐了好一会儿啦。站起来走两步，我替你守着这一页。",Happy);break;
  case 3:reminder(L"到约好的睡觉时间了。保存一下进度，剩下的留给明天吧。",Sleep);break;
  case 4:reminder(L"起来接一杯水吧。刚好给肩膀和眼睛放个小假。",Happy);break;
 }
}
void tick(){
 prepared.collect();
 GetLocalTime(&wall);
 if(daily(cfg,today())){
  needWrite=true;keeps.importWeek(today());
  if(activePage==9&&IsWindowVisible(panel)){refreshNotes();EnableWindow(item(NOTE_DONE),!masked&&keeps.notes[leaf].ready(today()));}
  updatePanel();
 }
 if(book.automatic&&cfg.outfit!=wardrobeAt(wall.hour)){
  cfg.outfit=wardrobeAt(wall.hour);needWrite=true;draw();syncPanel();
 }
 LastInput input{sizeof(LastInput)};
 U previousIdle=quietMs;
 quietMs=GetLastInputInfo(&input)?U(now)-input.tick:0;
 // Input can arrive after the timer timestamp. Avoid unsigned underflow.
 if(quietMs>0x7fffffffu)quietMs=0;
 if(now>=bubbleUntil&&IsWindowVisible(tip))ShowWindow(tip,0);
 int credit=int(focus.span/60000);
 int state=focus.update(now,cfg);
 if(state){endReel();dir.lounge=false;}
 if(state==1){
  asleep=false;needWrite=true;
  int before=book.get(today()).minutes;book.credit(today(),credit);
  temper.change(Proud,now,480);
  keeps.importWeek(today());keepsError=!keepFile(keeps,true);
  if(!hidden&&!passThrough&&!cfg.quiet&&!dir.pref.reduce&&!cfg.eco){fx.light(now,true);dir.lastMotion=now;}
  W message[136]{};
  if(book.task[0]){set(message,L"「");add(message,book.task);add(message,L"」");}
  add(message,L"完成 ");num(message,credit);add(message,L" 分钟，好感 +8。");
  if(before<book.goal&&before+credit>=book.goal)add(message,L"今天的目标达成了！");
  add(message,L"休息 ");num(message,cfg.rest);add(message,L" 分钟，再决定下一步。");
  reminder(message,Happy);syncPanel();
 }else if(state==2){
  needWrite=true;book.task[0]=0;reminder(L"休息时间到。要继续的话，右键再开一轮吧。",Idle);syncPanel();
 }
 int ev=alerts.update(now,quietMs,today(),clockMins(),cfg);
 if(ev){if(ev==3)needWrite=true;pending.add(ev);}
 if(!state&&!reelStart&&!dir.route.active)timedEvent();
 if(!moonlight.on&&!artStage.active()&&quietMs>6*60000&&now-lastVisit>6*60000&&!focus.phase)autoSleep=true;
 else if(quietMs<6000&&autoSleep){
  autoSleep=false;
  if(!reelStart&&!dir.route.active&&previousIdle>300000&&!asleep&&!hidden&&!cfg.quiet&&!focus.phase&&now>=bubbleUntil)
   speak(L"欢迎回来。我才没有打瞌睡，只是在闭眼想事情。",Happy);
 }
 if(!moonlight.on&&!artStage.active()&&!reelStart&&!fx.reaching(now)&&!fx.greeting(now)&&!fx.stretching(now)&&!fx.living(now)&&!fx.stepping(now)&&!dir.route.active&&dir.pref.roam&&!dir.pref.reduce&&!cfg.quiet&&!asleep&&!autoSleep&&
    !hidden&&!pressed&&!passThrough&&!focus.phase&&!IsWindowVisible(panel)&&quietMs<55000&&now>=dir.roamAt&&
    now>=expressionUntil&&now>=bubbleUntil&&!pending.mask)takeFlight();
 if(!moonlight.on&&!artStage.active()&&!reelStart&&!fx.reaching(now)&&!fx.greeting(now)&&!fx.stretching(now)&&!fx.living(now)&&!fx.stepping(now)&&!dir.route.active&&now>=nextEvent&&now>=bubbleUntil&&now>=expressionUntil&&!focus.phase&&!hidden&&!asleep&&!autoSleep&&quietMs<100000&&!pressed&&!passThrough&&!IsWindowVisible(panel)&&!pending.mask){
  nextEvent=now+155000+randomU()%185000;
  // Alternate quiet activities and short greetings. A completed goal changes
  // her evening routine, but never starts a timer or modifies the journal.
  int hour=wall.hour;bool late=hour>=22||hour<6;
  int minutes=book.get(today()).minutes;
  bool finished=minutes>=book.goal;
  int choice;
  if(lastRoutine==Read)choice=1;
  else if(lastRoutine==Coffee||lastRoutine==Sleep)choice=2;
  else choice=0;
  if(!cfg.quiet&&keeps.firstDue(today())>=0&&remindedOn!=today()&&hour>=8&&hour<22){
   remindedOn=today();lastRoutine=Read;
   speak(L"回忆里有一页今天该翻了。想自己先回想一下吗？",Read,6800);
  }else if(choice==0){
   lastRoutine=Read;dir.lounge=cfg.outfit==Moon;
   expression=Read;poseStart=now;expressionUntil=now+21500;
   if(!cfg.quiet&&routineGreeting!=today()&&minutes>0){
    W lineText[100]{};set(lineText,L"今天已经一起专注了 ");num(lineText,minutes);
    add(lineText,finished?L" 分钟。目标达成，剩下的时间归你啦。":L" 分钟。我翻一页，等你慢慢来。");
    speak(lineText,Read,5500);expressionUntil=now+21500;routineGreeting=today();
   }
  }else if(choice==1){
   lastRoutine=late?Sleep:Coffee;expression=lastRoutine;poseStart=now;
   expressionUntil=now+(late?36000:10600);
  }else{
   lastRoutine=Idle;
   // An occasional quiet stretch uses the same one-shot choreography
   // as a wing tap, not another repeating timer. Never interrupt focus,
   // sleep, busy input, a different pose, or the existing cooldown.
   if(!cfg.quiet&&!cfg.eco&&!dir.pref.reduce&&stage==Seated&&current==Idle&&
      quietMs>=5000&&quietMs<45000&&randomU()%3==0&&
      fx.beginStretch(now,randomU()%2,cfg.outfit)){
    dir.lastMotion=now;draw();setTimers();
   }else if(!cfg.quiet&&temper.get(now)==Cozy){
    speak(L"刚才那样摸摸头，倒是很容易让龙打瞌睡呀。",Happy,4200);
   }else if(!cfg.quiet&&finished&&hour>=18){
    speak(L"今天那颗金星已经点亮了。合上书，跟我伸个懒腰吧。",Idle,4800);
   }else if(!cfg.quiet){
    Reply r=idleLine(hour,level(cfg.xp),cfg.doneToday,idleSequence++);speak(r.text,r.pose,6800);
   }
  }
 }
 badge(state!=0);
 if(focus.phase&&!focus.paused&&now-lastCheckpoint>=60000)needWrite=true;
 if(temper.until&&now>=temper.until){temper.until=0;if(activePage==0)updatePanel();}
 if(needWrite&&!pressed){saveNow();needTrayRefresh=true;}
 if(focus.phase||state||!haveTray||needTrayRefresh){
  haveTray=tray(haveTray?1:0);needTrayRefresh=false;
  if(!haveTray&&(passThrough||hidden)){passthrough(false);showPet(true);}
 }
 if(now>=hintUntil&&hintUntil){hintUntil=0;updatePanel();}
 if(activePage==1&&focus.phase&&IsWindowVisible(panel)){
  Rect r=box(36,129,156,57);InvalidateRect(panel,&r,0);
 }
 setTimers();
}
L PetProc(H h,U msg,Q wp,L lp){
 now=GetTickCount64();
 if(taskbarRestart&&msg==taskbarRestart){haveTray=tray(0);return 0;}
 switch(msg){
 case RESTORE_PET:passthrough(false);showPet(true);room(0);return 0;
 case MODEL_DONE:respondOnline();return 0;
 case CALLBACK_TRAY:
  if(lp==0x205||lp==0x7b)popMenu();
  else if(lp==0x202){if(passThrough){passthrough(false);showPet(true);syncPanel();}else if(hidden)showPet(true);else room(0);}
  return 0;
 case 0x113:if(wp==1){
   doReel();
   bool frozen=dir.pref.reduce&&!perch.target&&!dir.route.active&&!reelStart&&rendered&&
       current==visibleState()&&stage==dir.mode(now,cfg.height,cfg.outfit,current);
   if(!frozen)draw();
   setTimers();
  }else if(wp==2)tick();return 0;
 case 0x21:return 3;
 case 0x84:{
  int x=(short)lp-displayAt.x,y=(short)(lp>>16)-displayAt.y;
  if(hitAt(x,y))return 1;
  return -1;}
 case 0x201:{
  if(artStage.active()||moonlight.on){
   pressed=true;dragging=false;GetCursorPos(&dragPoint);grabX=dragPoint.x;grabY=dragPoint.y;
   dragOrigin=displayAt;SetCapture(h);fx.press.cancel();setTimers();return 0;
  }
  fx.reachAt=0;
  if(reelStart||dir.route.active){endReel();draw();syncPanel();setTimers();return 0;}
  int x=(short)lp-frame.pad,y=(short)(lp>>16)-frame.pad;
  bool palmTap=fx.greetingHit(now,x+frame.pad,y+frame.pad)&&hitAt(x+frame.pad,y+frame.pad);
  if(!palmTap){fx.greetPress=false;fx.finishGreeting();}
  downSpot=zone(stage,x*1000/frame.w,y*1000/frame.h,current);
  fx.finishStep();fx.finishLife();
  if(downSpot!=Wing)fx.finishStretch();
  pressed=true;dragging=false;GetCursorPos(&dragPoint);grabX=dragPoint.x;grabY=dragPoint.y;
  dragOrigin=displayAt;SetCapture(h);
  if(palmTap){
   fx.greetPress=true;fx.greetContact=now;fx.press.cancel();
   fx.flash(x+frame.pad,y+frame.pad,now);dir.lastMotion=now;
   setTimers();draw();return 0;
  }
  if(!dir.pref.reduce&&!cfg.eco&&!cfg.quiet&&!passThrough&&
      (stage==WindowSeat||stage==Seated)&&(current==Idle||current==Happy||current==Angry)){
   fx.petting.reset();fx.petting.begin=0;fx.hoverStart=fx.winkStart=fx.burstTime=0;
   fx.press.down(now,downSpot,x*1000/frame.w,y*1000/frame.h,current==Idle);
   dir.lastMotion=now;setTimers();draw();
  }
  return 0;}
 case 0x200:if(pressed){
  Pt p;GetCursorPos(&p);int dx=p.x-dragPoint.x,dy=p.y-dragPoint.y;
  int dead=big(4,scaled(4));
  if(!dragging&&(dx>dead||dx<-dead||dy>dead||dy<-dead)){
   dragging=true;fx.reachAt=0;perch.clear();fx.greetPress=false;fx.finishGreeting();fx.finishStretch();fx.finishStep();fx.finishLife();fx.dismissOffer();fx.press.cancel();dir.lastMotion=now;setTimers();
   bubbleUntil=0;ShowWindow(tip,0);badge(true);
  }
  if(dragging){fx.hold(p.x-grabX,p.y-grabY,frame.h);grabX=p.x;grabY=p.y;Pt desired{dragOrigin.x+dx,dragOrigin.y+dy};
   Rect area=workAt(desired.x+frame.pitch/2,desired.y+frame.totalH()/2);
   Pt place=rebase(desired,area,frame.pitch,frame.totalH(),homeWidth(),homeHeight());
   cfg.x=place.x;cfg.y=place.y;movePet();}
 }else if(!hidden&&!cfg.eco&&!dir.pref.reduce&&book.follow&&!passThrough&&
           !reelStart&&current==Idle&&(stage==Seated||stage==WindowSeat)){
  // The first real hover message requests the interactive cadence. Avoid
  // rendering a full frame for every high-rate mouse message.
  fx.trackingUntil=now+270;
  setTimers();
  int cadence=frame.h>=700?30:15;
  if(now-fx.lastStep>=Q(cadence))draw();
 }return 0;
 case 0x202:if(pressed){
  if(moonlight.on){
   bool moved=dragging;pressed=dragging=false;ReleaseCapture();dir.lastMotion=lastVisit=now;fx.press.cancel();
   if(moved){needWrite=true;moonlight.launch=0;moonlight.gift.motion.cancel(now);if(fx.captured)fx.drop(now);clampPet();badge(true);}
   else moonlight.tap({(short)lp,(short)(lp>>16)},frame.h,now);
   draw();setTimers();return 0;
  }
  if(artStage.active()){
   bool moved=dragging;pressed=dragging=false;ReleaseCapture();dir.lastMotion=lastVisit=now;fx.press.cancel();
   if(moved){needWrite=true;if(fx.captured)fx.drop(now);clampPet();draw();badge(true);}
   else{
    int x=(short)lp,y=(short)(lp>>16);
    bool accepted=artStage.click(frame,x,y,hitAt(x,y),now);
    if(accepted){
     copyto(line,L"给你。今天辛苦啦。",98);bubbleUntil=now+3800;
     draw();moveBubble();
    }else draw();
   }
   setTimers();return 0;
  }
  bool moved=dragging;
  bool waveTap=fx.greetPress;fx.greetPress=false;
  bool soothed=fx.press.release(now);
  pressed=dragging=false;ReleaseCapture();
  dir.lastMotion=now;setTimers();
  if(waveTap&&!moved){dir.lastMotion=lastVisit=now;draw();return 0;}
  if(moved){
   if(fx.captured)fx.drop(now);
   needWrite=true;clampPet();
   if(!focus.phase&&!cfg.eco&&!dir.pref.reduce)tryPerch(GetForegroundWindow(),true);
   draw();badge(true);
  }
  else{
   int x=(short)lp-frame.pad,y=(short)(lp>>16)-frame.pad;
   int u=x*1000/frame.w,v=y*1000/frame.h;
   if(stage==Seated&&cfg.outfit==Moon&&current==Idle&&!focus.phase&&!cfg.eco&&!cfg.quiet&&!dir.pref.reduce&&!passThrough&&!pickup.dir&&
      u>=265&&u<=470&&v>=798&&v<=990&&fx.press.active(now)&&fx.press.elapsed(now)<300&&hitAt(x+frame.pad,y+frame.pad)&&fx.beginStep(now)){
    fx.press.cancel();fx.winkStart=0;fx.ready=now+StepBeat::duration;
    nextEvent=now+155000;lastVisit=now;draw();setTimers();return 0;
   }
   if(fx.press.active(now)&&fx.onHand()&&stage==Seated&&current==Idle&&!focus.phase){
    if(!fx.snowing(now))fx.offer(now,cfg.outfit,false);
    fx.letGo(now);
    fx.press.cancel();dir.lastMotion=lastVisit=now;nextEvent=now+155000;
    draw();setTimers();return 0;
   }
   if(soothed){
    // A caress has no speech bubble, click counter, or repeat penalty.
    temper.change(Cozy,now,160);lastVisit=now;fx.ready=now+1250;fx.hoverStart=0;
    nextEvent=now+155000;flickStart=now;
    if(stage==Seated&&cfg.outfit==Moon&&current==Idle&&!focus.phase&&!cfg.eco&&!cfg.quiet&&!dir.pref.reduce&&!passThrough&&
       !fx.snowing(now)&&!fx.greeting(now)&&!fx.stretching(now)&&fx.beginLife(now))fx.ready=now+LifeBeat::duration;
    draw();setTimers();
    if(activePage==0)updatePanel();
    return 0;
   }
   if(!fx.press.active(now)&&downSpot!=Horn&&!cfg.eco&&!dir.pref.reduce)fx.flash(x+frame.pad,y+frame.pad,now);
   if(stage==Daybed&&current==Read&&x<frame.w/3&&y>frame.h*2/3){
    dir.page(now);dir.lastMotion=now;setTimers();draw();
   }else touch(downSpot);
  }
 }return 0;
 case 0x1f:case 0x215:
  // ReleaseCapture may synchronously post WM_CAPTURECHANGED after a normal up.
  if(pressed){
   if(dragging)needWrite=true;
   if(moonlight.gift.enabled)moonlight.gift.motion.cancel(now);
   pressed=dragging=false;fx.greetPress=false;fx.finishGreeting();fx.finishStretch();fx.finishStep();fx.finishLife();fx.dismissOffer();fx.press.cancel();fx.drop(now);
   if(msg==0x1f)ReleaseCapture();
   dir.lastMotion=now;setTimers();draw();badge(true);
  }
  return 0;
 case 0x218:
  if(wp==4&&focus.phase&&!focus.paused){focus.toggle(now,cfg);refreshClock();saveNow();}
  return 1;
 case 0x205:popMenu();return 0;
 case 0x20a:if(!pressed)act((short)(wp>>16)>0?LARGER:SMALLER);return 0;
 case 0x7e:if(bits){endReel();zoom(cfg.height);}return 0;
 case 0x11:saveNow();return 1;
 case 0x16:if(wp)saveNow();return 0;
 case 0x10:saveNow();KillTimer(h,1);KillTimer(h,2);tray(2);DestroyWindow(h);return 0;
 case 0x02:PostQuitMessage(0);return 0;
 }
 return DefWindowProcW(h,msg,wp,lp);
}
bool registerClass(S name,Proc callback,S cursor){
 WinClass wc{};wc.proc=callback;wc.inst=instance;wc.icon=icon;
 wc.cursor=LoadCursorW(nullptr,cursor);wc.name=name;
 return RegisterClassW(&wc)!=0;
}
void fail(S message){MessageBoxW(nullptr,message,TITLE,0x10);ExitProcess(1);}
extern "C" void start(){
 H singleton=CreateMutexW(nullptr,0,L"Local\\BaiDesktop_4");
 if(singleton&&GetLastError()==183){
  H existing=FindWindowW(CLASS_PET,nullptr);
  if(existing)PostMessageW(existing,RESTORE_PET,0,0);
  ExitProcess(0);
 }
 instance=GetModuleHandleW(nullptr);
 CoInitializeEx(nullptr,2);
 U common[]={8,0x4000};InitCommonControlsEx(common);
 GdiInit g{1};if(GdiplusStartup(&gdipToken,&g,nullptr))fail(L"Windows 图形服务未能启动。");
 Rect area=workAt(1,1);
 dpi=limit(small((int)GetDpiForSystem(),(area.b-area.t-64)*96/PH),72,240);
 icon=LoadIconW(instance,ID(1));
 if(!icon)icon=LoadIconW(nullptr,ID(32512));
 if(!registerClass(CLASS_PET,PetProc,ID(32649))||!registerClass(CLASS_TIP,TipProc,ID(32649))||
    !registerClass(CLASS_BADGE,BadgeProc,ID(32649))||!registerClass(CLASS_PANEL,PanelProc,ID(32512)))fail(L"Windows 窗口初始化失败。");
 badgeFont=font(19,650,L"Segoe UI");baseFont=font(14,400);boldFont=font(15,600);titleFont=font(21,650);timerFont=font(36,600,L"Segoe UI");
 whiteBrush=CreateSolidBrush(white);softBrush=CreateSolidBrush(mist);
 now=GetTickCount64();seed=(U)now;idleSequence=randomU()%15;GetLocalTime(&wall);
 firstTime=!loadSettings();keepsDamaged=!keepFile(keeps,false);keeps.importWeek(today());pinsDamaged=!pinsIO(pins,false);appearanceIO(false);dir.roamAt=now+250000;if(daily(cfg,today()))needWrite=true;
 if(book.automatic)cfg.outfit=wardrobeAt(wall.hour);
 if(badProfile)MessageBoxW(nullptr,L"旧存档格式不完整。已进入临时模式，原文件不会被覆盖。",TITLE,0x30);
 alerts.reset(now,cfg);nextBlink=now+2100;nextEvent=now+172000;lastVisit=now;
 taskbarRestart=RegisterWindowMessageW(L"TaskbarCreated");
 if(!makeFrame())fail(L"没有足够空间创建透明窗口。");
 if(firstTime||cfg.x==-50000)resetPet();else clampPet();displayAt={cfg.x,cfg.y};
 U extra=cfg.top?8:0;
 pet=CreateWindowExW(EX_LAYER|EX_TOOL|EX_NOACT|extra,CLASS_PET,TITLE,STYLE_POP,cfg.x,cfg.y,frame.pitch,frame.totalH(),nullptr,nullptr,instance,nullptr);
 if(!pet)fail(L"无法创建透明桌宠窗口。");
 badgeWindow=CreateWindowExW(EX_TOOL|EX_NOACT|extra,CLASS_BADGE,L"",STYLE_POP,0,0,100,50,pet,nullptr,instance,nullptr);
 tip=CreateWindowExW(EX_TOOL|EX_NOACT|extra,CLASS_TIP,L"",STYLE_POP,0,0,100,80,pet,nullptr,instance,nullptr);
 Rect r=box(0,0,PW,PH);U style=0x02c80000;
 AdjustWindowRectEx(&r,style,0,extra);
 panel=CreateWindowExW(extra,CLASS_PANEL,TITLE,style,0,0,r.r-r.l,r.b-r.t,nullptr,nullptr,instance,nullptr);
 if(!tip||!panel||!badgeWindow)fail(L"无法创建设置面板。");
 makeWidgets();populateTime();populateModel();
 appendChat(L"小白",cfg.online?L"今天想聊点什么？":L"我叫小白。现在是本地模式，试试说「陪我复习」或「来杯咖啡」。");
 if((!giftPreference(false)||giftDefault)&&!cfg.eco&&!cfg.quiet&&!dir.pref.reduce&&!focus.phase&&!passThrough)
  moonlight.enter(now,true);
 if(!paintPet())fail(L"立绘读取或透明绘制失败，请重新解压完整程序。");
 haveTray=tray(0);ShowWindow(pet,4);badge(true);setTimers();SetTimer(pet,2,1000,nullptr);
 if(!cfg.quiet){
  W welcome[112]{};
  if(book.nickname[0]){set(welcome,book.nickname);add(welcome,L"，");}
  add(welcome,focus.phase?L"上次的倒计时已暂停。准备好了，点一下继续。":
    firstTime&&moonlight.on?L"等我把星星递给你，轻点一下。也可以摸摸我的头。":
    firstTime?L"嗨，我是小白。试试按住我膝上的手，再松开。拖动可以换位置，滚轮调大小。":greeting(wall.hour,level(cfg.xp)));
  speak(welcome,Idle,6500);
 }
 Msg msg{};
 while(GetMessageW(&msg,nullptr,0,0)>0){
  if(msg.id==0x100&&IsWindowVisible(panel)){
   if(msg.wp==27){closeRoom();continue;}
   if(msg.wp==13&&msg.hwnd==item(INPUT_EDIT)){act(SEND);continue;}
   if(msg.wp==9&&IsDialogMessageW(panel,&msg))continue;
  }
  TranslateMessage(&msg);DispatchMessageW(&msg);
 }
 if(panel)DestroyWindow(panel);
 releasePreview();roomPortrait.clear();freeFrame();
 H objects[]={badgeFont,baseFont,boldFont,titleFont,timerFont,softBrush,whiteBrush};for(H obj:objects)if(obj)DeleteObject(obj);
 GdiplusShutdown(gdipToken);CoUninitialize();
 if(singleton)CloseHandle(singleton);
 ExitProcess(0);
}
#if defined(_MSC_VER) || defined(__MINGW32__)
extern "C" int __stdcall WinMain(H,H,char*,int){start();return 0;}
#endif
