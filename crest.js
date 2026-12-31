// A sculpted relief from the menu atlas. GGX highlights are evaluated in linear light.
function drawCrest(h){
 const canvas=document.querySelector('#crest canvas'),image=new Image()
 let measure,stopped=false,frame,release=()=>{},x=0,y=0
 // Centre each sigil on its actual metalwork, independently of the menu columns.
 const [cx,cy,radius]=[[219,368,201],[1036,370,202],[622,374,184],[1450,358,192],[256,256,206]][h]
 image.onload=()=>{
  if(stopped)return
  const tile=document.createElement('canvas')
  tile.width=tile.height=512
  const ctx=tile.getContext('2d')
  if(h===4)ctx.drawImage(image,55,55,402,402)
  else ctx.drawImage(image,256-cx,256-cy)
  // Keep the metal untouched. Tint only the cool nebula in the imperial atlas
  // before sharing the tile between WebGL, the still image and full screen.
  if(h===3){
   const pixels=ctx.getImageData(0,0,512,512),c=pixels.data
   for(let i=0;i<c.length;i+=4){
    const blue=c[i+2],mix=Math.min(1,Math.max(0,(blue-c[i+1]-1)/16))
    if(!mix)continue
    const light=Math.max(c[i],blue)
    c[i]+=(light-c[i])*mix
    c[i+1]+=(light*.64-c[i+1])*mix
    c[i+2]+=(light*.19-blue)*mix
   }
   ctx.putImageData(pixels,0,0)
  }
  // Feather the original nebula, keeping the metal at the outer tips opaque.
  // The same texture feeds WebGL, the static fallback and the photo viewer.
  const mask=ctx.createRadialGradient(256,256,radius-10,256,256,radius+8)
  mask.addColorStop(0,'#fff')
  mask.addColorStop(1,'transparent')
  ctx.globalCompositeOperation='destination-in'
  ctx.fillStyle=mask
  ctx.fillRect(0,0,512,512)
  ctx.globalCompositeOperation='source-over'
  const button=document.querySelector("#crest")
  const portrait={img:h===4?image.src:tile.toDataURL(),title:canvas.getAttribute("aria-label")}
  const openCrest=()=>openPhoto(0,button,[portrait])
  button.onclick=openCrest
  const startZoom=189.2,maxZoom=203.2
  let zoom=startZoom,scale=startZoom/100
  // Only constrain the projected disk when it reaches a layout boundary.
  function fit(){
    if(!button.isConnected)return
    const r=button.getBoundingClientRect(), hero=button.closest('.hero').getBoundingClientRect()
    const mid=r.top+r.height/2
    const lead=button.closest('.hero').querySelector('.lead').getBoundingClientRect()
    const center=r.left+r.width/2
    const stacked=lead.top>mid
    // A circle can extend alongside the compact deck without covering it.
    // Keep the vertical tips and their soft edge inside the hero at full tilt.
    const dockEdge=innerWidth/2+125
    const dockDistance=Math.hypot(Math.max(0,center-dockEdge),hero.bottom-mid-54)
    const vertical=Math.min(mid-hero.top,hero.bottom-mid,stacked?lead.top-mid:Infinity)
    const horizontal=Math.min(center-hero.left,hero.right-center,stacked?Infinity:center-lead.right)
    const room=Math.min((vertical-3)/1.052,(horizontal-2)/1.03,(dockDistance-3)/1.052)
    const limit=room*100*512/(r.width*radius)
    button.style.setProperty('--edge-fit',Math.max(0,Math.min(1,limit/zoom)))
  }
  function changeZoom(value){
    zoom=Math.min(maxZoom,Math.max(startZoom,value))
    button.dataset.zoom=zoom
    fit()
    button.style.setProperty('--crest-scale',zoom/100)
    const flat=button.querySelector('img')
    if(flat)flat.style.transform='scale('+zoom/100+')'
  }
  changeZoom(startZoom)
  measure=new ResizeObserver(fit)
  measure.observe(button)
  measure.observe(button.closest(".hero"))
  button.addEventListener('wheel',e=>{
    // Downward wheel events always belong to the page, even after zooming in.
    if(e.deltaY>=0||window.scrollY>0||e.ctrlKey||e.metaKey||zoom===maxZoom)return
    e.preventDefault()
    changeZoom(zoom+(e.deltaMode===0&&-e.deltaY<30?1:5))
  },{passive:false})
  button.addEventListener('keydown',e=>{
    if(!e.ctrlKey&&!e.metaKey&&['+','='].includes(e.key)){
      e.preventDefault();changeZoom(zoom+5);return
    }
    if(e.key==='Home'){e.preventDefault();changeZoom(startZoom)}
  })
  const gl=canvas.getContext('webgl2',{alpha:true,antialias:true})
  function fallback(){
    const el=document.createElement('img')
    el.src=tile.toDataURL()
    el.alt=canvas.getAttribute('aria-label')
    canvas.replaceWith(el);changeZoom(zoom)
  }
  if(!gl)return fallback()
  const program=gl.createProgram()
  function shader(type,code){
   const obj=gl.createShader(type)
   gl.shaderSource(obj,'#version 300 es\nprecision highp float;\nuniform sampler2D paint;uniform mat3 rotation;uniform float zoom;uniform float phase;\n'+code)
   gl.compileShader(obj)
   if(!gl.getShaderParameter(obj,gl.COMPILE_STATUS))throw Error(gl.getShaderInfoLog(obj))
   gl.attachShader(program,obj)
   gl.deleteShader(obj)
  }
  // Raised forms in the atlas, specified by centre, two radii (pixels) and
  // height (model units). Negative heights recess the sockets under the brow.
  const forms=[
    // Eagle: breast, head, hooked beak and the two shoulders.
    [[220,348,70,112,.072],[207,282,74,51,.082],[170,282,40,25,.032],
     [143,359,82,59,.033],[297,359,82,59,.033]],
    // Ram: skull, bridge of the nose, muzzle and curled horns.
    [[1036,338,90,115,.078],[1036,378,43,99,.047],[1036,419,44,44,.042],
     [960,263,84,65,.068],[1112,263,84,65,.068],
     [901,384,60,78,.047],[1171,384,60,78,.047]],
    // Cobra: hood, forehead, projecting snout, neck and front coil.
    [[666,303,114,95,.052],[579,271,89,53,.083],[540,288,45,31,.035],
     [636,361,60,126,.058],[604,479,118,49,.049]],
    // Lion: mane, face, muzzle, cheekbones and eye sockets.
    [[1450,349,125,143,.047],[1450,325,91,88,.066],[1450,347,48,52,.057],
     [1417,357,39,42,.023],[1483,357,39,42,.023],
     [1424,311,26,19,-.014],[1476,311,26,19,-.014]],
    [[256,256,51,51,.072],[256,256,130,130,.032]]
  ][h]
  const profile=forms.map(([x,y,rx,ry,z])=>
    `raiseForm(xy,vec2(${x-cx}.,${cy-y}.),vec2(${rx}.,${ry}.),${z},height,slope);`
  ).join('\n')
  try{
   shader(gl.VERTEX_SHADER,`
   out vec2 uv;out vec3 pos;out vec2 slope;
   // The height and its derivative vanish together at each ellipse boundary.
   void raiseForm(vec2 p,vec2 center,vec2 radii,float amount,inout float z,inout vec2 normalXY){
    vec2 local=(p*256.-center)/radii;
    float w=max(1.-dot(local,local),0.);
    z+=amount*w*w;
    normalXY+=1024.*amount*w*local/radii;
   }
   void main(){
    int k=gl_VertexID%6,cell=gl_VertexID/6;
    uv=(vec2(cell%96,cell/96)+vec2(k==1||k==2||k==4?1.:0.,k==2||k==4||k==5?1.:0.))/96.;
    // Low-frequency relief keeps enamel edges continuous at steep angles.
    vec3 c=textureLod(paint,uv,3.9).rgb;
    vec2 xy=(uv-.5)*vec2(2.,-2.);
    // Raise the centre while keeping the feathered rim close to its old depth.
    // The negative height gradient gives the lighting the same curved profile.
    const float crown=.174, taper=.45;
    float r2=min(dot(xy,xy),1.);
    float dome=crown*(1.-r2)*(1.-taper*r2);
    slope=2.*crown*(1.+taper-2.*taper*r2)*xy;
    float relief=.03224*smoothstep(.025,.52,dot(c,vec3(.3,.6,.1)));
    float height=dome+relief;
    ${profile}
    pos=rotation*vec3(xy,height);
    gl_Position=vec4(pos.xy*zoom/1.74,-pos.z*.54,1.-.25*pos.z);
   }`)
   shader(gl.FRAGMENT_SHADER,`
   in vec2 uv;in vec3 pos;in vec2 slope;out vec4 color;
   float heightAt(vec2 p){return dot(texture(paint,p).rgb,vec3(.299,.587,.114));}
   void main(){
    vec3 c=texture(paint,uv).rgb;
    float edge=texture(paint,uv).a;
    if(edge<.002)discard;
    float m=smoothstep(.15,.42,max(c.r,max(c.g,c.b)));
    vec2 d=vec2(.004,0.);
    vec2 grad=vec2(heightAt(uv-d)-heightAt(uv+d),heightAt(uv+d.yx)-heightAt(uv-d.yx));
    vec3 N=normalize(rotation*vec3(grad*1.42+slope,1.));
    vec3 L=normalize(vec3(.55+.54*sin(phase),.45+.28*cos(phase),1.));
    vec3 V=normalize(vec3(-pos.xy,3.333/zoom-pos.z)),H=normalize(L+V);
    float nv=max(dot(N,V),.001),nl=max(dot(N,L),.001),nh=max(dot(N,H),.001);
    float a2=.026,den=nh*nh*(a2-1.)+1.;
    float D=a2/(3.14159*den*den),k=.16;
    float G=nv/(nv*(1.-k)+k)*nl/(nl*(1.-k)+k);
    vec3 base=pow(c,vec3(2.2)),F0=mix(vec3(.04),base,.83);
    vec3 F=F0+(1.-F0)*pow(1.-clamp(dot(V,H),0.,1.),5.);
    vec3 sun=vec3(1.,.78,.48);
    vec3 sky=vec3(.52,.74,1.);
    float rim=pow(1.-nv,3.);
    float fill=pow(max(0.,dot(N,normalize(V+normalize(vec3(-1.,.25,.52))))),18.);
    // A long bright source crosses the bevels as the viewing angle changes.
    vec3 reflected=reflect(-V,N);
    float stripe=dot(reflected,normalize(vec3(.93,.37,0.)))-.92*sin(phase*.76);
    float sheen=exp(-56.*stripe*stripe)*smoothstep(.03,.52,reflected.z);
    vec3 lit=base*(.68+.42*nl*sun)+m*(1.28*sun*D*G*F/(4.*nv)
        +sky*F0*(.62*fill+.68*rim)+sheen*(.94*F+.075)*vec3(1.,.93,.72));
    // Smoothly roll off the brightest glints, preserving the colour of the enamel.
    lit=min(lit,vec3(.72))+.28*(1.-exp(-max(lit-.72,vec3(0.))/.28));
    // Subdue the space background without folding a rectangular cut into the rim.
    edge*=smoothstep(.012,.175,dot(c,vec3(.3,.6,.1)));
    color=vec4(pow(lit,vec3(1./2.2))*edge,edge);
   }`)
   gl.linkProgram(program)
   if(!gl.getProgramParameter(program,gl.LINK_STATUS))throw Error(gl.getProgramInfoLog(program))
  }catch(e){console.warn(e);return fallback()}
  gl.useProgram(program)
  const texture=gl.createTexture()
  gl.bindTexture(gl.TEXTURE_2D,texture)
  gl.texImage2D(gl.TEXTURE_2D,0,gl.RGBA,gl.RGBA,gl.UNSIGNED_BYTE,tile)
  gl.generateMipmap(gl.TEXTURE_2D)
  const u=gl.getUniformLocation(program,'rotation')
  const zoomUniform=gl.getUniformLocation(program,'zoom'),phase=gl.getUniformLocation(program,'phase')
  const still=matchMedia('(prefers-reduced-motion:reduce)').matches
  const rad=Math.PI/180, yawMax=25.2*rad, pitchMax=19.2*rad
  const limit=v=>Math.max(-1,Math.min(1,v))
  let manual=false,drag=null,moved=false,last=-1e4,yaw=0,pitch=0
  function aim(e){
    const r=button.getBoundingClientRect()
    x=limit(((e.clientX-r.left)/r.width-.5)/.34)*yawMax
    y=limit((.5-(e.clientY-r.top)/r.height)/.34)*pitchMax
    manual=true
  }
  function reset(){x=y=0;manual=false}
  button.setAttribute('aria-description','Поворот — мишею або стрілками. Наближення — колесом угору або клавішею +. Колесо вниз прокручує сторінку. Home повертає герб у центр і відновлює '+startZoom.toLocaleString("uk-UA")+'%.')
  button.onpointerdown=e=>{
    if(!e.isPrimary||e.button!==0)return
    drag=[e.clientX,e.clientY];moved=false
    button.setPointerCapture(e.pointerId)
    aim(e)
  }
  button.onpointermove=e=>{
    if(!e.isPrimary)return
    if(drag&&Math.hypot(e.clientX-drag[0],e.clientY-drag[1])>6)moved=true
    if(drag||!still)aim(e)
  }
  button.onpointerup=e=>{
    if(!e.isPrimary)return
    drag=null
    if(e.pointerType==='touch'||!button.matches(':hover'))reset()
  }
  button.onpointercancel=()=>{drag=null;reset()}
  button.onpointerleave=()=>{if(!drag)reset()}
  button.onclick=e=>{if(moved&&e.detail){e.stopPropagation();moved=false;return}openCrest()}
  button.onkeydown=e=>{
    if(!['ArrowLeft','ArrowRight','ArrowUp','ArrowDown','Home'].includes(e.key))return
    e.preventDefault()
    manual=true
    if(e.key==='Home'){x=y=0;return}
    x=limit(x/yawMax+((e.key==='ArrowRight')-(e.key==='ArrowLeft'))/4)*yawMax
    y=limit(y/pitchMax+((e.key==='ArrowUp')-(e.key==='ArrowDown'))/4)*pitchMax
  }
  button.onblur=reset
  gl.enable(gl.DEPTH_TEST)
  function paint(t){
   if(stopped)return
   frame=requestAnimationFrame(paint)
   if(t-last<(manual?16:33)||button.getBoundingClientRect().bottom<0||document.querySelector('dialog[open]'))return
   const dt=Math.max(0,t-last)
   const size=Math.min(2048,Math.round(canvas.clientWidth*devicePixelRatio))
   const tx=manual||still?x:.057*Math.sin(t*.0008),ty=manual||still?y:.0312*Math.cos(t*.0006)
   if(still&&last>=0&&canvas.width===size&&Math.abs(tx-yaw)+Math.abs(ty-pitch)+Math.abs(zoom/100-scale)<.0003)return
   const a=still?1:1-Math.exp(-dt/78)
   yaw+=(tx-yaw)*a;pitch+=(ty-pitch)*a
   scale+=(zoom/100-scale)*a
   last=t
   if(canvas.width!==size){canvas.width=canvas.height=size;gl.viewport(0,0,size,size)}
   gl.clear(gl.COLOR_BUFFER_BIT|gl.DEPTH_BUFFER_BIT)
   // Right-handed yaw around Y, then elevation about local X. Column-major.
   const c=Math.cos(yaw),s=Math.sin(yaw),v=Math.cos(pitch),w=Math.sin(pitch)
   gl.uniformMatrix3fv(u,false,[c,0,-s, -s*w,v,-c*w, s*v,w,c*v])
   gl.uniform1f(zoomUniform,scale)
   gl.uniform1f(phase,(still?.5:t*.00094)+yaw*1.45-pitch*.6)
   gl.drawArrays(gl.TRIANGLES,0,96*96*6)
  }
  release=()=>{gl.deleteTexture(texture);gl.deleteProgram(program);gl.getExtension('WEBGL_lose_context')?.loseContext()}
  paint(0)
 }
 image.src=h===4?'art/fremen/crest.webp':atlas
 return ()=>{stopped=true;measure?.disconnect();cancelAnimationFrame(frame);release()}
}
