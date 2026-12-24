#pragma once
// The initial 3432 bytes stay readable by Bai 1.0. The extension holds only
// local preferences, a seven-day rolling record and a paused session checkpoint.
static_assert(sizeof(Config)==3432);
enum Look { Moon, Homewear, Star };
inline int resourceBase(int style){return style==Star?114:101+style*6;}
inline int wardrobeAt(int hour){return hour>=22||hour<7?Homewear:hour>=18?Star:Moon;}
inline S lookName(int style){return style==Star?L"星轨夜航":style==Homewear?L"霜雪居家":L"月白机能";}
struct Entry {int date,minutes,rounds;};
struct Journal {
 U magic;
 int night,automatic,follow,badge,goal;
 Entry days[7];
 int phase,ms,span;
 W task[33];
 W nickname[13];
 void init(){
  *this={};magic=0x32494142;follow=1;badge=1;goal=100;
 }
 bool good()const{
  if(magic!=0x32494142||U(night)>1||U(automatic)>1||U(follow)>1||U(badge)>1||goal<1||goal>1440)return false;
  if(task[32]||nickname[12]||U(phase)>2)return false;
  if(phase&&(ms<1||span<1||ms>span||span>10800000))return false;
  for(auto& v:days)if(v.date<0||v.date>99991231||U(v.minutes)>14400||U(v.rounds)>14400)return false;
  return true;
 }
 Entry get(int date)const{
  for(auto& v:days)if(v.date==date)return v;
  return {date,0,0};
 }
 void credit(int date,int minutes){
  int slot=0;
  for(int i=0;i<7;i++){
   if(days[i].date==date){slot=i;break;}
   if(days[i].date<days[slot].date)slot=i;
  }
  auto& v=days[slot];if(v.date!=date)v={date,0,0};
  v.minutes=small(14400,v.minutes+limit(minutes,1,180));
  v.rounds=small(14400,v.rounds+1);
 }
 void snapshot(const Focus& f,Q now){
  phase=f.phase;span=(int)f.span;
  ms=phase?big(1,(int)f.remain(now)):0;
  if(!phase){span=0;task[0]=0;}
 }
 void resumeInto(Focus& f)const{
  f.stop();
  if(phase&&good()){f.phase=phase;f.paused=true;f.left=ms;f.span=span;}
 }
};
struct ProfileV2 {Config base;Journal extra;};
void encode(ProfileV2& disk,const Config& c,const Journal& j,const Focus& f,Q at){
 disk.base=c;disk.extra=j;disk.extra.snapshot(f,at);
 disk.extra.night=c.outfit==Star;
 if(disk.extra.night)disk.base.outfit=Moon;
}
bool decode(const ProfileV2& disk,U bytes,Config& c,Journal& j,Focus& f){
 if((bytes!=sizeof(Config)&&bytes!=sizeof(ProfileV2))||!valid(disk.base))return false;
 c=disk.base;j.init();f.stop();
 if(bytes==sizeof(ProfileV2)){
  if(!disk.extra.good())return false;
  j=disk.extra;if(j.night)c.outfit=Star;j.resumeInto(f);
 }
 return true;
}
int yesterday(int v){
 int year=v/10000,month=(v/100)%100,day=v%100;
 if(day>1)return v-1;
 if(month<=1){year--;month=12;}else month--;
 int m[]={0,31,28,31,30,31,30,31,31,30,31,30,31};
 if(month==2&&year%4==0&&(year%100!=0||year%400==0))m[2]++;
 return year*10000+month*100+m[limit(month,1,12)];
}
int week(const Journal& j,int todayDate,Entry (&history)[7]){
 int total=0;for(int i=6;i>=0;i--){history[i]=j.get(todayDate);total+=history[i].minutes;todayDate=yesterday(todayDate);}
 return total;
}
struct Pending {
 unsigned mask;
 void add(int e){if(e==3)mask|=4;else if(e==4)mask|=3;else if(e==1||e==2)mask|=e;}
 int take(){
  if(mask&4){mask&=~4u;return 3;}
  int v=mask&3;mask=0;return v==3?4:v;
 }
 void filter(const Config& c){mask&=(c.drinkOn?1:0)|(c.standOn?2:0)|(c.bedOn?4:0);}
};
enum Intent { ChatOnly, StartOne, Hold, Proceed, Discard, Check, CountWater, Change, Guide, Rename, Invalid };
struct Request {Intent id;int arg;W label[33];};
// Only explicit user input reaches this parser. Model responses cannot run commands.
Request parseAction(S input){
 Request r{};S s=input;bool slash=(*s=='/');if(slash)++s;
 if(same(s,L"帮助")||same(s,L"指令")||same(s,L"?"))return {Guide};
 if(same(s,L"暂停")||same(s,L"暂停专注")||same(s,L"暂停计时"))return {Hold};
 if(same(s,L"继续")||same(s,L"继续计时")||same(s,L"继续专注"))return {Proceed};
 if(same(s,L"结束本轮")||same(s,L"结束专注"))return {Discard};
 if(same(s,L"进度")||same(s,L"今日进度")||same(s,L"今天学了多久"))return {Check};
 if(same(s,L"记一杯水")||same(s,L"喝水打卡")||same(s,L"我喝水了"))return {CountWater};
 if(same(s,L"自动换装"))return {Change,3};
 if(starts(s,L"换上")||starts(s,L"换装")){
  s+=2;while(*s==' ')s++;
  if(same(s,L"自动"))return {Change,3};
  for(int i=0;i<3;i++)if(same(s,lookName(i)))return {Change,i};
  if(same(s,L"星轨")||same(s,L"星空"))return {Change,Star};
  if(same(s,L"居家")||same(s,L"软绒居家"))return {Change,Homewear};
  if(same(s,L"月白"))return {Change,Moon};
  return {slash?Invalid:ChatOnly};
 }
 if(slash&&starts(s,L"称呼")){
  s+=2;while(*s==' ')s++;
  if(len(s)>12||!s[0])return {Invalid};
  r.id=Rename;if(!same(s,L"清除"))set(r.label,s);
  return r;
 }
 if(starts(s,L"开始专注"))s+=4;
 else if(starts(s,L"专注"))s+=2;
 else return {slash?Invalid:ChatOnly};
 while(*s==' ')++s;
 if(!*s)return {StartOne,0};
 if(*s<'0'||*s>'9')return {slash?Invalid:ChatOnly};
 int minutes=0;
 while(*s>='0'&&*s<='9'){minutes=10*minutes+*s++-'0';if(minutes>180)return {Invalid};}
 if(!minutes)return {Invalid};
 while(*s==' ')s++;
 if(starts(s,L"分钟"))s+=2;
 else if(starts(s,L"分"))s++;
 else if(*s&&s[-1]!=' ')return {Invalid};
 while(*s==' ')s++;
 if(len(s)>32)return {Invalid};
 r.id=StartOne;r.arg=minutes;set(r.label,s);return r;
}
