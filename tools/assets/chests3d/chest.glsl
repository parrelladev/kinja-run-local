precision highp float; precision highp int;
uniform vec2 uRes; uniform float uLid; uniform int uFrame; uniform vec2 uOff;
out vec4 outC;
#define PI 3.14159265
// THEME: 0 couro · 1 carmesim · 2 ouro e cristal
uvec3 seed;
vec3 rnd3(){ seed=seed*1664525u+1013904223u; seed.x+=seed.y*seed.z; seed.y+=seed.z*seed.x; seed.z+=seed.x*seed.y; seed^=seed>>16u; seed.x+=seed.y*seed.z; seed.y+=seed.z*seed.x; seed.z+=seed.x*seed.y; return vec3(seed)/4294967295.; }
float h31(vec3 p){ uvec3 q=uvec3(ivec3(floor(p*8.+.5)))*uvec3(1597334673u,3812015801u,2798796415u); uint n=(q.x^q.y^q.z)*1597334673u; n^=n>>15u; n*=2246822519u; n^=n>>13u; return float(n)/4294967295.; }
float ns(vec3 x){ vec3 i=floor(x),f=fract(x); f=f*f*(3.-2.*f);
 return mix(mix(mix(h31(i),h31(i+vec3(1,0,0)),f.x),mix(h31(i+vec3(0,1,0)),h31(i+vec3(1,1,0)),f.x),f.y),mix(mix(h31(i+vec3(0,0,1)),h31(i+vec3(1,0,1)),f.x),mix(h31(i+vec3(0,1,1)),h31(i+vec3(1,1,1)),f.x),f.y),f.z); }
float smax(float a,float b,float k){ float h=max(k-abs(a-b),0.)/k; return max(a,b)+h*h*k*.25; }
float smin(float a,float b,float k){ return -smax(-a,-b,k); }
mat2 rot(float a){ float c=cos(a),s=sin(a); return mat2(c,-s,s,c); }
#if THEME==0
#define K .15
#elif THEME==1
#define K .075
#else
#define K .06
#endif
float tb(vec3 p,vec3 b,float tx,float tz,float k){
 float dx=(abs(p.x)-b.x-tx*p.y)/sqrt(1.+tx*tx), dz=(abs(p.z)-b.z-tz*p.y)/sqrt(1.+tz*tz);
 return smax(smax(dx,dz,k),abs(p.y)-b.y,k); }
float octa(vec3 p,vec3 r){ vec3 q=abs(p)/r; return (q.x+q.y+q.z-1.)/length(1./r); }
float cone(vec3 p,vec3 a,vec3 b,float r1,float r2){ vec3 ba=b-a; float t=clamp(dot(p-a,ba)/dot(ba,ba),0.,1.); return (length(p-a-ba*t)-mix(r1,r2,t))*.9; }
float ngon(vec2 p,float n,float r){ float a=atan(p.x,p.y),s=2.*PI/n; return cos(floor(.5+a/s)*s-a)*length(p)-r; }
vec2 U(vec2 a,vec2 b){ return a.x<b.x?a:b; }
// arco das alças no plano (z,y): off encolhe
float arch(vec2 q,float off,float k){ q.x=abs(q.x);
 float d=smax(dot(q-vec2(1.06,1.66),vec2(.952,-.306)),dot(q-vec2(1.06,1.66),vec2(.63,.777)),k);
 return smax(d,q.y-2.26,k)+off; }
