#pragma once
// Check both triangles of every cell in the production sleeve grid,
// including the transparent gutter. Exercise early clicks as well as
// full extension and the withdrawal/hover/comfort combinations.
static bool sleeveCheck(){
 float minimum=10000;int reversed=0;
 for(int i=0;i<=80;++i)for(int k=0;k<6;++k){
  float a=k==0?i*18.5f:k==1?425.f:k==2?820.f:1480.f;
  float r=k>0&&k<=3?i*20.f:-1000.f;
  moon::Offering o{};
  o.pose(i*109.f,a,r,-.7f,.3f);
  o.perform(a,r,k==4?.61f:0.f,k==4?.9f:0.f,k==5?i*15.f:-1000.f,k==4?i*38.f:0.f);
  moon::V joint=o.body({314,567}),grid[2][37]{};
  for(int y=0;y<=28;++y)for(int x=0;x<=36;++x){
   auto row=grid[y&1],prev=grid[1-(y&1)];
   row[x]=o.arm({424.f*x/36,304+384.f*y/28},joint);
   if(!x||!y)continue;
   auto check=[&](moon::V a,moon::V b,moon::V c){
    auto u=b-a,v=c-a;
    float det=u.x*v.y-u.y*v.x;
    if(det<minimum)minimum=det;
    if(det<=0)++reversed;
   };
   check(prev[x-1],prev[x],row[x]);
   check(prev[x-1],row[x],row[x-1]);
  }
 }
 fprintf(stderr,"Sleeve: %d triangles, %d reversed, minimum determinant %.3f\n",81*6*36*28*2,reversed,minimum);
 return minimum>0;
}
