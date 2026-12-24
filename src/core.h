#pragma once
// All strings are UTF-16. Values read from the local settings file are checked on load.
template<class T> T small(T a,T b){return a<b?a:b;}
template<class T> T big(T a,T b){return a>b?a:b;}
template<class T> T limit(T x,T a,T b){return small(big(x,a),b);}
template<class T,int N> constexpr int count(T(&)[N]){return N;}
int len(S s){int n=0;while(s&&s[n])++n;return n;}
W lower(W c){return c>=L'A'&&c<=L'Z'?c+32:c;}
bool identicalText(S a,S b){while(*a && *a==*b)++a,++b;return *a==*b;}
bool same(S a,S b){while(*a && lower(*a)==lower(*b))++a,++b;return lower(*a)==lower(*b);}
bool starts(S a,S b){while(*b){if(lower(*a++)!=lower(*b++)) return false;}return true;}
bool has(S s,S part){for(;*s;s++) if(starts(s,part))return true;return false;}
bool ends(S s,S part){int n=len(s)-len(part);return n>=0&&same(s+n,part);}
void copyto(W* d,S s,int size){int n=0;while(s && *s && n+1<size)d[n++]=*s++;if(n&&d[n-1]>=0xd800&&d[n-1]<=0xdbff)--n; d[n]=0;}
template<int N> void set(W(&d)[N],S s){copyto(d,s,N);}
template<int N> void add(W(&d)[N],S s){int n=len(d);copyto(d+n,s,N-n);}
template<int N> void num(W(&d)[N],int x,int width=1){
 W tmp[24];int n=23;tmp[23]=0;
 do{tmp[--n]=L'0'+x%10;x/=10;}while(x||(23-n<width&&n>0));add(d,tmp+n);
}
void trim(W* t){int i=0,j=0;while(t[i]&&t[i]<=32)i++;while(t[i])t[j++]=t[i++];while(j&&t[j-1]<=32)j--;t[j]=0;}
int number(S a){int x=0;if(!*a)return -1;for(;*a;a++){if(*a<48||*a>57||x>99999)return -1;x=x*10+*a-48;}return x;}
bool validKey(S key){for(;*key;++key)if(*key<33||*key>126)return false;return true;}
struct Url{bool tls;Word port;W host[256],path[768];};
bool parseUrl(S s,Url& u){
 u.tls=starts(s,L"https://");if(!u.tls&&!starts(s,L"http://"))return false;
 s+=u.tls?8:7;u.port=u.tls?443:80;
 int n=0;
 while(*s&&*s!=L'/'&&*s!=L':'){
  W c=lower(*s++);if(n>=254||!((c>=L'a'&&c<=L'z')||(c>=48&&c<=57)||c==L'.'||c==L'-'))return false;
  u.host[n++]=c;
 }
 u.host[n]=0;
 if(n==0||(!u.tls&&!same(u.host,L"localhost")&&!same(u.host,L"127.0.0.1")))return false;
 if(*s==L':'){
  ++s;int p=0;while(*s>=48&&*s<=57){p=p*10+*s++-48;if(p>65535)return false;}if(!p)return false;u.port=(Word)p;
 }
 if(*s&&*s!='/')return false;
 for(S p=s;*p;p++) if(*p<=32||*p>=127||*p=='\\'||*p=='?'||*p=='#'||*p=='@')return false;
 if(len(s)>700)return false;
 set(u.path,s);n=len(u.path);while(n>0&&u.path[n-1]=='/')u.path[--n]=0;
 if(!n)set(u.path,L"/v1");
 if(!ends(u.path,L"/chat/completions"))add(u.path,L"/chat/completions");
 return true;
}
enum Pose {Idle,Read,Coffee,Sleep,Happy,Angry};
enum Spot {Body,Head,Horn,Tail,Wing};
Spot spot(int x,int y,Pose pose){
 // Normalized coordinates (0..1000). Transparent pixels are rejected by the window first.
 if(pose==Sleep){
  if(y<190 && ((x>=190&&x<=355)||(x>=432&&x<=606)))return Horn;
  if(y<370&&x>148&&x<685)return Head;
 }else{
  if((x>=246&&x<=344&&y<175)||(x>=470&&x<=572&&y<125))return Horn;
  if(y<288&&x>210&&x<752)return Head;
 }
 if((x>817&&y>=461&&y<785)||(x>=666&&y>=667&&y<802))return Tail;
 if(y>220&&y<450&&(x<241||x>783))return Wing;
 return Body;
}
struct Config{
 U magic,version;
 int x,y,height,top,eco,quiet,outfit,focus,rest,water,stand,bedtime,drinkOn,standOn,bedOn;
 int xp,total,visits,day,doneToday,waterToday,bedDay,online;
 W url[512],model[128];
 U keySize;B sealedKey[2048];
};
void defaults(Config& c){
 c={};c.magic=0x49414253;c.version=1;c.x=c.y=-50000;c.height=386;c.top=1;
 c.focus=25;c.rest=5;c.water=50;c.stand=45;c.bedtime=23*60+10;
 c.drinkOn=c.standOn=c.bedOn=1;
 set(c.url,L"https://api.openai.com/v1");set(c.model,L"");
}
bool valid(const Config& c){
 return c.magic==0x49414253&&c.version==1&&c.height>=140&&c.height<=850&&
 c.x>=-100000&&c.y>=-100000&&c.x<=100000&&c.y<=100000&&
 (c.outfit==0||c.outfit==1)&&c.focus>=1&&c.focus<=180&&c.rest>=1&&c.rest<=60&&
 c.water>=1&&c.water<=240&&c.stand>=1&&c.stand<=240&&c.bedtime>=0&&c.bedtime<1440&&
 c.xp>=0&&c.xp<=99999&&c.visits>=0&&c.visits<=99999&&c.total>=0&&c.total<=99999&&
 c.doneToday>=0&&c.doneToday<=99999&&c.waterToday>=0&&c.waterToday<=99999&&
 c.url[count(c.url)-1]==0&&c.model[count(c.model)-1]==0&&c.keySize<=sizeof(c.sealedKey);
}
void gain(Config& c,int n){c.xp=limit(c.xp+n,0,99999);}
bool daily(Config& c,int date){
 if(c.day==date)return false;
 c.day=date;c.visits=small(99999,c.visits+1);
 c.doneToday=0;c.waterToday=0;gain(c,3);return true;
}
int level(int xp){return xp>=180?4:xp>=90?3:xp>=40?2:xp>=15?1:0;}
S bond(int xp){static S names[]={L"初次见面",L"书桌邻居",L"默契搭档",L"心照不宣",L"珍藏的伙伴"};return names[level(xp)];}
int nextLevel(int xp){static int goals[]={15,40,90,180,180};return goals[level(xp)];}
struct Focus {
 // 0 ready, 1 focus, 2 break. Millisecond deadlines are independent of the animation timer.
 int phase;bool paused;Q due,left,span;
 Q remain(Q now)const{return !phase?0:paused?left:(now<due?due-now:0);}
 void start(Q now,const Config& c){phase=1;paused=false;span=60000ULL*c.focus;due=now+span;}
 void toggle(Q now,const Config& c){
  if(!phase){start(now,c);return;}
  if(paused){due=now+left;paused=false;}else{left=remain(now);paused=true;}
 }
 void stop(){phase=0;paused=false;due=left=span=0;}
 int update(Q now,Config& c){
  if(!phase||paused||now<due)return 0;
  if(phase==1){phase=2;span=60000ULL*c.rest;due=now+span;gain(c,8);c.total=small(99999,c.total+1);c.doneToday=small(99999,c.doneToday+1);return 1;}
  stop();return 2;
 }
};
struct Reminders{
 Q drink,stand;
 void reset(Q now,const Config& c){drink=now+c.water*60000ULL;stand=now+c.stand*60000ULL;}
 int update(Q now,U idle,int date,int minute,Config& c){
  if(idle>=180000){stand=now+c.stand*60000ULL;return 0;}
  if(c.bedOn&&minute>=c.bedtime&&minute<c.bedtime+20&&date!=c.bedDay){c.bedDay=date;return 3;}
  int event=0;
  if(c.drinkOn&&now>=drink){drink=now+c.water*60000ULL;event|=1;}
  if(c.standOn&&now>=stand){stand=now+c.stand*60000ULL;event|=2;}
  return event==3?4:event;
 }
};
S greeting(int hour,int rank){
 if(hour<6)return L"这么晚还醒着？把明天第一件事写下来，剩下的让枕头想。";
 if(hour<11)return rank>1?L"早。昨天夹好的那页，还等着你翻呢。":L"早呀。窗边的位置归我，今天第一件事归你选。";
 if(hour<14)return L"午饭吃过了吗？我把书签夹好了，休息一下也不怕忘。";
 if(hour<18)return L"下午好。要是有点走神，就先挑一道能下笔的题吧。";
 if(hour<21)return L"晚上好。想聊一会儿，还是让我陪你看书？";
 if(hour<23)return L"到晚自习时间啦。你负责下笔，我负责看表。";
 return L"夜深了。别再开一整章啦，给今天写个小结吧。";
}
struct Reply {Pose pose; S text;};
Reply react(Spot part,int seq,int rank,int repeat){
 if(repeat>=4)return {Angry,L"同一个地方戳四次了！你在给我测按键寿命吗？"};
 if(part==Horn){
  static S line[]={L"嘘，角尖很敏感的。你刚才是不是故意的？",L"这是龙角，不是天线。收不到隔壁的无线网。",L"左边那道纹路是天生的，别拿尺子量啦。"};
  return {Angry,line[seq%3]};
 }
 if(part==Tail){
  static S line[]={L"尾巴借你当书签？那我岂不是一整天都走不了。",L"抓空了吧？我的尾巴可比鼠标快。",L"别揪，鳞片刚理顺。作为赔礼，陪我喝点东西吧。"};
  return {seq%3==2?Coffee:Happy,line[seq%3]};
 }
 if(part==Head){
  static S line[]={L"嗯……再往左一点。好啦，今天的摸头费就免了。",L"你也辛苦啦。低一下头，换我拍拍你。",L"呆毛是自己翘起来的，摁下去也没用呀。"};
  return {Happy,rank>=2&&seq%4==3?L"每次你一伸手，我就知道是你。":line[seq%3]};
 }
 if(part==Wing)return {Happy,seq%2?L"翅膀有点痒。你想搭顺风龙吗？":L"翅膀扇一下，刚好给咖啡降降温。"};
 static S line[]={L"我叫小白。右键能找到我的衣柜、番茄钟和聊天。",L"你那边的事情忙完了吗？给我讲讲。",L"我的书翻到一半了，要一起看吗？",L"窗边的位置留给你，我挪过去一点。"};
 return {seq%4==2?Read:Idle,line[seq%4]};
}
Reply localTalk(S s,int hour,int rank,int seq){
 if(has(s,L"晚安")||has(s,L"睡觉")||has(s,L"睡了"))return {Sleep,L"晚安。明天再见时，我还会记得咱们攒的好感。"};
 if(has(s,L"咖啡")||has(s,L"拿铁"))return {Coffee,hour>=19||hour<5?L"这么晚，我这杯换成了热牛奶。你要不要也换一杯？":L"我喜欢拿铁，奶泡上最好能画条龙。你呢？"};
 if(has(s,L"累")||has(s,L"难受")||has(s,L"烦")||has(s,L"难过")||has(s,L"焦虑")||has(s,L"压力"))
 return {Idle,seq%2?L"先把肩膀松一松。想说的话可以慢慢说，今天不用急着得出结论。":L"我把书合上了。今天哪一刻让你最累？"};
 if(has(s,L"卡住")||has(s,L"不会做")||has(s,L"没思路"))return {Read,seq%2?L"把答案遮起来。你能说出题目让你求什么吗？只写那一个量，我替你守住下一步。":L"我夹书签，你画草图。把已知的条件标上去，缺什么，一眼就能看出来。"};
 if(has(s,L"做完了")||has(s,L"写完了")||has(s,L"终于会了"))return {Happy,seq%2?L"我就知道你会绕过去的。把最难的那一步讲给我听听？":L"我翻页啦。等会儿把答案盖住再做一次，看看还能不能一口气写出来。"};
 if(has(s,L"英语")||has(s,L"单词"))return {Read,seq%2?L"把中文释义遮住，看看你能不能用这个词造句。我把书签压在这里。":L"先圈出一句最难读的长句，把主语和谓语找出来。别急着每个词都查。"};
 if(has(s,L"不想学")||has(s,L"拖延")||has(s,L"没动力"))return {Read,L"要不要和我约五分钟？发「专注 5 分钟 写第一步」，先把纸和笔拿出来就好。"};
 if(has(s,L"考试")||has(s,L"物理")||has(s,L"模电")||has(s,L"复习")||has(s,L"学习")||has(s,L"番茄"))
 return {Read,seq%2?L"试试先做一道题，卡住的那一步再翻书。右键可以开一轮专注，我陪你。":L"先不看答案，写下第一条能用的公式。剩下的慢慢接上。"};
 if(has(s,L"喜欢")||has(s,L"爱你")||has(s,L"抱抱")||has(s,L"可爱")||has(s,L"漂亮"))return {Happy,rank?L"嗯，听到了。看我尾巴摇了几下就知道我有多开心。":L"突然夸我……等一下，我得先管住自己的尾巴。"};
 if(has(s,L"笨")||has(s,L"傻龙")||has(s,L"生气"))return {Angry,L"哼。我决定生气三秒钟。三、二……算啦。"};
 if(has(s,L"是谁")||has(s,L"名字")||has(s,L"介绍"))return {Happy,L"我叫小白，喜欢收集书签和观察人类。我的角不能接收无线网，真的。"};
 if(has(s,L"你好")||has(s,L"早")||has(s,L"晚上")||has(s,L"在吗")||has(s,L"hi")||has(s,L"hello"))return {Idle,greeting(hour,rank)};
 if(has(s,L"喝水")||has(s,L"口渴"))return {Coffee,L"碰个杯！喝完可以在陪伴页记一杯水。"};
 if(has(s,L"衣服")||has(s,L"换装"))return {Happy,L"短靴、毛绒拖鞋，还是深蓝星纱？发「换上星轨夜航」试试，我把月亮别在了领口。"};
 if(has(s,L"笑话")){
  static S jokes[]={L"一条龙去应聘，简历上只写了四个字，一条龙服务。",L"我把咖啡放在书旁边，希望它也能提提神。结果只有书角醒了，卷起来了。",L"我问电阻为什么不爱出门。它说，外面阻力太大。"};
  return {Happy,jokes[seq%3]};
 }
 static S more[]={L"这句我还接不太上。离线时可以跟我说晚安、聊复习，或者点一杯咖啡。",L"我正在用本地台词。想聊得更具体，可以在「模型」里接上你的对话服务。",L"那我们先给这件事留个书签吧。今天还有什么想做完的小事？"};
 return {Idle,more[seq%3]};
}