const vec3 MC=vec3(0.,1.04,1.16);
// ids: 1 bloco principal 2 friso/trilho 3 painel 4 gema 5 aro do medalhão 6 centro 7 espinho 8 luz interna 9 pés 10 pupila
vec2 lid(vec3 p){
 vec3 a=vec3(abs(p.x),p.yz);
 float lean=.30*(p.y-1.2);
 // alças
 float w=smax(-(a.x-.37-.10*(p.y-1.2)),a.x-.98-lean,K);
 float d=smax(smax(w,arch(p.zy,0.,K*1.3),K),1.06-p.y,K);
 float hole=max(max(arch(p.zy,.32,.05),1.32-p.y),-(a.x-.86-lean));
 d=smax(d,-hole,.05);
 vec2 r=vec2(d,1.);
 // miolo
 float w2=a.x-.92;
 vec2 q=vec2(abs(p.z),p.y);
 float br=max(max(dot(q-vec2(.80,1.45),vec2(.995,-.1)),dot(q-vec2(.80,1.45),vec2(.87,.49))),max(dot(q-vec2(.55,1.86),vec2(.50,.866)),q.y-2.00));
#if THEME==0
 br=smax(smax(dot(q-vec2(.80,1.45),vec2(.995,-.1)),dot(q-vec2(.80,1.45),vec2(.87,.49)),.35),smax(dot(q-vec2(.55,1.86),vec2(.50,.866)),q.y-2.00,.35),.35);
 { vec2 f=p.xy-vec2(.10,1.16); float an=atan(f.x,f.y+.05); br-=.040*sin(an*9.+1.+.8*sin(length(f)*3.))*smoothstep(.25,.6,length(f)); }
#endif
 float m=max(max(br,w2),1.04-p.y);
 float cav=max(max(br+.10,a.x-.82),.9-p.y);
 m=max(m,-cav); r.x=max(r.x,-cav);
 r=U(r,vec2(m*.9,3.));
 // aba superior em cunha
 vec3 e=p-vec3(0,1.15,0);
 float rx=(abs(e.x)+.8*abs(e.y)-1.25)/1.25, rz=(abs(e.z)+.8*abs(e.y)-1.06)/1.25;
 float rim=smax(smax(rx,rz,K),abs(e.y)-.15,K*.8);
 rim=max(rim,-max(max(a.x-.86,abs(p.z)-.66),-1.));
 r=U(r,vec2(rim,2.));
 // base do medalhão
 vec3 c=p-MC;
 r=U(r,vec2(tb(c-vec3(0,.02,-.16),vec3(.40,.36,.12),0.,0.,K),2.));
 float t,z; 
#if THEME==0
 t=ngon(c.xy*vec2(1.,1.)-vec2(0,-.02),5.,.40);
 z=abs(c.z)-.13;
 float ring=smax(smax(t-.09,z,.13),-(t+.045),.07);
 r=U(r,vec2(ring,5.)); r=U(r,vec2(max(t-.05,abs(c.z+.08)-.045)*.85,5.));
 float g=max(max(t+.03,(t*.75+c.z-.05)*.8),-c.z-.1); g=max(g,c.z-.20);
 r=U(r,vec2(g,6.));
#elif THEME==1
 t=ngon(c.xy,8.,.43); 
 z=abs(c.z)-.14;
 float ring=smax(smax(t-.09,z+max(t-.0,0.)*.9,.05),-(t+.035),.05);
 r=U(r,vec2(ring*.85,5.)); r=U(r,vec2(max(t-.05,abs(c.z+.08)-.045)*.85,5.));
 vec3 s=c-vec3(0,0,-.02); float k0=length(s/vec3(.45,.45,.19)),k1=length(s/vec3(.2025,.2025,.0361));
 r=U(r,vec2(k0*(k0-1.)/k1*.9,6.));
#else
 vec2 dq=abs(c.xy-vec2(0,-.02)); t=(dq.x*.80+dq.y*.60)-.395; t=max(t,dq.x-.46);
 z=abs(c.z)-.15;
 float ring=smax(smax(t-.115,z+max(t+.02,0.)*1.0,.035),-(t+.03),.035);
 r=U(r,vec2(ring*.8,5.)); r=U(r,vec2(max(t-.05,abs(c.z+.08)-.045)*.85,5.));
 float g=max(max(t+.02,(t*.85+c.z-.03)*.76),-c.z-.1); g=max(g,c.z-.225);
 r=U(r,vec2(g,6.));
#endif
 // espinhos em volta do medalhão
#if THEME>0
 for(int i=0;i<3;i++){ float an=i==0?0.:(i==1?2.18:-2.18); vec3 s=c; s.xy=rot(an)*s.xy; float L=i==0?.36:.33;
  r=U(r,vec2(octa(s-vec3(0,.57,.04),vec3(.155,L,.17))-.012,7.)); }
#endif
 // gemas e rebites
 vec3 g1=a-vec3(.72,1.46,.985); g1.xy=rot(.2)*g1.xy;
 vec3 g2=a-vec3(.76,1.975,.68); g2.yz=rot(.68)*g2.yz;
#if THEME==0
 r=U(r,vec2(length(g1*vec3(1,1,1.5))*.66-.055,4.));
 // rolo de couro nas bordas das alças
 float e1=arch(p.zy,-.02,.2), rx1=a.x-.95-lean; r.x=smin(r.x,max(length(vec2(e1,rx1))-.075,1.12-p.y),.05);
#elif THEME==1
 r=U(r,vec2(octa(g1,vec3(.13,.15,.13))-.006,4.));
 float hn=9.; { vec3 A=vec3(.76,1.92,.50),B=vec3(.74,2.62,.62),C=vec3(1.40,2.70,.66),q0=A; for(int i=1;i<9;i++){ float t1=float(i)/8.; vec3 q1=mix(mix(A,B,t1),mix(B,C,t1),t1); hn=min(hn,cone(a,q0,q1,.215*(1.-(t1-.125))+.004,.215*(1.-t1)+.004)); q0=q1; } }
 r=U(r,vec2(hn,3.5));
#else
 r=U(r,vec2(octa(g1,vec3(.15,.17,.14))-.004,4.));
 r=U(r,vec2(octa(g2,vec3(.19,.15,.19))-.004,4.));
#endif
 return r; }
