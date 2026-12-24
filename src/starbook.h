#pragma once
// Explicitly saved local study presets only. Never read by the model transport.
struct StarCard {
 int minutes;W title[33];
 bool valid()const{
  if(title[32]||minutes<0||minutes>180||(!minutes)!=(!title[0]))return false;
  for(int i=0;title[i];++i)if(title[i]<32)return false;
  return true;
 }
};
struct StarBook {
 U magic;
 StarCard slots[3];
 bool valid()const{
  if(magic!=0x314e4142)return false;
  for(auto& s:slots)if(!s.valid())return false;
  return true;
 }
};
static_assert(sizeof(StarBook)==220);
StarBook pins{0x314e4142};bool pinsDamaged;
int chosen;Q eraseUntil;
bool pinsIO(StarBook& value,bool write){
 if(!storageReady)return false;
static W path[1100],temp[1100];set(path,homePath);add(path,L"\\stars.dat");
 if(!write){
  H f=CreateFileW(path,0x80000000,1,nullptr,3,0,nullptr);
  if(f==INVALID)return GetLastError()==2;
  StarBook disk{};L size=0;U n=0;
  bool ok=GetFileSizeEx(f,&size)&&size==sizeof(disk)&&ReadFile(f,&disk,sizeof(disk),&n,nullptr)&&n==sizeof(disk)&&disk.valid();
  CloseHandle(f);if(ok)value=disk;return ok;
 }
 if(pinsDamaged||!value.valid())return false;
 set(temp,homePath);add(temp,L"\\stars.tmp");
 H f=CreateFileW(temp,0x40000000,0,nullptr,2,0x80,nullptr);
 if(f==INVALID)return false;
 U n=0;bool ok=WriteFile(f,&value,sizeof(value),&n,nullptr)&&n==sizeof(value);
 CloseHandle(f);
 if(!ok||!MoveFileExW(temp,path,9)){DeleteFileW(temp);return false;}
 return true;
}
