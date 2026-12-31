#pragma once
// No SDK headers in the Win32 adapter or cross-platform capture tests.
// One render thread, one active gift scene. Output is premultiplied BGRA.
namespace star_gpu {
struct Vertex {float x,y,u,v;};
bool start(int w,int h,bool warp);
Vertex* map(int cols,int rows);
void draw(const unsigned* source,int width,int height);
bool finish(unsigned* dst);
bool adapter(unsigned& vendor,unsigned& id,bool& software);
void clear();
}