vec2 base(vec3 p){
 vec3 a=abs(p); a.y=p.y;
 float b=tb(p-vec3(0,.52,0),vec3(.80,.42,.62),.30,.22,.04);
 b=max(b,-tb(p-vec3(0,.72,0),vec3(.68,.5,.50),.30,.22,.04));
 vec2 r=vec2(b,3.);
 float sh=.34*(p.y-.45);
 r=U(r,vec2(tb(vec3(a.x-.79-sh,p.y-.62,a.z-.62-sh*.8),vec3(.185,.30,.165),0.,0.,K),1.));
 r=U(r,vec2(tb(vec3(a.x-.83,p.y-.27,a.z-.67),vec3(.27,.27,.25),.10,.10,K),9.));
 r=U(r,vec2(tb(vec3(p.x,p.y-.24,a.z-.72),vec3(.70,.155,.10),0.,.05,K*.8),2.));
 r=U(r,vec2(tb(vec3(a.x-.92,p.y-.24,p.z),vec3(.09,.155,.5),.05,0.,K*.8),2.));
 float rim=tb(p-vec3(0,.905,0),vec3(1.12,.095,.86),.55,.55,K*.7);
 rim=max(rim,-max(a.x-.88,a.z-.66));
 r=U(r,vec2(rim,2.));
 r=U(r,vec2(max(max(a.x-.89,a.z-.67),abs(p.y-.80)-.02),8.));
 vec3 g=vec3(a.x-.83,p.y-.29,p.z-.935), h=vec3(p.x-1.115,p.y-.29,a.z-.67);
#if THEME==0
 r=U(r,vec2(length(g*vec3(1,1,1.5))*.66-.05,4.)); r=U(r,vec2(length(h*vec3(1.5,1,1))*.66-.05,4.));
#else
 r=U(r,vec2(octa(g,vec3(.125,.14,.12))-.004,4.)); r=U(r,vec2(octa(h,vec3(.12,.14,.125))-.004,4.));
#endif
 return r; }
vec3 toLid(vec3 p){ vec3 o=vec3(0,1.02,-.90); p-=o; p.yz=rot(uLid)*p.yz; return p+o; }
vec2 map(vec3 p){ return U(base(p),lid(toLid(p))); }
vec3 nrm(vec3 p,float e){ vec2 k=vec2(1,-1); vec3 n=vec3(0); for(int i=0;i<4;i++){ vec3 s=i==0?k.xyy:(i==1?k.yyx:(i==2?k.yxy:k.xxx)); n+=s*map(p+s*e).x; } return normalize(n); }
vec2 march(vec3 o,vec3 d,float tm){ float t=.004; for(int i=0;i<190;i++){ vec2 h=map(o+d*t); if(h.x<.00015*(1.+t*.2)) return vec2(t,h.y); t+=h.x*.93; if(t>tm) break; } return vec2(-1.); }
vec3 env(vec3 d,bool spec){
 vec3 c=mix(vec3(.20,.18,.27),vec3(.60,.62,.72),smoothstep(-.5,.9,d.y));
 c=mix(c,vec3(.26,.22,.28),smoothstep(0.,-.8,d.y));
 if(spec){ // caixas de luz
  vec3 l=normalize(vec3(-.55,.72,.62)); vec3 u=normalize(cross(l,vec3(0,1,0))),v=cross(u,l); float k=dot(d,l); vec2 q=vec2(dot(d,u),dot(d,v))/max(k,.01);
  if(k>0.) c+=4.2*smoothstep(.50,.36,abs(q.x))*smoothstep(.34,.24,abs(q.y));
  c+=vec3(1.6,1.8,2.4)*smoothstep(.80,.95,dot(d,normalize(vec3(.95,.25,-.1))));
  c+=1.0*smoothstep(.12,.03,abs(d.y-.42))*smoothstep(-.1,.5,d.z)*.6;
  c*=mix(.55,1.,smoothstep(-.35,.15,d.y)); }
 return c; }
