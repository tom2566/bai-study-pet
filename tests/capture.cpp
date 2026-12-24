// Offscreen Win32 adapter for integration tests and the silent preview.
// Button dispatch, timing, layout, sprite loading decisions and all pixels are
// produced by the shipping app. Cairo supplies bitmap decoding and demo titles.
#define BAI_CAPTURE
#include <cmath>
#include <ctime>
#include <map>
#include <string>
#define main runFlowSmoke
#include "flow_test.cpp"
#undef main
extern "C" {
H cairo_image_surface_create_from_png(const char*);
H cairo_image_surface_create(int,int,int);
H cairo_image_surface_create_for_data(B*,int,int,int,int);
B* cairo_image_surface_get_data(H);
int cairo_image_surface_get_width(H);
int cairo_image_surface_get_height(H);
int cairo_surface_status(H);
void cairo_surface_destroy(H);void cairo_surface_flush(H);void cairo_surface_mark_dirty(H);
H cairo_create(H);void cairo_destroy(H);void cairo_scale(H,double,double);
void cairo_set_source_surface(H,H,double,double);void cairo_set_source_rgb(H,double,double,double);
void cairo_set_source_rgba(H,double,double,double,double);void cairo_paint(H);void cairo_paint_with_alpha(H,double);
void cairo_move_to(H,double,double);void cairo_line_to(H,double,double);void cairo_stroke(H);void cairo_arc(H,double,double,double,double,double);
void cairo_new_path(H);
void cairo_close_path(H);void cairo_fill(H);void cairo_set_line_width(H,double);void cairo_select_font_face(H,const char*,int,int);
void cairo_set_font_size(H,double);void cairo_show_text(H,const char*);H cairo_get_source(H);void cairo_pattern_set_filter(H,int);
H cairo_pattern_create_linear(double,double,double,double);H cairo_pattern_create_radial(double,double,double,double,double,double);
void cairo_pattern_add_color_stop_rgba(H,double,double,double,double,double);void cairo_set_source(H,H);void cairo_pattern_destroy(H);
}

extern "C" int cairo_surface_write_to_png(H,const char*);
extern "C" void cairo_translate(H,double,double);
extern "C" void cairo_save(H);
extern "C" void cairo_restore(H);
extern "C" void cairo_rectangle(H,double,double,double,double);
extern "C" H GetProcessHeap(){return (H)1;}
std::map<void*,Q> live;Q peakBytes,liveBytes;
void* tracked(Q n){void* space=std::calloc(1,n);if(!space)std::abort();
 live[space]=n;liveBytes+=n;peakBytes=big(peakBytes,liveBytes);return space;}