Reply idleLine(int hour,int rank,int done,int choice){
 static S late[]={L"我把书签夹好了。关灯前，别忘了保存今天的进度。",L"有几颗星星还亮着。咱们不用陪它们熬到天亮。",L"睡前最后一件事，我投整理桌面一票。"};
 static S day[]={L"我刚发现，阳光穿过翅膀，落在书上是淡紫色的。",L"今天的第一件小事，你打算从哪儿开始？",L"新的一页。留两行空白，等有趣的想法自己找上门。"};
 static S pm[]={L"一杯拿铁和一本好书。要是书里没有习题就更好了。",L"我猜，你卡住的那一步，写到纸上就会清楚一点。",L"给眼睛放个小假吧。看看远处的树，我替你守桌子。"};
 static S night[]={L"灯光刚刚好。你写你的，我看我的。",L"我的尾巴悄悄动了一下。好吧，是想找你聊天了。",L"把今天最难的一步圈起来，明天从这里接着走。"};
 if(hour<6||hour>=23)return {Sleep,late[choice%3]};
 if(rank>=3&&choice%5==4)return {Happy,L"我给你留了最喜欢的那枚书签。上面有一小片白色的鳞。"};
 if(done>=2&&choice%3==0)return {Happy,L"今天已经完成好几轮啦。我把每一轮都记在小本子上了。"};
 if(hour<12)return {Idle,day[choice%3]};
 if(hour<18)return {choice%3==0?Coffee:Idle,pm[choice%3]};
 return {choice%3==0?Read:Idle,night[choice%3]};
}