struct M{ vec3 dif; vec3 f0; float ro; float bump; vec3 em; };
vec3 S(float r,float g,float b){ return pow(vec3(r,g,b)/255.,vec3(2.2)); }
float facet(vec3 p,float s,out vec3 id){ vec3 i=floor(p*s),f=fract(p*s); float m=9.; for(int x=-1;x<2;x++)for(int y=-1;y<2;y++)for(int z=-1;z<2;z++){ vec3 g=vec3(x,y,z),o=vec3(h31(i+g),h31(i+g+31.7),h31(i+g+57.3)); vec3 r=g+o-f; float d=dot(r,r); if(d<m){m=d;id=i+g;} } return m; }
M mat(float id,vec3 p,inout vec3 n,vec3 rd,float cur){
 M m; m.em=vec3(0); m.bump=0.; m.f0=vec3(.04); m.ro=.5; float up=clamp(p.y/2.1,0.,1.); vec3 q=p.y>.0?toLid(p):p; float fr=1.-abs(dot(n,rd));
 if(id>7.5&&id<8.5){ m.dif=vec3(.8); 
#if THEME==0
  m.em=vec3(16.,10.5,4.2);
#elif THEME==1
  m.em=vec3(18.,6.,2.6);
#else
  m.em=vec3(7.,14.,18.);
#endif
  return m; }
#if THEME==0
 vec3 le=S(168.,112.,80.), ld=S(134.,84.,58.), ol=S(98.,102.,62.);
 m.f0=vec3(.022); if(id<1.5){ m.dif=le; m.ro=.62; m.bump=.8; } else if(id<2.5){ m.dif=ld; m.ro=.60; m.bump=.8; }
 else if(id<3.8){ bool top=id<3.2&&p.y>1.02; m.dif=top?S(112.,116.,72.):ol*.9; m.ro=.62; m.bump=.8; }
 else if(id<4.5){ m.dif=S(240.,160.,50.)*.8; m.f0=vec3(.12); m.ro=.12; m.em=S(255.,140.,30.)*.12; }
 else if(id<5.5){ m.dif=S(100.,58.,36.); m.ro=.5; m.bump=.7; }
 else if(id<6.5){ vec3 c=q-MC; float an=atan(c.x,c.y+.02); float k=mod(floor(.5+an/(2.*PI/5.)),5.); m.dif=mix(S(250.,158.,38.),S(214.,104.,20.),fract(k*.37)); m.dif=mix(m.dif,S(255.,196.,90.),smoothstep(.17,.2,c.z)); m.f0=vec3(.10); m.ro=.06; m.em=S(255.,130.,20.)*(.16+.35*smoothstep(.25,-.35,c.y)); }
 else { m.dif=S(96.,98.,60.); if(id>8.5) m.dif=S(166.,104.,68.); m.ro=.62; m.bump=.8; }
#elif THEME==1
 vec3 iv=S(246.,212.,158.);
 if(id<1.5){ m.dif=mix(S(96.,12.,24.),S(150.,18.,32.),smoothstep(1.1,2.2,q.y)); m.f0=vec3(.05); m.ro=.24; if(p.y<1.02) m.dif=S(96.,12.,24.); }
 else if(id<2.5){ m.dif=iv*.55; m.f0=S(250.,214.,158.)*.55; m.ro=.28; }
 else if(id<3.2){ m.dif=S(236.,24.,28.); m.f0=vec3(.035); m.ro=.22; m.em=S(255.,30.,24.)*mix(.12,.42,smoothstep(1.4,2.0,q.y)); }
 else if(id<3.8){ m.dif=mix(S(110.,4.,14.),S(255.,46.,34.),smoothstep(1.9,2.45,q.y)); m.f0=vec3(.09); m.ro=.08; m.em=S(255.,40.,20.)*.08; }
 else if(id<4.5){ m.dif=S(255.,40.,34.)*.8; m.f0=vec3(.14); m.ro=.06; m.em=S(255.,30.,20.)*.22; }
 else if(id<5.5){ m.dif=iv*.60; m.f0=S(255.,226.,172.)*.62; m.ro=.20; }
 else if(id<6.5){ vec3 c=q-MC; float sl=abs(c.x+.012*sin(c.y*6.))-.060*sqrt(max(0.,1.-pow(c.y/.33,2.))); float pu=smoothstep(.012,-.006,sl); float rr=length(c.xy/vec2(.42,.42));
   float ir=ns(vec3(atan(c.x,c.y)*9.,rr*2.,1.)); m.dif=mix(S(240.,18.,16.),S(96.,2.,10.),smoothstep(.35,1.,rr+.2*ir)); m.em=S(255.,60.,20.)*(.75*smoothstep(.35,-.45,c.y)*(1.-smoothstep(.5,1.,rr))+.12)*(1.-pu); m.em+=S(255.,90.,40.)*.5*smoothstep(.05,.0,abs(sl-.012))*(1.-pu)*(1.-rr);
   m.dif=mix(m.dif,vec3(.004,.0,.002),pu); m.f0=vec3(.05); m.ro=.03; vec2 hl=(c.xy-vec2(-.15,.19))/vec2(.055,.085); hl=rot(-.5)*hl; m.em+=vec3(2.2,1.9,1.8)*smoothstep(1.1,.7,length(hl)); m.em+=vec3(.9,.6,.5)*smoothstep(1.2,.6,length((c.xy-vec2(.17,-.18))/.03)); }
 else if(id<7.5){ m.dif=iv*.58; m.f0=S(255.,224.,170.)*.62; m.ro=.22; }
 else { m.dif=S(104.,14.,26.); m.f0=vec3(.05); m.ro=.24; }
#else
 vec3 go=S(236.,158.,26.);
 if(id<1.5||id>8.5||(id>6.5&&id<7.5)){ m.dif=go*.52; m.f0=S(255.,204.,96.)*.62; m.ro=.30; }
 else if(id<2.5){ m.dif=S(206.,126.,18.)*.52; m.f0=S(255.,190.,78.)*.58; m.ro=.30; }
 else if(id<3.8){ vec3 ci; facet(q+vec3(3.1),2.6,ci); vec3 j=vec3(h31(ci),h31(ci+7.),h31(ci+13.))-.5; n=normalize(n+j*.42); float v=h31(ci+3.);
   m.dif=mix(S(14.,60.,190.),S(24.,140.,240.),v)*.8; m.f0=vec3(.10); m.ro=.05; m.em=mix(S(10.,40.,200.)*.10,S(60.,220.,255.)*.55,v*v*v)+S(40.,170.,255.)*.16*pow(fr,1.5); }
 else if(id<4.5){ m.dif=S(70.,215.,250.)*.8; m.f0=vec3(.14); m.ro=.05; m.em=S(60.,210.,255.)*.30; }
 else if(id<5.5){ m.dif=S(255.,206.,60.)*.64; m.f0=S(255.,214.,100.)*.64; m.ro=.20; }
 else { vec3 c=q-MC-vec3(0,-.02,0); float t=c.z>.195?1.:0.; float k=(c.x>0.?1.:0.)+(c.y>0.?2.:0.); vec3 a0=k<.5?S(40.,190.,240.):(k<1.5?S(14.,110.,215.):(k<2.5?S(190.,250.,255.):S(80.,220.,250.))); if(t>.5) a0=mix(a0,vec3(.75,1.,1.),.45); m.dif=a0*.8; m.f0=vec3(.12); m.ro=.04; m.em=a0*.30; }
#endif
 float edge=smoothstep(.05,.5,cur);
 bool met=max(m.f0.g,m.f0.r)>.3;
 m.dif*=1.+edge*(met?.55:.75); m.dif=min(m.dif,vec3(.95));
 m.dif*=1.-.5*smoothstep(.08,.6,-cur);
 m.dif*=mix(.80,1.08,up);
 return m; }
