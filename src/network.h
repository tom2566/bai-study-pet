#pragma once
// Network requests and their buffers live on a single worker. Only completed
// successful online turns enter the context. No files, application names or input are sent.
struct Turn{W user[701],assistant[1601];};
struct OnlineRequest {
 Url url;W key[513],model[128],question[701],answer[1601];
 Turn history[3];int turns;bool success;
 W request[20000],headers[680],response[131073];char utf8[65536],result[131073];
} net;
bool busy;
void wipe(void* p,int n){volatile B* q=(volatile B*)p;while(n-->0)*q++=0;}
bool protectKey(Config& c,W* value){
 wipe(c.sealedKey,sizeof(c.sealedKey));c.keySize=0;
 if(!*value)return true;
 Blob raw{U((len(value)+1)*2),(B*)value},out{};
 Blob service{U(len(c.url)*2),(B*)c.url};
 if(!CryptProtectData(&raw,L"Bai",&service,nullptr,nullptr,1,&out))return false;
 bool ok=out.n<=sizeof(c.sealedKey);
 if(ok){for(U i=0;i<out.n;i++)c.sealedKey[i]=out.ptr[i];c.keySize=out.n;}
 LocalFree(out.ptr);return ok;
}
bool unlockKey(const Config& c,W* key,int size){
 *key=0;if(!c.keySize)return true;
 Blob token{c.keySize,(B*)c.sealedKey},out{},service{U(len(c.url)*2),(B*)c.url};
 if(!CryptUnprotectData(&token,nullptr,&service,nullptr,nullptr,1,&out))return false;
 bool ok=out.n>=2&&!(out.n%2)&&out.n<=U(size*2)&&!((W*)out.ptr)[out.n/2-1];
 if(ok)copyto(key,(W*)out.ptr,size);
 wipe(out.ptr,out.n);LocalFree(out.ptr);return ok&&validKey(key);
}
S callAPI(OnlineRequest& n,H session,H connect,H req){
 if(!session||!connect||!req)return L"连接没有建立，请检查地址和网络。";
 U policy=0; // WINHTTP_OPTION_REDIRECT_POLICY_NEVER
 if(!WinHttpSetOption(req,88,&policy,4))return L"没有成功关闭请求重定向，已停止发送。";
 Writer w{n.request,count(n.request)};
 w.raw(L"{\"stream\":false,\"model\":");w.quote(n.model);
 w.raw(L",\"messages\":[{\"role\":\"system\",\"content\":");
 W instruction[512]=L"你是原创桌宠小白，一位成年的银发白龙娘，喜欢星图、书签和拿铁。你聪明温柔，偶尔调皮，平等地陪伴用户。请用简体中文自然回应，日常尽量在两三句话内。用户需要帮助时先给有用的具体答案，别反复讲自己的设定。你看不到屏幕，也无法替用户实际操控电脑或设置提醒。";
 // Only the text the user just chose to send selects a tone. The model
 // sees no additional personal data, timers, saved notes or sensor state.
 if(has(n.question,L"复习")||has(n.question,L"不会")||has(n.question,L"卡住")||has(n.question,L"考试"))
  add(instruction,L"现在陪对方学习。先判断卡在概念、条件还是计算，给一个可操作的小步骤。题目明确就直接解答。别编造进度或假装已启动计时。");
 else if(has(n.question,L"好累")||has(n.question,L"压力")||has(n.question,L"难过"))
  add(instruction,L"现在先听对方说话。回应对方的具体感受，少讲大道理，不催打卡。不要暗示只有你能理解对方。");
 else if(has(n.question,L"尾巴")||has(n.question,L"龙角")||has(n.question,L"星星"))
  add(instruction,L"可以俏皮地接一句。你习惯拿尾巴藏书签，怕龙角被挠痒。别把设定当清单复述。");
 w.quote(instruction);w.ch('}');
 for(int i=0;i<n.turns;++i){w.message(L"user",n.history[i].user);w.message(L"assistant",n.history[i].assistant);}
 w.message(L"user",n.question);w.raw(L"]}");
 if(w.overflow)return L"这段对话有点长，清空聊天后再试一次吧。";
 int bytes=WideCharToMultiByte(65001,0,n.request,w.n,n.utf8,sizeof(n.utf8),nullptr,nullptr);
 if(!bytes)return L"消息编码失败，请试试更短的文字。";
 set(n.headers,L"Content-Type: application/json; charset=utf-8\r\nAccept: application/json\r\n");
 if(*n.key){add(n.headers,L"Authorization: Bearer ");add(n.headers,n.key);add(n.headers,L"\r\n");}
 if(!WinHttpSendRequest(req,n.headers,len(n.headers),n.utf8,bytes,bytes,0)||!WinHttpReceiveResponse(req,nullptr))
  return L"服务连接失败或超时，请检查地址、网络和证书。";
 U status=0,size=4;
 if(!WinHttpQueryHeaders(req,0x20000013,nullptr,&status,&size,nullptr))return L"未能读取响应状态。";
 if(status==401||status==403)return L"密钥无效或没有权限，请检查服务商设置。";
 if(status==429)return L"服务暂时限流或额度不足，稍后再试。";
 if(status==404)return L"地址或模型未找到，请检查接口地址和模型名。";
 if(status/100==3)return L"地址返回了重定向。请填写服务商最终接口地址。";
 if(status/100!=2)return L"服务拒绝了这次请求，请检查模型名和接口兼容性。";
 U sizeRead=0,total=0;
 do{
  if(total>=sizeof(n.result)-1)return L"回复太长了。请让模型简短一些。";
  if(!WinHttpReadData(req,n.result+total,small<U>(8192,sizeof(n.result)-1-total),&sizeRead))
   return L"读取中断了，稍后再试。";
  total+=sizeRead;
 }while(sizeRead);
 int chars=MultiByteToWideChar(65001,8,n.result,total,n.response,count(n.response)-1);
 if(!chars)return L"服务没有返回可读的文字。";
 n.response[chars]=0;
 Json json{n.response+(*n.response==0xfeff)};
 if(!json.content(n.answer,count(n.answer)))return L"回复格式不兼容，需要 Chat Completions 的文本回复。";
 trim(n.answer);return n.answer[0]?nullptr:L"这一轮没有收到文本回复。";
}
constexpr U MODEL_DONE=0x8003;
U worker(H target){
 H session=WinHttpOpen(L"BaiDesktop/4.0",4,nullptr,nullptr,0);
 if(session)WinHttpSetTimeouts(session,6000,8000,15000,45000);
 H connect=session?WinHttpConnect(session,net.url.host,net.url.port,0):nullptr;
 H req=connect?WinHttpOpenRequest(connect,L"POST",net.url.path,nullptr,nullptr,nullptr,net.url.tls?0x00800000:0):nullptr;
 S error=callAPI(net,session,connect,req);
 if(req)WinHttpCloseHandle(req);
 if(connect)WinHttpCloseHandle(connect);
 if(session)WinHttpCloseHandle(session);
 wipe(net.key,sizeof(net.key));wipe(net.headers,sizeof(net.headers));
 wipe(net.request,sizeof(net.request));wipe(net.response,sizeof(net.response));
 wipe(net.utf8,sizeof(net.utf8));wipe(net.result,sizeof(net.result));
 net.success=!error;if(error)set(net.answer,error);
 PostMessageW(target,MODEL_DONE,0,0);
 return 0;
}
bool requestModel(H target,const Config& c,S question){
 if(busy||!c.online||!c.model[0]||!parseUrl(c.url,net.url)||!unlockKey(c,net.key,count(net.key)))return false;
 set(net.model,c.model);set(net.question,question);*net.answer=0;
 busy=true;H thread=CreateThread(nullptr,0,worker,target,0,nullptr);
 if(!thread){busy=false;wipe(net.key,sizeof(net.key));return false;}
 CloseHandle(thread);return true;
}
void rememberReply(){
 if(net.turns==3){net.history[0]=net.history[1];net.history[1]=net.history[2];net.turns=2;}
 Turn& t=net.history[net.turns++];set(t.user,net.question);set(t.assistant,net.answer);
}
