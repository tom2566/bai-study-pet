#pragma once
// Small bounded JSON reader. Accepts the first choices[0].message.content string only.
struct Json {
 S p;
 void ws(){while(*p&&*p<=32)++p;}
 bool take(W c){ws();if(*p!=c)return false;++p;return true;}
 bool str(W *out,int cap){
  if(!take('"'))return false;
  int n=0;
  while(*p&&*p!='"'){
   W c=*p++;if(c<32)return false;
   if(c=='\\'){
    W e=*p++;switch(e){
     case 'n':c=10;break;case 'r':c=13;break;case 't':c=9;break;
     case 'f':case 'b':c=' ';break;case '"':case '\\':case '/':c=e;break;
     case 'u':{U code=0;for(int i=0;i<4;i++){
      W h=lower(*p++);if(h>=48&&h<=57)code=16*code+h-48;
      else if(h>=97&&h<=102)code=16*code+h-87;else return false;
     }c=code?code:32;break;}default:return false;
    }
   }
   if(n<cap-1)out[n++]=c;
  }
  if(n&&out[n-1]>=0xd800&&out[n-1]<=0xdbff)n--;
  if(cap)out[n]=0;
  return take('"');
 }
 bool skip(int depth){
  ws();if(depth>32||!*p)return false;
  if(*p=='"')return str(nullptr,0);
  if(*p=='['||*p=='{'){
   W end=*p++=='['?']':'}';if(take(end))return true;
   do{if(end=='}'&&(!str(nullptr,0)||!take(':')))return false;
      if(!skip(depth+1))return false;}while(take(','));
   return take(end);
  }
  S t=p;while(*p>32&&*p!=','&&*p!=']'&&*p!='}')p++;
  return p>t;
 }
 bool field(S key){
  if(!take('{'))return false;
  do{
   W k[80];if(!str(k,count(k))||!take(':'))return false;
   if(same(k,key))return true;
   if(!skip(0))return false;
  }while(take(','));
  return false;
 }
 bool content(W* out,int cap){
  return field(L"choices")&&take('[')&&field(L"message")&&field(L"content")&&str(out,cap)&&out[0];
 }
};
struct Writer {
 W* buf;int cap,n;bool overflow;
 void ch(W c){if(n>=cap-1){overflow=true;return;}buf[n++]=c;buf[n]=0;}
 void raw(S s){while(*s)ch(*s++);}
 void quote(S s){ch('"');while(*s){
  W c=*s++;if(c=='"'||c=='\\'){ch('\\');ch(c);}
  else if(c==10)raw(L"\\n");else if(c==13)raw(L"\\r");else ch(c>=32?c:32);
 }ch('"');}
 void message(S role,S body){raw(L",{\"role\":");quote(role);raw(L",\"content\":");quote(body);ch('}');}
};
