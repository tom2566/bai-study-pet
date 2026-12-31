#pragma once
// First start only. Use one validated source profile, never mix study
// checkpoints from different versions or open the protected model field.
#ifdef _WIN32
extern "C" int GetFileTime(H,Q*,Q*,Q*);
inline bool importLegacy(S root,S newHome){
 constexpr S dirs[]={L"\\BaiDesktopVisual29",L"\\BaiDesktopVisual28",
                    L"\\BaiDesktopVisual27",L"\\BaiDesktopPreview",L"\\BaiDesktop"};
 W source[1100]{},path[1100]{},dest[1100]{},tmp[1100]{};
 Q newest=0;U bytes=0;ProfileV2 chosen{};
 for(S dir:dirs){
  set(path,root);add(path,dir);add(path,L"\\profile.dat");
  H f=CreateFileW(path,0x80000000,1,nullptr,3,0,nullptr);
  if(f==INVALID)continue;
  Q stamp=0;L n=0;U got=0;ProfileV2 candidate{};
  bool ok=GetFileTime(f,nullptr,nullptr,&stamp)&&(!bytes||stamp>newest)
      &&GetFileSizeEx(f,&n)&&(n==sizeof(Config)||n==sizeof(ProfileV2))
      &&ReadFile(f,&candidate,U(n),&got,nullptr)&&got==U(n);
  CloseHandle(f);
  Config c{};Journal journal{};Focus timer{};
  if(!ok||!decode(candidate,got,c,journal,timer))continue;
  newest=stamp;chosen=candidate;bytes=got;set(source,root);add(source,dir);
 }
 if(!bytes)return true;
 auto commit=[&](S file,const void* data,U length){
  set(dest,newHome);add(dest,file);set(tmp,dest);add(tmp,L".migration-");
  num(tmp,int(GetTickCount64()%1000000000ULL));
  // CREATE_NEW and no MOVEFILE_REPLACE_EXISTING. Never replace a file
  // created after our initial check, even if it is a zero-byte file.
  H f=CreateFileW(tmp,0x40000000,0,nullptr,1,0x80,nullptr);
  if(f==INVALID)return false;
  U wrote=0;bool ok=WriteFile(f,data,length,&wrote,nullptr)&&wrote==length;
  CloseHandle(f);
  if(ok&&MoveFileExW(tmp,dest,8))return true;
  DeleteFileW(tmp);return false;
 };
 auto extra=[&](S file,auto& data,auto valid){
  set(path,source);add(path,file);
  H f=CreateFileW(path,0x80000000,1,nullptr,3,0,nullptr);
  if(f==INVALID)return;
  L n=0;U got=0;
  bool ok=GetFileSizeEx(f,&n)&&n==sizeof(data)&&ReadFile(f,&data,sizeof(data),&got,nullptr)&&got==sizeof(data);
  CloseHandle(f);
  if(ok&&valid())commit(file,&data,got);
 };
 Preferences pref{};StarBook cards{};Keepsakes notes{};U start[2]{};
 extra(L"\\appearance.dat",pref,[&]{return pref.valid();});
 extra(L"\\keepsakes.dat",notes,[&]{return notes.valid();});
 extra(L"\\stars.dat",cards,[&]{return cards.valid();});
 extra(L"\\starlight.dat",start,[&]{return start[0]==0x31474942u&&start[1]<=1;});
 return commit(L"\\profile.dat",&chosen,bytes);
}
#endif
