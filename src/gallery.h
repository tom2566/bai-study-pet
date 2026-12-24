#pragma once
// Only three small thumbnails survive while the gallery is open.
Thumbnail gallery[3],roomPortrait;int fitting,poseTab;bool masked;
// A card edit survives navigation, but is never written without "记住".
// Only retain trimmed changes. Emptying the editor discards the draft,
// leaving the saved card untouched until the explicit two-click erase.
W drafts[3][49]{};
void stashLeaf(){
 if(masked)return;
 W line[49];readField(NOTE_EDIT,line);
 wipe(drafts[leaf],sizeof(drafts[leaf]));
 if(!identicalText(line,keeps.notes[leaf].text))set(drafts[leaf],line);
}
int cueSplit(S text){
 for(int i=1;text[0]&&text[i];++i)if((text[i]==L'|'||text[i]==L'｜')&&text[i+1])return i;
 return 0;
}
void renderLeaf(bool front){
 auto& card=keeps.notes[leaf];int split=cueSplit(card.text);
 bool draft=*drafts[leaf]!=0;
 masked=front&&split&&!draft;
 W question[49];copyto(question,card.text,masked?split+1:49);
 writeField(NOTE_EDIT,draft?drafts[leaf]:question);SendMessageW(item(NOTE_EDIT),0xcf,masked,0);
 writeField(NOTE_SHOW,masked?L"看答案":split?L"遮答案":L"用 | 分隔");
 EnableWindow(item(NOTE_SHOW),split!=0);
 EnableWindow(item(NOTE_SAVE),!masked);
 EnableWindow(item(NOTE_DONE),!masked&&card.ready(today()));
 EnableWindow(item(NOTE_AGAIN),!masked&&card.date);
 EnableWindow(item(NOTE_ERASE),!masked&&card.date);
}
void clearGallery(){for(auto& image:gallery)image.clear();}
U suitInk(int i){return i==0?RGBX(76,78,131):i==1?RGBX(66,101,127):RGBX(44,37,83);}
U suitAccent(int i){return i==0?RGBX(223,213,255):i==1?RGBX(200,237,247):RGBX(255,218,157);}
void constellation(H dc,int x,int y,int i){
 U accent=suitAccent(i);
 for(int k=0;k<16;++k){
  int a=x+7+(k*79+i*29)%128,b=y+7+(k*k*31+i*39)%155;
  if(k%5==0){fill(dc,box(a-2,b,5,1),accent);fill(dc,box(a,b-2,1,5),accent);}
  else fill(dc,box(a,b,1,1),accent);
 }
}
void lookButton(const DrawItem& d,int i){
 bool selected=fitting==i;
 fill(d.dc,d.rect,white);
 pill(d.dc,d.rect,selected?plum:edge,selected?plum:edge,scaled(14));
 Rect inner=d.rect;int pad=scaled(selected?3:1);
 inner.l+=pad;inner.r-=pad;inner.t+=pad;inner.b-=pad;
 pill(d.dc,inner,selected?lilac:mist,selected?lilac:mist,scaled(12));
 int x=6,t=6;
 pill(d.dc,box(x,t,138,180),suitInk(i),suitInk(i),scaled(9));
 constellation(d.dc,x,t,i);
 if(poseTab==3)gallery[i].show(d.dc,i==0?120:i==1?128:129,8,30,134,134);
 else gallery[i].show(d.dc,resourceBase(i)+poseTab,14,10,122,172);
 label(d.dc,6,192,138,25,lookName(i),boldFont,selected?plum:ink,0x825);
 label(d.dc,6,216,138,22,i==cfg.outfit?L"已穿戴":selected?L"试穿中":i==0?L"银白  /  机能":i==1?L"雾蓝  /  针织":L"深紫  /  星月",baseFont,muted,0x825);
 if((d.state&16)&&!(d.state&0x200))DrawFocusRect(d.dc,&inner);
}
void refreshNotes(){
 for(int i=0;i<3;++i){
  W s[22]{};num(s,i+1);add(s,L"    ");
  auto& n=keeps.notes[i];
  add(s,*drafts[i]?L"草稿":n.ready(today())?L"待回顾":!n.date?L"空白":n.step==3?L"已珍藏":L"已记下");
  writeField(NOTE_A+i,s);InvalidateRect(item(NOTE_A+i),nullptr,0);
 }
 updatePanel();
}
void chooseCard(int idx){
 leaf=limit(idx,0,2);removeBy=0;
 renderLeaf(true);
 refreshNotes();
}
void galleryContent(H dc){
 label(dc,38,133,153,27,L"月下衣橱",titleFont);
 label(dc,178,136,318,24,book.automatic?L"穿上后改为手动换装":L"选一套，看看不同动作",baseFont,muted,0x826);
}
void memoriesContent(H dc){
 int day=today(),d=day,minutes=0,days=0,chain=0;
 U sky=RGBX(39,36,72),pale=RGBX(215,214,249),gold=RGBX(255,225,171);
 pill(dc,box(35,135,466,127),sky,sky,scaled(17));
 W text[128]=L"近 30 天    ";int values[30];
 for(int k=29;k>=0;k--){int m=keeps.read(d);values[k]=m;minutes+=m;days+=m>0;
  if(m&&chain==29-k)++chain;
  d=yesterday(d);
 }
 num(text,minutes);add(text,L" 分钟");label(dc,52,145,236,32,text,titleFont,white);
 *text=0;num(text,days);add(text,L" 天有记录    连续 ");num(text,chain);add(text,L" 天");
 label(dc,271,148,211,29,text,baseFont,pale,0x826);
 for(int i=0;i<30;i++){
  int x=56+i*14,m=values[i],h=4+small(34,34*m/book.goal);
  U color=m>=book.goal?gold:m?pale:RGBX(93,87,137);
  pill(dc,box(x,220-h,9,h),color,color,scaled(4));
 }
 set(text,L"一起回顾了 ");num(text,keeps.reviews);add(text,L" 次");
 label(dc,52,225,192,27,text,baseFont,pale);
 label(dc,239,225,242,27,days>=21?L"月相 · 满月":days>=7?L"月相 · 上弦":days>=1?L"月相 · 新月":L"完成一次专注，点亮新月",boldFont,gold,0x826);
 label(dc,41,267,130,28,L"我们的小事",boldFont);
 if(*drafts[leaf])set(text,L"草稿仅本次保留，清空后切页可撤销");
 else leafStatus(keeps.notes[leaf],text,day);
 label(dc,174,267,320,28,text,baseFont,muted,0x826);
 pill(dc,box(39,344,357,41),mist,edge,scaled(9));
 label(dc,42,388,450,25,masked?L"先回想，再看答案。选「再练」改为明天。":L"写「问题 | 答案」做成记忆卡。间隔 1、3、7 天。",baseFont,muted);
}
bool saveLeaf(int index,S s){
 if(!shortLine(s))return false;
 Keepsakes next=keeps;
 if(identicalText(next.notes[index].text,s))return true;
 next.notes[index].create(today(),s);
 return commitKeeps(next);
}
void leafAction(int cmd){
 auto& entry=keeps.notes[leaf];
 W value[49];readField(NOTE_EDIT,value);
 if(keepsDamaged){note(L"回忆文件异常，已保留原件。");return;}
 if(cmd==NOTE_SHOW){
  if(!masked&&!identicalText(entry.text,value)){note(L"请先保存修改，再试遮答案。");return;}
  wipe(drafts[leaf],sizeof(drafts[leaf]));renderLeaf(!masked);refreshNotes();return;
 }
 if(masked){note(L"先想一想，再看看答案。");return;}
 if(cmd==NOTE_SAVE){
  if(!shortLine(value)){note(L"请写下 1 到 48 个字，不要填写密码。");return;}
  if(!saveLeaf(leaf,value)){note(L"没有写入本机，原记录保留。");return;}
  wipe(drafts[leaf],sizeof(drafts[leaf]));chooseCard(leaf);note(L"记好了。只保存在这台电脑上。");return;
 }
 if(!entry.date||!identicalText(entry.text,value)){note(L"请先保存这条回忆。");return;}
 Keepsakes next=keeps;
 if(cmd==NOTE_ERASE){
  if(!removeBy||now>=removeBy){removeBy=now+4000;note(L"4 秒内再点一次「忘记」，删除当前这条。");return;}
  next.notes[leaf]={};
 }else{
  if(!next.notes[leaf].review(today(),cmd==NOTE_AGAIN)){note(L"今天已经记过了，等到下次回顾吧。");return;}
  if(cmd==NOTE_DONE)next.reviews=small(999999,next.reviews+1);
 }
 if(!commitKeeps(next)){note(L"没有写入本机，原记录保留。");return;}
 wipe(drafts[leaf],sizeof(drafts[leaf]));chooseCard(leaf);
 if(cmd==NOTE_DONE)temper.change(Proud,now,200);
 note(cmd==NOTE_DONE?L"记得真牢。把这颗小星星收好。":cmd==NOTE_AGAIN?L"明天陪你再练一次。":L"已从回忆里删除。");
}
