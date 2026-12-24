#pragma once
// Local actions run only when the user types a whole matching command or clicks a shortcut.
void useWardrobe(int value){
 book.automatic=value==3;
 cfg.outfit=book.automatic?wardrobeAt(wall.hour):value;
 needWrite=true;
}
bool waterCheck(){
 if(now-priorWater<9000&&priorWater)return false;
 priorWater=now;cfg.waterToday=small(99999,cfg.waterToday+1);gain(cfg,1);
 pending.mask&=~1u;alerts.drink=now+cfg.water*60000ULL;needWrite=true;return true;
}
void startOne(int duration,S labelText){
 focus.start(now,cfg);
 if(duration){focus.span=duration*60000ULL;focus.due=now+focus.span;}
 set(book.task,labelText);needWrite=true;asleep=autoSleep=false;
}
void stopOne(){
 book.task[0]=0;focus.stop();needWrite=true;
}
void refreshClock(){
 badge(true);tray(1);syncPanel();setTimers();needWrite=true;
}
void todayText(W (&reply)[256]){
 Entry weekDays[7];int subtotal=week(book,today(),weekDays);
 set(reply,L"今天完成 ");num(reply,cfg.doneToday);add(reply,L" 轮，已记 ");num(reply,weekDays[6].minutes);
 add(reply,L" 分钟。近七天 ");num(reply,subtotal);add(reply,L" 分钟。");
 if(weekDays[6].minutes>=book.goal)add(reply,L"今天的目标达成了，给你留颗星！");
 else{add(reply,L"离今日目标还差 ");num(reply,book.goal-weekDays[6].minutes);add(reply,L" 分钟。");}
 if(focus.phase){
  W t[24];formatClock(t);add(reply,focus.paused?L"暂停中，剩余 ":focus.phase==1?L"本轮还剩 ":L"休息还剩 ");add(reply,t);add(reply,L"。");
 }
}
bool localAction(S s){
 S word=*s=='/'?s+1:s;
 int action=same(word,L"飞一圈")||same(word,L"起飞")?FLY:
   same(word,L"趴着看书")||same(word,L"读星图")?LOUNGE:
   same(word,L"探头")||same(word,L"探头近景")?VIEW_PEEK:
   same(word,L"坐好")||same(word,L"经典坐姿")?VIEW_BODY:
   same(word,L"自动视图")?VIEW_AUTO:same(word,L"抱星入眠")?SLUMBER:
   same(word,L"动作演示")?PLAY_REEL:same(word,L"翻页")?QUICK_SWITCH:0;
 if(action){
  appendChat(L"你",s);
  bool playing=reelStart!=0;
  S response=action==FLY?(dir.route.active?L"落地！还坐原来的位置。":L"看好我的翅膀，我去兜个圈。"):
   action==LOUNGE?L"找到了。那颗星就在你指尖旁边。":action==SLUMBER?L"星星借我枕一会儿。":
   action==PLAY_REEL?(playing?L"收工。":L"一小段演示，点我就可以停。"):
   action==VIEW_PEEK?L"我趴在这里，等你讲今天的故事。":action==VIEW_BODY?L"坐好啦。":action==VIEW_AUTO?L"缩小一点，我就探头看你。":L"下一页。";
  if(action==QUICK_SWITCH){
   if(stage!=Daybed||visibleState()!=Read)act(LOUNGE);
   dir.page(now);dir.lastMotion=now;setTimers();draw();
  }else act(action);
  appendChat(L"小白 · 本机",response);return true;
 }
 Request cmd=parseAction(s);
 if(cmd.id==ChatOnly)return false;
 // In a live conversation, a bare "continue" should not interrupt the model when no timer exists.
 if(cfg.online&&!focus.phase&&(same(s,L"继续")||same(s,L"暂停")))return false;
 W answer[256]{};Pose mood=visibleState();bool changed=false;
 appendChat(L"你",s);
 switch(cmd.id){
 case StartOne:
  if(focus.phase){
   set(answer,focus.phase==1?L"这一轮还没结束。要重新计时，先发送「结束本轮」。":L"正在休息。想提前开始，先发送「结束本轮」。");break;
  }
  startOne(cmd.arg,cmd.label);changed=true;mood=Read;
  if(*book.nickname){set(answer,book.nickname);add(answer,L"，");}
  add(answer,L"开始专注 ");num(answer,int(focus.span/60000));add(answer,L" 分钟。");
  if(*book.task){add(answer,L"这轮只做「");add(answer,book.task);add(answer,L"」。");}
  add(answer,L"我在这里陪你。");break;
 case Hold:case Proceed:
  if(!focus.phase){set(answer,L"现在没有计时。试试「专注 25 分钟 大学物理」。");break;}
  if(focus.paused==(cmd.id==Hold)){set(answer,focus.paused?L"已经暂停了。":L"正在计时呢。");break;}
  focus.toggle(now,cfg);changed=true;
  mood=focus.paused?Idle:focus.phase==1?Read:Coffee;
  set(answer,focus.paused?L"暂停了。回来发「继续」就好。":L"继续计时啦，从之前停下的地方接着来。");break;
 case Discard:
  if(!focus.phase){set(answer,L"还没开始计时呢。");break;}
  set(answer,focus.phase==1?L"这一轮先到这里。未完成的分钟不会算进手帐。":L"休息结束，你已经完成的那一轮记好啦。");
  stopOne();changed=true;mood=Idle;break;
 case Check:todayText(answer);break;
 case CountWater:
  if(waterCheck()){set(answer,L"记好了，今天第 ");num(answer,cfg.waterToday);add(answer,L" 杯。");mood=Happy;}
  else set(answer,L"刚刚那一杯已经记过啦。");
  break;
 case Change:
  useWardrobe(cmd.arg);set(answer,book.automatic?L"已按时段换装。现在穿的是「":L"我换上了「");add(answer,lookName(cfg.outfit));add(answer,L"」。");break;
 case Rename:
  set(book.nickname,cmd.label);needWrite=true;
  if(*book.nickname){set(answer,L"记住啦，以后我叫你");add(answer,book.nickname);add(answer,L"。");}
  else set(answer,L"已经清除称呼。");
  mood=Happy;break;
 case Guide:
  set(answer,L"这些指令都在本机执行。\n专注 25 分钟 大学物理\n暂停、继续、结束本轮、今日进度\n喝水打卡、换上星轨夜航、自动换装\n探头、坐好、自动视图、飞一圈\n读星图、翻页、抱星入眠、动作演示\n/称呼 阿星、/称呼 清除");
  break;
 default:set(answer,L"支持 1 到 180 分钟和最多 32 个字的任务名。称呼最多 12 个字。输入「帮助」查看示例。");break;
 }
 if(changed){dir.lounge=false;refreshClock();}
 appendChat(L"小白 · 本机",answer);
 if(!hidden&&!passThrough)speak(cmd.id==Guide?L"常用指令都写在聊天页啦，可以直接照着用。":answer,mood,4000);
 if(changed)saveNow();
 syncPanel();return true;
}