vec3 bumpN(vec3 p,vec3 n,float k){ float e=.004,s=62.; vec3 q=p*s; float a=ns(q)+.5*ns(q*2.1); vec3 g=vec3(ns(q+vec3(e*s,0,0))+.5*ns((q+vec3(e*s,0,0))*2.1),ns(q+vec3(0,e*s,0))+.5*ns((q+vec3(0,e*s,0))*2.1),ns(q+vec3(0,0,e*s))+.5*ns((q+vec3(0,0,e*s))*2.1))-a; return normalize(n-k*.16*(g-n*dot(g,n))/(e*s)); }
vec3 sph(vec3 r){ float z=1.-2.*r.x,a=2.*PI*r.y,s=sqrt(max(0.,1.-z*z)); return vec3(s*cos(a),s*sin(a),z); }
void main(){
 vec2 px=gl_FragCoord.xy+uOff; seed=uvec3(px,uFrame*7919+3); rnd3();
 vec2 u=(px+rnd3().xy-.5)/uRes*2.-1.;
 float ya=.46,el=.21; vec3 ta=vec3(0.02,CY,0.); vec3 f=vec3(sin(ya)*cos(el),sin(el),cos(ya)*cos(el)); vec3 ro=ta+f*6.4; vec3 w=-f,ri=normalize(cross(w,vec3(0,1,0))),up=cross(ri,w);
 vec3 rd=normalize(w*FL+ri*u.x+up*u.y);
 vec3 col=vec3(0),th=vec3(1); float al=0.; bool spec=true;
 vec3 sun=normalize(vec3(-.42,.80,.62));
 for(int b=0;b<4;b++){
  vec2 h=march(ro,rd,b==0?16.:5.);
  if(h.x<0.){ if(b>0) col+=th*env(rd,spec); break; }
  if(b==0) al=1.;
  vec3 p=ro+rd*h.x; vec3 n=nrm(p,.0022); float cur=0.;
  if(b==0){ float e=.03; cur=(map(p+n*0.-n*e).x+e)*0.; vec3 n2=nrm(p,.028); vec3 t1=normalize(cross(n,abs(n.y)<.9?vec3(0,1,0):vec3(1,0,0))),t2=cross(n,t1); float s=0.; s+=map(p+t1*e).x+map(p-t1*e).x+map(p+t2*e).x+map(p-t2*e).x; cur=clamp(s/e*.9,-1.,1.); }
  if(dot(n,rd)>0.) n=-n;
  M m=mat(h.y,p,n,rd,cur); if(m.bump>0.&&b==0) n=bumpN(p,n,m.bump);
  if(dot(n,rd)>-.02) n=normalize(n-rd*(dot(n,rd)+.03));
  if(b==0||spec) col+=th*m.em; else col+=th*m.em*.6;
  float c5=pow(clamp(1.+dot(n,rd),0.,1.),5.); vec3 F=m.f0+(vec3(max(.0,1.-m.ro*1.3))-m.f0)*c5*.7; F=max(F,m.f0); float ps=clamp(max(F.r,max(F.g,F.b)),.12,.8);
  vec3 r=rnd3(),r2=rnd3(); ro=p+n*.006;
  if(r.z<ps){ vec3 pr=reflect(rd,n); rd=normalize(pr+m.ro*m.ro*1.5*sph(r2)*r.x); if(dot(rd,n)<=.01) rd=pr; th*=F/ps; spec=true; }
  else { th*=m.dif/(1.-ps); vec3 l=normalize(sun+.22*sph(r2)); float nl=dot(n,l); if(nl>0.&&march(ro,l,5.).x<0.) col+=th*nl*vec3(1.55,1.47,1.36); rd=normalize(n+sph(rnd3())*.999); spec=false; }
  if(max(th.r,max(th.g,th.b))<.02) break;
 }
 col=min(col,vec3(20.));
 outC=vec4(col*al,al);
}
