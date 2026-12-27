/* Seam-free local knee motion on one complete, independently painted leg texture.
   This is 2D articulation ONLY: no new hidden pixels and no 3D turn are synthesized.
   Source may include a fully authored thigh/knee/shin/boot. Rotation is applied only
   below knee, with a C^1 joint band. Hip motion remains a separate manifest group.
   Both the browser's Canvas and Node Canvas can run the same module. */
const BaiLegDeform = (() => {
  const cache = new WeakMap();
  const clamp=(x,a,b)=>Math.max(a,Math.min(b,x));
  const smooth=t=>{t=clamp(t,0,1);return t*t*(3-2*t);};
  function weight(y,kneeY,halfBand){ return smooth((y-kneeY+halfBand)/(2*halfBand)); }
  function forward(x,y,knee,halfBand,theta) {
    const a=theta*weight(y,knee[1],halfBand), c=Math.cos(a),s=Math.sin(a),
      u=x-knee[0],v=y-knee[1];
    return [knee[0]+c*u-s*v,knee[1]+s*u+c*v];
  }
  // For a fixed output pixel, source y obeys v = -sin(theta*w(v))*dx + cos(...)*dy.
  // Since only the small band is nonrigid, most pixels use a closed-form solution.
  // Newton on the remaining band is bounded and followed by a residual check.
  function inverse(x,y,knee,halfBand,theta) {
    const X=x-knee[0], Y=y-knee[1],c=Math.cos(theta),s=Math.sin(theta);
    if(Y<=-halfBand) {
      // strict inverse of static thigh; verify a competing bent solution does not matter,
      // because accepted source configurations have monotonic band map/no folds.
      return [x,y];
    }
    let v=-s*X+c*Y;
    if(v>=halfBand)return [knee[0]+c*X+s*Y,knee[1]+v];
    v=clamp(v,-halfBand,halfBand);
    for(let i=0;i<7;i++){
      const t=clamp((v+halfBand)/(2*halfBand),0,1),
        a=theta*t*t*(3-2*t), C=Math.cos(a),S=Math.sin(a),
        f=v+S*X-C*Y, d=1+(C*X+S*Y)*theta*3*t*(1-t)/halfBand;
      if(Math.abs(f)<1e-4)break;
      if(d<.15)return null;
      v=clamp(v-f/d,-halfBand,halfBand);
    }
    const a=theta*smooth((v+halfBand)/(2*halfBand)), C=Math.cos(a),S=Math.sin(a);
    if(Math.abs(v+S*X-C*Y)>.15)return null;
    return [knee[0]+C*X+S*Y,knee[1]+v];
  }
  function getTexture(rig,layer,newCanvas,scale) {
    const im=rig.images.get(layer.file);
    if(!im)throw Error('missing authored leg image '+layer.file);
    const w=layer.size?.[0]||im.width,h=layer.size?.[1]||im.height,
      nx=Math.max(1,Math.round(w*scale)),ny=Math.max(1,Math.round(h*scale));
    let o=cache.get(layer);
    if(o?.nx===nx&&o?.ny===ny&&o.im===im)return o;
    const tex=newCanvas(nx,ny),ctx=tex.getContext('2d',{willReadFrequently:true});
    ctx.imageSmoothingEnabled=true;ctx.imageSmoothingQuality='high';
    ctx.drawImage(im,0,0,nx,ny);
    const rgba=ctx.getImageData(0,0,nx,ny).data,
      premul=new Float32Array(rgba.length);
    for(let i=0;i<rgba.length;i+=4){
      const a=rgba[i+3]/255;
      premul[i]=rgba[i]*a;premul[i+1]=rgba[i+1]*a;premul[i+2]=rgba[i+2]*a;premul[i+3]=rgba[i+3];
    }
    o={im,w,h,nx,ny,sx:nx/w,sy:ny/h,premul,output:newCanvas(1,1)};cache.set(layer,o);return o;
  }
  function bounding(w,h,knee,halfBand,theta) {
    let minX=Infinity,minY=Infinity,maxX=-Infinity,maxY=-Infinity;
    // extrema at one horizontal edge for each source y; sample fine in joint region,
    // plus exact outside-band endpoints. 4px conservative padding prevents clipping.
    let ys=[0,h,clamp(knee[1]-halfBand,0,h),clamp(knee[1]+halfBand,0,h)];
    for(let i=0;i<=24;i++)ys.push(clamp(knee[1]-halfBand+2*halfBand*i/24,0,h));
    for(let y of ys)for(let x of [0,w]){
      const p=forward(x,y,knee,halfBand,theta);
      minX=Math.min(minX,p[0]);minY=Math.min(minY,p[1]);maxX=Math.max(maxX,p[0]);maxY=Math.max(maxY,p[1]);
    }
    return [Math.floor(minX)-4,Math.floor(minY)-4,Math.ceil(maxX)+4,Math.ceil(maxY)+4];
  }
  function draw(rig,ctx,layer,params,newCanvas){
    const bend=layer.bend||{},o=layer.origin||[0,0],knee=bend.knee;
    if(!knee||!(bend.halfBand>0))throw Error('legBend requires knee and positive band: '+layer.id);
    let deg=0;for(const [k,c] of Object.entries(bend.rotate||{}))deg+=(params[k]||0)*c;
    let theta=clamp(deg,-(bend.limit||12),bend.limit||12)*Math.PI/180;
    if(Math.abs(theta)<.00005){rig.drawImage(ctx,layer);return;}
    const m=ctx.getTransform(),scale=clamp(Math.hypot(m.a,m.b),.25,bend.maxSampleScale||1.45),t=getTexture(rig,layer,newCanvas,Math.max(scale,Math.min(1,scale*1.6)));
    // Use one consistent floating canonical coordinate system despite integer raster rounding.
    const k=[(knee[0]-o[0]),(knee[1]-o[1])],hb=bend.halfBand;
    // Tail can bend along x; swapping the axes reflects handedness, hence -theta.
    const horizontal=bend.axis==='x',kk=horizontal?[k[1],k[0]]:k;
    const bounds=horizontal?bounding(t.h,t.w,kk,hb,-theta):bounding(t.w,t.h,k,hb,theta);
    const [x0,y0,x1,y1]=horizontal?[bounds[1],bounds[0],bounds[3],bounds[2]]:bounds;
    const w=Math.max(1,Math.ceil((x1-x0)*scale)),h=Math.max(1,Math.ceil((y1-y0)*scale));
    if(t.output.width!==w||t.output.height!==h){t.output.width=w;t.output.height=h;}
    const oc=t.output.getContext('2d'),id=oc.createImageData(w,h),dst=id.data,src=t.premul,sw=t.nx,sh=t.ny;
    let inverseFails=0;
    for(let y=0;y<h;y++)for(let x=0;x<w;x++){
      const qx=x0+(x+.5)/scale,qy=y0+(y+.5)/scale;
      let p=horizontal?inverse(qy,qx,kk,hb,-theta):inverse(qx,qy,k,hb,theta);
      if(!p){inverseFails++;continue;}
      if(horizontal)p=[p[1],p[0]];
      const fx=p[0]*t.sx-.5,fy=p[1]*t.sy-.5,ix=Math.floor(fx),iy=Math.floor(fy),
        ax=fx-ix,ay=fy-iy,dx=(y*w+x)*4;
      if(ix>=sw||iy>=sh||ix< -1||iy< -1)continue;
      let A=0,R=0,G=0,B=0;
      for(let j=0;j<2;j++)for(let i=0;i<2;i++){
        const sx=ix+i,sy=iy+j;
        if(sx<0||sy<0||sx>=sw||sy>=sh)continue;
        const wt=(i?ax:1-ax)*(j?ay:1-ay),si=(sy*sw+sx)*4;
        R+=wt*src[si];G+=wt*src[si+1];B+=wt*src[si+2];A+=wt*src[si+3];
      }
      if(A>.001){dst[dx]=255*R/A;dst[dx+1]=255*G/A;dst[dx+2]=255*B/A;dst[dx+3]=A;}
    }
    oc.putImageData(id,0,0);
    ctx.drawImage(t.output,o[0]+x0,o[1]+y0,w/scale,h/scale);
    rig.stats.draws++;
    // Nonzero count can be outside paint; diagnostic only. An actual inverse failure
    // through opaque silhouette must be checked in real pose images, not hand-waved.
    rig.stats.legInverseFails=(rig.stats.legInverseFails||0)+inverseFails;
  }
  return {draw,forward,inverse,weight,bounding};
})();
if(typeof module!=='undefined'&&module.exports)module.exports=BaiLegDeform;
