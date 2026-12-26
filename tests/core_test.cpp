// Run with a Linux C++17 compiler, -fshort-wchar and --gc-sections.
#include <cstdio>
#include <initializer_list>
#include <cstdlib>
#include <cassert>
#include "../src/win.h"
#include "../src/core.h"
#include "../src/journal.h"
#include "../src/json.h"
#include "../src/network.h"
#include "../src/motion.h"
#include "../src/performance.h"
int checks=0;
#define TEST(cond) do{++checks;if(!(cond)){std::fprintf(stderr,"Fail at %d: %s\n",__LINE__,#cond);std::abort();}}while(0)
// Only the transport is simulated. Tests send nothing externally.
static U mockStatus;
static bool mockRedirect, mockSent, readOnce;
static W outgoing[20000];
extern "C" int WinHttpSetOption(H,U option,H value,U n){mockRedirect=option==88&&n==4&&*(U*)value==0;return 1;}
extern "C" int WideCharToMultiByte(U page,U,S text,int n,char* out,int max,const char*,int*){
 TEST(page==65001&&n>0&&max>=n);copyto(outgoing,text,count(outgoing));out[0]='-';return 1;
}
extern "C" int WinHttpSendRequest(H,S header,U,H,U n,U expected,Q){
 TEST(mockRedirect);TEST(has(header,L"Authorization: Bearer fake-test-value\r\n"));TEST(n==expected&&n>0);mockSent=true;return 1;
}
extern "C" int WinHttpReceiveResponse(H,H){return 1;}
extern "C" int WinHttpQueryHeaders(H,U flag,S,H data,U*,U*){TEST(flag==0x20000013);*(U*)data=mockStatus;return 1;}
extern "C" int WinHttpReadData(H,H buf,U,U* nr){*(char*)buf='Z';*nr=readOnce?0:1;readOnce=true;return 1;}
extern "C" int MultiByteToWideChar(U,U,const char*,int,W* out,int n){
 copyto(out,L"{\"created\":123,\"choices\":[{\"message\":{\"role\":\"assistant\",\"content\":\"\\u4f60好！\"}}]}",n);return len(out);
}
int main(){
 for(int sign : {-1,1}){
  OrbitGesture o{};int dx[]={95,68,0,-68,-95,-68,0,68,95},dy[]={0,68,95,68,0,-68,-95,-68,0};
  for(int i=0;i<9;i++)TEST(o.sample(2000+i*104,dx[i],sign*dy[i],386,true)==(i==8));
  for(int i=0;i<9;i++)TEST(!o.sample(3500+i*90,dx[i],sign*dy[i],386,true));
  for(int i=0;i<9;i++)TEST(!o.sample(15000+i*90,dx[i],sign*dy[i],386,i!=5));
  for(int i=0;i<20;i++)TEST(!o.sample(19000+i*90,i%2?100:-100,20,386,true));
 }
 Contact h{};
 h.down(1000,Head,304,218,true);
 TEST(h.active(1000)&&h.sample(1000).dip>0&&!h.sample(1000).eyes);
 TEST(h.sample(1460).eyes==256&&h.sample(1460).tilt<0);
 TEST(h.release(1460)&&!h.release(1461));
 TEST(h.sample(1460).eyes==256&&!h.sample(1810).eyes&&!h.active(2320));
 h.down(3000,Head,311,380,true);TEST(!h.release(3012));
 TEST(!h.sample(3290).eyes&&h.sample(3106).dip==1024);
 h.down(4200,Horn,200,150,false);int turn=h.sample(4310).tilt;
 h.down(4200,Horn,560,120,false);TEST(turn>0&&turn==-h.sample(4310).tilt);
 h.down(5100,Tail,905,400,false);TEST(h.sample(5203).tail>900);
 TEST(!h.release(5210)&&h.sample(5330).tail<0&&!h.sample(6090).tail);
 h.down(6100,Wing,81,378,false);TEST(h.sample(6210).wing>0&&h.sample(6210).side<0);
 h.cancel();TEST(!h.active(6240)&&!h.sample(6240).wing&&!h.release(6240));
 // Equal elapsed time gives an identical spring state under denser polling.
 ResponseMotion slow{},fast{};slow.lastStep=fast.lastStep=1000;
 slow.hold(29,42,386);fast.hold(29,42,386);
 for(int n=1;n<=8;n++)slow.step(1000+n*32,0,0,386,false,false);
 for(int n=1;n<=256;n++)fast.step(1000+n,0,0,386,false,false);
 TEST(slow.swing==fast.swing&&slow.liftY==fast.liftY&&slow.swing<0&&slow.liftY<0);
 TEST(slow.speed==fast.speed&&slow.speedY==fast.speedY);
 Config c;defaults(c);
 TEST(valid(c)&&!c.online&&c.focus==25&&c.rest==5);
 Config bad=c;bad.keySize=4100;TEST(!valid(bad));bad=c;bad.height=-5;TEST(!valid(bad));
 TEST(daily(c,20261220));TEST(!daily(c,20261220));TEST(c.visits==1&&c.xp==3);
 Focus f{};Q now=12832462000ULL;
 f.toggle(now,c);TEST(f.phase==1&&f.remain(now)==1500000);
 f.toggle(now+31000,c);TEST(f.paused&&f.remain(now+80000)==1469000);
 TEST(!f.update(now+9000000,c));f.toggle(now+9000000,c);
 TEST(f.remain(now+9000100)==1468900);TEST(!f.update(f.due-1,c));
 TEST(f.update(f.due,c)==1);TEST(f.phase==2&&c.total==1&&c.doneToday==1&&c.xp==11);
 TEST(!f.update(f.due-1000,c));TEST(f.update(f.due,c)==2);TEST(!f.phase);
 f.toggle(now,c);f.stop();TEST(!f.update(now+3000000,c)&&c.total==1);
 TEST(daily(c,20261221)&&c.visits==2&&!c.doneToday&&c.total==1);
 TEST(level(14)==0&&level(15)==1&&level(40)==2&&level(90)==3&&level(180)==4);
 gain(c,-99);TEST(!c.xp);gain(c,200000);TEST(c.xp==99999);
 Reminders r{};r.reset(now,c);TEST(!r.update(now+1234000,0,20261221,80,c));
 TEST(r.update(now+45*60000,0,20261221,130,c)==2);
 TEST(r.update(now+50*60000,0,20261221,135,c)==1);
 TEST(!r.update(now+91*60000,180001,20261221,136,c));
 TEST(!r.update(now+92*60000,0,20261221,137,c));
 TEST(r.update(now+93*60000,0,20261221,1390,c)==3);
 TEST(!r.update(now+93*60000+5000,0,20261221,1391,c));
 TEST(r.update(now+10000000,0,20261222,400,c)==4);
 c.bedOn=c.standOn=c.drinkOn=0;TEST(!r.update(now+90000000,0,20261222,1390,c));
 TEST(spot(305,90,Idle)==Horn&&spot(514,68,Idle)==Horn);
 TEST(spot(435,135,Idle)==Head&&spot(455,202,Happy)==Head);
 TEST(spot(938,603,Read)==Tail&&spot(815,720,Sleep)==Tail);
 TEST(spot(120,367,Coffee)==Wing&&spot(436,486,Idle)==Body);
 TEST(react(Horn,1,2,1).pose==Angry&&react(Head,1,2,1).pose==Happy);
 TEST(react(Head,0,2,4).pose==Angry&&react(Tail,2,3,1).pose==Coffee);
 TEST(localTalk(L"我想复习模电",11,0,0).pose==Read&&localTalk(L"晚安",23,4,3).pose==Sleep);
 TEST(localTalk(L"来杯咖啡",14,2,8).pose==Coffee&&localTalk(L"可爱",11,3,4).pose==Happy);
 Url u{};
 TEST(parseUrl(L"https://api.example.org/v1/",u)&&u.tls&&u.port==443&&same(u.path,L"/v1/chat/completions"));
 TEST(parseUrl(L"http://127.0.0.1:11434/v1",u)&&!u.tls&&u.port==11434&&same(u.host,L"127.0.0.1"));
 TEST(parseUrl(L"http://localhost:8000/v1/chat/completions",u)&&same(u.path,L"/v1/chat/completions"));
 TEST(parseUrl(L"https://service.test",u)&&same(u.path,L"/v1/chat/completions"));
 for(S invalid: (S[8]){L"http://external.test",L"ftp://localhost",L"https://u:p@example.com",L"https://x:99999",L"https://x:4bad",L"https://x/#a",L"https://x/?key=y",L"https://host\r\nxyz"})TEST(!parseUrl(invalid,u));
 TEST(!validKey(L"abc\r\nx")&&validKey(L"x-test-123"));
 W output[100];
 Json a{L"{\"a\":[{\"content\":\"wrong\"},false],\"choices\":[{\"index\":0,\"message\":{\"role\":\"assistant\",\"content\":\"\\u5c0f\\u767d，\\\"好\\\"\\n呀！\"}}]}"};
 TEST(a.content(output,count(output))&&same(output,L"小白，\"好\"\n呀！"));
 for(S s:(S[5]){L"{",L"[]",L"{\"choices\":[]}",L"{\"choices\":[{\"message\":{\"content\":null}}]}",L"{\"choices\":[{\"message\":{\"content\":\"\\u90\"}}"}){Json t{s};TEST(!t.content(output,count(output)));}
 Writer writer{output,count(output),0,false};writer.quote(L"你好\"\\\n");TEST(!writer.overflow&&same(output,L"\"你好\\\"\\\\\\n\""));
 W tiny[3];Writer clipped{tiny,3,0,false};clipped.quote(L"abcd");TEST(clipped.overflow&&!tiny[2]);
 set(net.key,L"fake-test-value");set(net.question,L"讲个\"笑话\"");set(net.model,L"unit-test");
 mockStatus=200;
 TEST(!callAPI(net,(H)1,(H)2,(H)3)&&mockSent&&same(net.answer,L"你好！"));
 TEST(has(outgoing,L"\"model\":\"unit-test\"")&&has(outgoing,L"讲个\\\"笑话\\\"")&&!has(outgoing,net.key));
 for(auto& prompt:{L"好累",L"龙角",L"考试"}){
  readOnce=false;set(net.question,prompt);TEST(!callAPI(net,(H)1,(H)2,(H)3));
  TEST(has(outgoing,prompt)&&!has(outgoing,net.key));
 }
 TEST(has(outgoing,L"计算")&&has(outgoing,L"卡在"));
 for(int i=0;i<4;i++){net.question[0]=L'A'+i;rememberReply();}
 TEST(net.turns==3&&net.history[0].user[0]=='B'&&net.history[2].user[0]=='D');
 mockStatus=401;TEST(has(callAPI(net,(H)1,(H)2,(H)3),L"密钥"));
 mockStatus=302;TEST(has(callAPI(net,(H)1,(H)2,(H)3),L"重定向"));
 TEST(!same(greeting(2,0),greeting(12,0)));
 TEST(idleLine(23,4,1,0).pose==Sleep);
 TEST(idleLine(15,0,2,0).pose==Happy);
 TEST(idleLine(21,3,0,4).pose==Happy);
 TEST(!same(idleLine(11,0,0,1).text,idleLine(14,0,0,1).text));
 // A literal v1-prefix test guards against changes to the legacy binary layout.
 static_assert(sizeof(ProfileV2)==sizeof(Config)+sizeof(Journal));
 TEST(__builtin_offsetof(Config,sealedKey)==1384);
 static ProfileV2 disk{};
 Config old{};defaults(old);old.xp=96;old.visits=13;old.outfit=Homewear;old.focus=52;old.keySize=1;old.sealedKey[0]=93;
 disk.base=old;
 Journal j{};Config restored{};Focus timer{};
 TEST(decode(disk,3432,restored,j,timer));
 TEST(restored.visits==13&&restored.xp==96&&restored.outfit==1&&restored.keySize==1&&restored.sealedKey[0]==93);
 TEST(j.good()&&j.goal==100&&!timer.phase&&j.get(20261220).minutes==0);
 TEST(!decode(disk,3431,restored,j,timer)&&!decode(disk,sizeof(disk)+1,restored,j,timer));
 j.init();restored=old;restored.outfit=Star;set(j.task,L"物理 · 磁场");set(j.nickname,L"阿星");
 timer.start(now,restored);encode(disk,restored,j,timer,now+39000);
 TEST(disk.base.outfit==Moon&&disk.extra.night&&valid(disk.base));
 TEST(decode(disk,sizeof(disk),restored,j,timer));
 TEST(timer.phase==1&&timer.paused&&timer.remain(now+99999999)==52*60000-39000&&restored.outfit==Star);
 TEST(same(j.task,L"物理 · 磁场")&&same(j.nickname,L"阿星"));
 timer.toggle(now+10000000,restored);TEST(!timer.paused);
 TEST(timer.update(now+10000000+52*60000-39000,restored)==1);
 TEST(timer.span==300000&&timer.phase==2);
 encode(disk,restored,j,timer,timer.due-98765);TEST(decode(disk,sizeof(disk),restored,j,timer));
 TEST(timer.phase==2&&timer.paused&&timer.remain(0)==98765);
 timer.stop();encode(disk,restored,j,timer,now);TEST(!disk.extra.task[0]&&!disk.extra.ms);
 disk.extra.goal=-3;TEST(!decode(disk,sizeof(disk),restored,j,timer));
 TEST(wardrobeAt(5)==Homewear&&wardrobeAt(6)==Homewear&&wardrobeAt(7)==Moon&&wardrobeAt(17)==Moon);
 TEST(wardrobeAt(18)==Star&&wardrobeAt(21)==Star&&wardrobeAt(22)==Homewear);
 TEST(resourceBase(0)==101&&resourceBase(1)==107&&resourceBase(2)==114);
 TEST(yesterday(20270101)==20261231&&yesterday(20260301)==20260228);
 TEST(yesterday(20240301)==20240229&&yesterday(21000301)==21000228&&yesterday(20000301)==20000229);
 j.init();Entry hst[7];
 j.credit(20261230,25);j.credit(20261230,50);j.credit(20270101,30);
 TEST(week(j,20270102,hst)==105&&hst[3].rounds==2&&hst[3].minutes==75&&hst[6].minutes==0);
 for(int i=1;i<9;i++)j.credit(20270101+i,10);
 TEST(week(j,20270109,hst)==70&&hst[0].date==20270103&&hst[6].minutes==10);
 TEST(j.get(20261230).rounds==0);
 Pending p{};p.add(1);p.add(3);p.add(2);TEST(p.take()==3&&p.take()==4&&!p.take());
 p.add(4);p.filter(restored);TEST(p.take()==4);p.add(4);restored.standOn=0;p.filter(restored);TEST(p.take()==1);
 Request cmd=parseAction(L"专注 25 分钟 大学物理");
 TEST(cmd.id==StartOne&&cmd.arg==25&&same(cmd.label,L"大学物理"));
 TEST(parseAction(L"开始专注").id==StartOne&&parseAction(L"专注 180").arg==180);
 TEST(parseAction(L"/专注 1 分钟").arg==1&&parseAction(L"专注 0").id==Invalid&&parseAction(L"专注 181").id==Invalid);
 TEST(parseAction(L"请告诉我专注的秘诀").id==ChatOnly&&parseAction(L"解释一下今天的进度").id==ChatOnly);
 TEST(parseAction(L"换上星轨夜航").arg==Star&&parseAction(L"自动换装").arg==3&&parseAction(L"换装 居家").arg==Homewear);
 TEST(parseAction(L"/称呼 小林").id==Rename&&parseAction(L"/称呼 清除").label[0]==0);
 TEST(parseAction(L"/称呼 1234567890123").id==Invalid&&parseAction(L"/未知").id==Invalid);
 TEST(parseAction(L"暂停").id==Hold&&parseAction(L"继续").id==Proceed&&parseAction(L"结束本轮").id==Discard);
 TEST(parseAction(L"进度").id==Check&&parseAction(L"记一杯水").id==CountWater&&parseAction(L"帮助").id==Guide);
 ResponseMotion fx{};
 fx.step(100,0,0,386,true,true);fx.step(1170,0,0,386,true,true);
 TEST(fx.wink(1310)==256&&fx.wink(1610)==0);
 fx.step(2600,0,0,386,true,true);TEST(fx.wink(2700)==0);
 fx.step(3100,300,-230,386,true,false);TEST(fx.lookX>0&&fx.lookY<0);
 fx.step(4000,900,300,386,true,false);TEST(!fx.lookX&&!fx.lookY);
 fx.hold(90);fx.step(4060,0,0,386,false,false);TEST(fx.swing<0);fx.drop();
 for(int t0=4090;t0<5990;t0+=24)fx.step(t0,0,0,386,false,false);
 TEST(fx.swing==0);
 ResponseMotion glance{};glance.step(4000,1200,60,386,true,false);
 TEST(!glance.lookX);glance.step(7350,1200,60,386,true,false);TEST(glance.lookX>0);
 glance.step(8300,0,0,386,false,false);TEST(!glance.awayAt&&!glance.lookX);
 Frame frame{};frame.setup(6000);TEST(frame.pitch<832&&frame.h==960);frame.setup(386);TEST(frame.w==273&&frame.pad>=8);
 TEST(frame.eyelid(434*frame.w/1055,331*frame.h/1491)==256);
 TEST(frame.eyelid(529*frame.w/1055,288*frame.h/1491)==256);
 TEST(frame.eyelid(522*frame.w/1055,372*frame.h/1491)==0);
 for(int h: (int[4]){130,386,580,960}){
  frame.setup(h);int n=frame.w*frame.h;
  U* body=new U[n];U* eyes=new U[n];U* closed=new U[n];U* screen=new U[frame.pitch*frame.totalH()];
  for(int j=0;j<n;j++){body[j]=0xffeeddcc;eyes[j]=0xffcc8844;}
  for(int j=0;j<n;j++)closed[j]=eyes[j];
  for(int s=0;s<3;s++)for(auto state:{Read,Coffee,Idle}){
   int cx=436*frame.w/1055,cy=(state==Read?353:331)*frame.h/1491;
   U open=body[cy*frame.w+cx];
   TEST(frame.closeAt(open,eyes,cx*256,cy*256,256,state,s)!=open);
   TEST(frame.closeAt(open,eyes,cx*256,cy*256,0,state,s)==open);
   TEST(frame.closeAt(open,eyes,10,10,256,state,s)==open);
  }
  for(int i=0;i<36;i++){
   fx.swing=i%2?-1024:1024;fx.lookX=(i%3-1)*1024;fx.lookY=-850;
   fx.flash(i%2?1:frame.pitch-1,i%3?1:frame.totalH()-1,4000+i*103-i*15);
   frame.draw(screen,body,closed,Pose(i%6),4000+i*103,(i%3)*128,i*56%850,820-i*20,&fx);
   TEST(!screen[0]&&!screen[frame.pitch*frame.totalH()-1]);
  }
  delete[] body;delete[] eyes;delete[] closed;delete[] screen;
 }
 Direction director{};director.pref.reset();TEST(director.pref.valid());
 TEST(director.mode(100,260,Moon,Idle)==WindowSeat);
 TEST(director.mode(100,261,Star,Idle)==Seated);
 TEST(director.mode(100,268,Moon,Sleep)==Daybed);
 TEST(director.delay(true,false,Idle,10)==0);
 TEST(zone(WindowSeat,545,155,Idle)==Horn&&zone(WindowSeat,860,200,Idle)==Tail);
 TEST(zone(WindowSeat,460,406,Idle)==Head&&zone(WindowSeat,105,500,Idle)==Wing);
 for(auto bounds:{Rect{-1920,0,0,1040},Rect{0,0,640,480},Rect{1920,-400,3600,820}}){
  for(int w:{190,355,440}){
   bool good=true;int low=1024,high=0;
   for(int x:{bounds.l,bounds.r-w,(bounds.l+bounds.r-w)/2}){
    Pt origin{x,bounds.b-w};
    Route r{};r.launch(90,bounds);int prev=0;const int facing=r.at(90,origin,w,w).mirror;
    for(int t=0;t<=lapTime;t+=4){
     auto p=r.at(90+t,origin,w,w);
     if(p.mirror!=facing||std::abs(p.stroke-prev)>30||p.stroke<0||p.stroke>1024)good=false;
     prev=p.stroke;low=small(low,p.stroke);high=big(high,p.stroke);
     if(p.origin.x<bounds.l||p.origin.x+w>bounds.r||p.origin.y<bounds.t||p.origin.y+w>bounds.b)good=false;
     if((!t||t==lapTime)&&(p.origin.x!=origin.x||p.origin.y!=origin.y))good=false;
    }
    auto loc=rebase(origin,bounds,w,w,214,276);
    auto back=rebase(loc,bounds,214,276,w,w);
    if(std::abs(back.x-origin.x)>1||std::abs(back.y-origin.y)>1)good=false;
   }
   TEST(good&&low==0&&high==1024);
  }
 }
 printf("PASS  %d checks: timers, reminders, growth, click zones, dialogue, JSON, simulated model exchange, compositing and clipping.\n",checks);
}
