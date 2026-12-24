#pragma once
// The chat transport never reads this file. Dates are local calendar dates,
// not 24-hour intervals, so a late-night review still counts after midnight.
inline bool validDate(int d){
 if(d<16010101||d>99991231)return false;
 int m=d/100%100,day=d%100;
 return m>=1&&m<=12&&day>=1&&day<=yesterday((m==12?(d/10000+1)*100+1:d/100+1)*100+1)%100;
}
inline int dayAfter(int d){
 if(d>=99991231)return 99991231;
 if(validDate(d+1))return d+1;
 return (d/100%100==12?(d/10000+1)*100+1:d/100+1)*100+1;
}
inline int later(int day,int n){while(n-->0)day=dayAfter(day);return day;}
inline bool shortLine(S s){
 if(!s||!*s||len(s)>48)return false;
 for(int i=0;s[i];i++){
  U c=s[i];if(c<32||(c>=0xdc00&&c<=0xdfff))return false;
  if(c>=0xd800&&c<=0xdbff){++i;if(s[i]<0xdc00||s[i]>0xdfff)return false;}
 }
 return true;
}
struct Keepsake {
 int date,due,step;W text[49];
 bool valid()const{
  if(text[48])return false;
  if(!text[0])return !date&&!due&&!step;
  return shortLine(text)&&validDate(date)&&U(step)<=3&&
    (step==3?!due:validDate(due)&&due>=date);
 }
 bool ready(int day)const{return due>0&&due<=day;}
 void create(int day,S s){*this={};date=day;due=dayAfter(day);set(text,s);}
 bool review(int day,bool again){
  if(!text[0]||day<date)return false;
  if(again){step=0;due=dayAfter(day);return true;}
  if(!ready(day))return false;
  ++step;due=step==3?0:later(day,step==1?3:7);return true;
 }
};
struct Keepsakes {
 U magic;int reviews;Keepsake notes[3];Entry month[30];
 bool valid()const{
  if(magic!=0x34494142||U(reviews)>999999)return false;
  for(auto& n:notes)if(!n.valid())return false;
  for(int i=0;i<30;++i){
   auto& e=month[i];
   if(!e.date){if(e.minutes||e.rounds)return false;continue;}
   if(!validDate(e.date)||U(e.minutes)>14400||U(e.rounds)>14400)return false;
   for(int j=0;j<i;++j)if(month[j].date==e.date)return false;
  }
  return true;
 }
 int firstDue(int day)const{
  int a=-1;for(int i=0;i<3;i++)if(notes[i].ready(day)&&(a<0||notes[i].due<notes[a].due))a=i;
  return a;
 }
 int read(int day)const{for(auto& d:month)if(d.date==day)return d.minutes;return 0;}
 void merge(Entry e,int day){
  int oldest=0,cut=day;for(int i=1;i<30;i++)cut=yesterday(cut);
  if(!validDate(e.date)||!e.minutes||e.date<cut||e.date>day)return;
  for(int i=0;i<30;i++){
   if(month[i].date==e.date){month[i]=e;return;}
   if(month[i].date<month[oldest].date)oldest=i;
  }
  month[oldest]=e;
 }
 void importWeek(int day){
  int cut=day;for(int i=1;i<30;++i)cut=yesterday(cut);
  for(auto& e:month)if(e.date&&e.date<cut)e={};
  for(auto& e:book.days)merge(e,day);
 }
};
static_assert(sizeof(Keepsakes)==704);
Keepsakes keeps{0x34494142};
int leaf,remindedOn;Q removeBy;bool keepsDamaged,keepsError;
bool keepFile(Keepsakes& value,bool writing){
 if(!storageReady||keepsDamaged)return false;
 static W name[1100],temp[1100];
 set(name,homePath);add(name,L"\\keepsakes.dat");
 if(!writing){
  H f=CreateFileW(name,0x80000000,1,nullptr,3,0,nullptr);
  if(f==INVALID)return GetLastError()==2;
  Keepsakes next{};U n=0;L bytes=0;
  bool ok=GetFileSizeEx(f,&bytes)&&bytes==sizeof(next)&&ReadFile(f,&next,sizeof(next),&n,nullptr)&&n==sizeof(next)&&next.valid();
  CloseHandle(f);if(ok)value=next;return ok;
 }
 if(!value.valid())return false;
 set(temp,homePath);add(temp,L"\\keepsakes.tmp");
 H f=CreateFileW(temp,0x40000000,0,nullptr,2,0x80,nullptr);
 if(f==INVALID)return false;
 U n=0;bool ok=WriteFile(f,&value,sizeof(value),&n,nullptr)&&n==sizeof(value);
 CloseHandle(f);
 if(!ok||!MoveFileExW(temp,name,9)){DeleteFileW(temp);return false;}
 return true;
}
bool commitKeeps(Keepsakes& next){
 keepsError=!keepFile(next,true);if(keepsError)return false;
 keeps=next;return true;
}
inline void leafStatus(const Keepsake& k,W (&s)[128],int day){
 *s=0;
 if(!*k.text){set(s,L"空白  ·  记一件想留到明天的事");return;}
 if(k.step==3){set(s,L"三次回顾已完成  ·  可以留作纪念");return;}
 num(s,k.step);add(s,L" / 3    ");
 if(k.ready(day))add(s,L"今天可以回顾了");
 else{add(s,L"下次回顾  ");num(s,k.due/100%100);add(s,L" 月 ");num(s,k.due%100);add(s,L" 日");}
}
enum Feeling {Calm,Curious,Cozy,Grumpy,Proud};
struct Temper {
 Feeling feeling;Q until,strokeTime;
 Feeling get(Q t)const{return t<until?feeling:Calm;}
 void change(Feeling m,Q t,int seconds){feeling=m;until=t+seconds*1000ULL;}
 S status(Q t)const{
  if(asleep||autoSleep)return L"睡梦中";
  if(focus.phase)return focus.paused?L"等你回来":focus.phase==1?L"在陪读":L"课间休息";
  switch(get(t)){
   case Curious:return L"有点好奇";case Cozy:return L"很安心";
   case Grumpy:return L"有点闹别扭";case Proud:return L"替你骄傲";
   default:return L"悠闲";
  }
 }
} temper;
