// Optional Direct3D 11 mesh rasterizer. No swap chain: the existing hit
// mask, light pass and layered window consume the same BGRA surface.
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <d3d11.h>
#include <d3dcompiler.h>
#include <wrl/client.h>
#include <cstring>
#include "star_gpu.h"
#pragma comment(lib,"d3d11.lib")
#pragma comment(lib,"d3dcompiler.lib")
namespace star_gpu {
using Microsoft::WRL::ComPtr;
using Texture=ComPtr<ID3D11Texture2D>;
struct Layer {
 Texture tex;
 ComPtr<ID3D11ShaderResourceView> srv;
 ComPtr<ID3D11Buffer> indices;
 const unsigned* src=nullptr;
 int cols=0,rows=0;
};
struct Batch {
 ComPtr<ID3D11Device> device;
 ComPtr<ID3D11DeviceContext> dc;
 ComPtr<ID3D11VertexShader> vs;
 ComPtr<ID3D11PixelShader> ps;
 ComPtr<ID3D11InputLayout> format;
 ComPtr<ID3D11Buffer> vertices;
 ComPtr<ID3D11SamplerState> sampler;
 ComPtr<ID3D11BlendState> blend;
 ComPtr<ID3D11RasterizerState> raster;
 Texture target,staging;
 ComPtr<ID3D11RenderTargetView> rtv;
 Layer layer[12];
 int w=0,h=0,cursor=0;
 bool failed=false,soft=false;
 bool create(int width,int height,bool warp){
  w=width;h=height;soft=warp;
  if(FAILED(D3D11CreateDevice(nullptr,warp?D3D_DRIVER_TYPE_WARP:D3D_DRIVER_TYPE_HARDWARE,
     nullptr,D3D11_CREATE_DEVICE_BGRA_SUPPORT,nullptr,0,D3D11_SDK_VERSION,&device,nullptr,&dc)))return false;
  static const char code[]=R"(
   struct V {float4 xy:SV_Position;float2 uv:TEXCOORD0;};
   V vert(float4 p:POSITION){V v;v.xy=float4(p.xy,0,1);v.uv=p.zw;return v;}
   Texture2D image:register(t0);SamplerState linearS:register(s0);
   float4 frag(V v):SV_Target {
    uint w,h;image.GetDimensions(w,h);
    float2 p=v.uv*float2(w,h)-.5;
    if(any(p<0)||any(p>=float2(w-1,h-1)))return 0;
    return image.SampleLevel(linearS,v.uv,0);
   })";
  ComPtr<ID3DBlob> v,p;
  if(FAILED(D3DCompile(code,sizeof(code)-1,nullptr,nullptr,nullptr,"vert","vs_4_0",0,0,&v,nullptr))||
     FAILED(D3DCompile(code,sizeof(code)-1,nullptr,nullptr,nullptr,"frag","ps_4_0",0,0,&p,nullptr)))return false;
  D3D11_INPUT_ELEMENT_DESC layout={"POSITION",0,DXGI_FORMAT_R32G32B32A32_FLOAT,0,0,D3D11_INPUT_PER_VERTEX_DATA,0};
  if(FAILED(device->CreateVertexShader(v->GetBufferPointer(),v->GetBufferSize(),nullptr,&vs))||
     FAILED(device->CreatePixelShader(p->GetBufferPointer(),p->GetBufferSize(),nullptr,&ps))||
     FAILED(device->CreateInputLayout(&layout,1,v->GetBufferPointer(),v->GetBufferSize(),&format)))return false;
  D3D11_TEXTURE2D_DESC t{};
  t.Width=w;t.Height=h;t.MipLevels=t.ArraySize=t.SampleDesc.Count=1;
  t.Format=DXGI_FORMAT_B8G8R8A8_UNORM;t.BindFlags=D3D11_BIND_RENDER_TARGET;
  if(FAILED(device->CreateTexture2D(&t,nullptr,&target))||
     FAILED(device->CreateRenderTargetView(target.Get(),nullptr,&rtv)))return false;
  t.Usage=D3D11_USAGE_STAGING;t.BindFlags=0;t.CPUAccessFlags=D3D11_CPU_ACCESS_READ;
  if(FAILED(device->CreateTexture2D(&t,nullptr,&staging)))return false;
  D3D11_BUFFER_DESC vb{};vb.ByteWidth=4096*sizeof(Vertex);vb.Usage=D3D11_USAGE_DYNAMIC;
  vb.BindFlags=D3D11_BIND_VERTEX_BUFFER;vb.CPUAccessFlags=D3D11_CPU_ACCESS_WRITE;
  D3D11_SAMPLER_DESC sd{};sd.Filter=D3D11_FILTER_MIN_MAG_MIP_LINEAR;
  sd.AddressU=sd.AddressV=sd.AddressW=D3D11_TEXTURE_ADDRESS_CLAMP;
  sd.ComparisonFunc=D3D11_COMPARISON_NEVER;sd.MaxAnisotropy=1;
  D3D11_RASTERIZER_DESC rd{};rd.FillMode=D3D11_FILL_SOLID;rd.CullMode=D3D11_CULL_NONE;
  rd.DepthClipEnable=rd.ScissorEnable=TRUE;
  D3D11_BLEND_DESC bd{};auto& b=bd.RenderTarget[0];b.BlendEnable=TRUE;
  b.SrcBlend=b.SrcBlendAlpha=D3D11_BLEND_ONE;
  b.DestBlend=b.DestBlendAlpha=D3D11_BLEND_INV_SRC_ALPHA;
  b.BlendOp=b.BlendOpAlpha=D3D11_BLEND_OP_ADD;b.RenderTargetWriteMask=D3D11_COLOR_WRITE_ENABLE_ALL;
  if(FAILED(device->CreateBuffer(&vb,nullptr,&vertices))||
     FAILED(device->CreateSamplerState(&sd,&sampler))||
     FAILED(device->CreateBlendState(&bd,&blend))||
     FAILED(device->CreateRasterizerState(&rd,&raster)))return false;
  D3D11_VIEWPORT vp={0,0,float(w),float(h),0,1};
  D3D11_RECT crop={1,1,w-1,h-1};
  dc->RSSetViewports(1,&vp);dc->RSSetScissorRects(1,&crop);dc->RSSetState(raster.Get());
  dc->IASetInputLayout(format.Get());dc->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
  UINT stride=sizeof(Vertex),offset=0;
  dc->IASetVertexBuffers(0,1,vertices.GetAddressOf(),&stride,&offset);
  dc->VSSetShader(vs.Get(),nullptr,0);dc->PSSetShader(ps.Get(),nullptr,0);
  dc->PSSetSamplers(0,1,sampler.GetAddressOf());dc->OMSetBlendState(blend.Get(),nullptr,0xffffffff);
  dc->OMSetRenderTargets(1,rtv.GetAddressOf(),nullptr);
  return true;
 }
 bool index(Layer& l,int cols,int rows){
  if(l.indices)return cols==l.cols&&rows==l.rows;
  l.cols=cols;l.rows=rows;
  unsigned short data[4096*6];int n=0;
  for(int j=0;j<rows;j++)for(int i=0;i<cols;i++){
   int a=j*(cols+1)+i,b=a+cols+1;
   data[n++]=a;data[n++]=a+1;data[n++]=b+1;
   data[n++]=a;data[n++]=b+1;data[n++]=b;
  }
  D3D11_BUFFER_DESC d{};d.Usage=D3D11_USAGE_IMMUTABLE;d.BindFlags=D3D11_BIND_INDEX_BUFFER;
  d.ByteWidth=n*sizeof(unsigned short);D3D11_SUBRESOURCE_DATA init={data,0,0};
  return SUCCEEDED(device->CreateBuffer(&d,&init,&l.indices));
 }
 bool upload(Layer& l,const unsigned* src,int tw,int th){
  if(l.src){
   if(l.src!=src)return false;
   // Two animated patches. Keep the resource and vertex ordering stable.
   if((tw==424||tw==212)&&th==tw*384/424){
    UINT d=424/tw;
    D3D11_BOX hand={16/d,0,0,196/d,128/d,1};
    dc->UpdateSubresource(l.tex.Get(),0,&hand,src+hand.left,tw*4,0);
   }
   if((tw==1024||tw==512)&&th==tw*3/2){
    UINT d=1024/tw;
    D3D11_BOX eyes={436/d,192/d,0,620/d,328/d,1};
    dc->UpdateSubresource(l.tex.Get(),0,&eyes,src+eyes.top*tw+eyes.left,tw*4,0);
   }
   return true;
  }
  l.src=src;
  // The two wings and tail share one sample atlas.
  for(int i=0;i<cursor;++i)if(layer[i].src==src){
   l.tex=layer[i].tex;l.srv=layer[i].srv;return true;
  }
  D3D11_TEXTURE2D_DESC t{};t.Width=tw;t.Height=th;t.MipLevels=t.ArraySize=t.SampleDesc.Count=1;
  t.Format=DXGI_FORMAT_B8G8R8A8_UNORM;t.BindFlags=D3D11_BIND_SHADER_RESOURCE;
  D3D11_SUBRESOURCE_DATA init={src,UINT(tw*4),0};
  return SUCCEEDED(device->CreateTexture2D(&t,&init,&l.tex))&&
         SUCCEEDED(device->CreateShaderResourceView(l.tex.Get(),nullptr,&l.srv));
 }
};
static Batch state;
bool adapter(unsigned& vendor,unsigned& id,bool& software){
 ComPtr<IDXGIDevice> dx;
 ComPtr<IDXGIAdapter> a;
 ComPtr<IDXGIAdapter1> a1;
 DXGI_ADAPTER_DESC1 desc{};
 if(!state.device||FAILED(state.device.As(&dx))||FAILED(dx->GetAdapter(&a))||
    FAILED(a.As(&a1))||FAILED(a1->GetDesc1(&desc)))return false;
 vendor=desc.VendorId;id=desc.DeviceId;
 software=(desc.Flags&DXGI_ADAPTER_FLAG_SOFTWARE)!=0;
 return true;
}
void clear(){
 if(state.dc)state.dc->ClearState();
 state=Batch{};
}
bool start(int w,int h,bool warp){
 if(!state.device||state.w!=w||state.h!=h||state.soft!=warp){
  clear();
  if(!state.create(w,h,warp)){clear();return false;}
 }
 static const FLOAT transparent[4]={};
 state.cursor=0;state.failed=false;
 state.dc->ClearRenderTargetView(state.rtv.Get(),transparent);return true;
}
Vertex* map(int cols,int rows){
 auto& s=state;
 if(s.failed||s.cursor>=12||(cols+1)*(rows+1)>4096||
    !s.index(s.layer[s.cursor],cols,rows)){s.failed=true;return nullptr;}
 D3D11_MAPPED_SUBRESOURCE m{};
 if(FAILED(s.dc->Map(s.vertices.Get(),0,D3D11_MAP_WRITE_DISCARD,0,&m))){s.failed=true;return nullptr;}
 return static_cast<Vertex*>(m.pData);
}
void draw(const unsigned* src,int w,int h){
 auto& s=state;auto& l=s.layer[s.cursor];
 s.dc->Unmap(s.vertices.Get(),0);
 if(!s.upload(l,src,w,h)){s.failed=true;return;}
 s.dc->IASetIndexBuffer(l.indices.Get(),DXGI_FORMAT_R16_UINT,0);
 s.dc->PSSetShaderResources(0,1,l.srv.GetAddressOf());
 s.dc->DrawIndexed(6*l.rows*l.cols,0,0);++s.cursor;
}
bool finish(unsigned* dst){
 auto& s=state;if(s.failed)return false;
 s.dc->CopyResource(s.staging.Get(),s.target.Get());
 D3D11_MAPPED_SUBRESOURCE m{};
 if(FAILED(s.dc->Map(s.staging.Get(),0,D3D11_MAP_READ,0,&m)))return false;
 for(int i=0;i<s.h;++i)std::memcpy(dst+i*s.w,static_cast<unsigned char*>(m.pData)+i*m.RowPitch,s.w*4);
 s.dc->Unmap(s.staging.Get(),0);return SUCCEEDED(s.device->GetDeviceRemovedReason());
}
}