void untrack(void* ptr){if(live.count(ptr)!=1)std::abort();liveBytes-=live.at(ptr);live.erase(ptr);std::free(ptr);}
extern "C" H HeapAlloc(H,U,Q n){return tracked(n);}
extern "C" int HeapFree(H,U,H ptr){untrack(ptr);return 1;}
extern "C" H GetDC(H){return (H)18;}
extern "C" int ReleaseDC(H,H){return 1;}
extern "C" int DrawTextW(H,S,int,Rect* r,U){r->b=22;return 1;}
extern "C" H CreateDIBSection(H,const DIB* d,U,H* out,H,U){
 TEST(d->depth==32&&d->h<0);*out=tracked(4ULL*d->w*(-d->h));return *out;
}
extern "C" H CreateCompatibleDC(H){return (H)45;}
extern "C" int DeleteDC(H){return 1;}
extern "C" H SelectObject(H,H){return (H)31;}
extern "C" int DeleteObject(H ptr){untrack(ptr);return 1;}
Pt mouse{9000,9000};
extern "C" int GetCursorPos(Pt* p){*p=mouse;return 1;}
extern "C" H SetCapture(H){return nullptr;}
extern "C" int ReleaseCapture(){return 1;}
std::map<int,std::string> images;int resource;
extern "C" H FindResourceW(H,S id,S){resource=(int)(Q)id;return (H)1;}
extern "C" H LoadResource(H,H){return (H)1;}
extern "C" H LockResource(H){return (H)1;}
extern "C" U SizeofResource(H,H){return 50;}
extern "C" Stream* SHCreateMemStream(const B*,U){
 static Stream::V v{nullptr,nullptr,[](Stream*)->U{return 1;}};
 static Stream handle{&v};return &handle;
}
extern "C" int GdipLoadImageFromStream(Stream*,H* out){
 TEST(images.count(resource)==1);*out=cairo_image_surface_create_from_png(images[resource].c_str());
 TEST(cairo_surface_status(*out)==0);return 0;
}
extern "C" int GdipDisposeImage(H data){cairo_surface_destroy(data);return 0;}
extern "C" int GdipCreateBitmapFromScan0(int w,int h,int stride,int,B* pixels,H* result){
 *result=cairo_image_surface_create_for_data(pixels,0,w,h,stride);return cairo_surface_status(*result);
}
extern "C" int GdipGetImageGraphicsContext(H b,H* out){*out=cairo_create(b);return 0;}
extern "C" int GdipDeleteGraphics(H context){cairo_destroy(context);return 0;}
extern "C" int GdipSetPixelOffsetMode(H,int){return 0;}
extern "C" int GdipSetInterpolationMode(H,int){return 0;}
extern "C" int GdipDrawImageRectI(H context,H bitmap,int x,int y,int w,int h){
 cairo_translate(context,x,y);cairo_scale(context,double(w)/cairo_image_surface_get_width(bitmap),double(h)/cairo_image_surface_get_height(bitmap));
 cairo_set_source_surface(context,bitmap,0,0);cairo_pattern_set_filter(cairo_get_source(context),2);
 cairo_paint(context);return 0;
}
int opacity,violation,borders,corner,clipped,empty;
unsigned long long visiblePixels;
int printedFrames;
extern "C" int BitBlt(H target,int x,int y,int w,int h,H source,int sx,int sy,U op){
 TEST(target&&source&&source==memDC&&!x&&!y&&!sx&&!sy);
 TEST(frame.pitch==w&&frame.totalH()==h&&op==0xcc0020);
 ++printedFrames;return 1;
}
extern "C" int UpdateLayeredWindow(H,H,const Pt* pos,const Pt* sz,H,const Pt*,U,const Blend* blend,U flags){
 TEST(flags==2&&blend->format==1);opacity=blend->alpha;
 TEST(sz->x==frame.pitch&&sz->y==frame.totalH());
 if(pos->x<workRect.l||pos->y<workRect.t||pos->x+sz->x>workRect.r||pos->y+sz->y>workRect.b)clipped++;
 return 1;
}
void inspect(int index){
 int bad=0,border=0;int n=0;
 for(int y=0;y<frame.totalH();y++)for(int x=0;x<frame.pitch;x++){
  U v=bits[y*frame.pitch+x];if(!v)continue;n++;
  U a=v>>24;if((v&255)>a||((v>>8)&255)>a||((v>>16)&255)>a)bad++;
  if(x==0||y==0||x==frame.pitch-1||y==frame.totalH()-1)border++;
 }
 if(!n)empty++;
 if(bad||border){if(corner++<7)std::fprintf(stderr,"Index %d scene %d edge=%d invalid=%d\n",index,reelScene,border,bad);}
 borders+=border;violation+=bad;visiblePixels+=n;
}
void initDemo(int height){
 FILE* f=std::fopen("app.rc","r");TEST(f);char line[240],name[130];int id;
 while(std::fgets(line,240,f)){
  if(std::sscanf(line,"%d RCDATA \"%129[^\"]",&id,name)==2)images[id]=name;
 }
 std::fclose(f);TEST(images.size()==30);
 pet=&handles[1];tip=&handles[2];panel=&handles[3];badgeWindow=&handles[4];
 haveTray=true;hidden=false;now=ticks;wall=dateTime;nextEvent=~0ULL;
 defaults(cfg);
 if(height==960){workRect={-2560,0,0,1400};dpi=144;cfg.height=640;}
 else cfg.height=height;
 cfg.day=today();cfg.quiet=1;
 dir.pref.reset();book.init();nextBlink=now+1380;alerts.reset(now,cfg);
 TEST(makeFrame());resetPet();displayAt={cfg.x,cfg.y};
 TEST(paintPet());TEST(rendered&&bits!=nullptr);
}
