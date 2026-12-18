#include "core.hpp"
#include <GLES3/gl3.h>
#include <emscripten.h>
#include <emscripten/html5.h>
#include <cstdio>
using namespace racing;
struct M {float v[16]{};};
M identity(){M m;for(int i=0;i<4;i++)m.v[i*5]=1;return m;}
M mul(M a,M b){M c;for(int i=0;i<4;i++)for(int j=0;j<4;j++)for(int k=0;k<4;k++)c.v[j*4+i]+=a.v[k*4+i]*b.v[j*4+k];return c;}
V cross(V a,V b){return{a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
M camera(V eye,V target){V f=norm(target-eye),s=norm(cross(f,{0,1,0})),u=cross(s,f);M m=identity();m.v[0]=s.x;m.v[4]=s.y;m.v[8]=s.z;m.v[1]=u.x;m.v[5]=u.y;m.v[9]=u.z;m.v[2]=-f.x;m.v[6]=-f.y;m.v[10]=-f.z;m.v[12]=-dot(s,eye);m.v[13]=-dot(u,eye);m.v[14]=dot(f,eye);return m;}
M perspective(float aspect){M m;float f=1/std::tan(.57f);m.v[0]=f/aspect;m.v[5]=f;m.v[10]=-1.001f;m.v[11]=-1;m.v[14]=-.2001f;return m;}
M transform(V p,float yaw,float scale=1){M m=identity();m.v[0]=std::cos(yaw)*scale;m.v[2]=-std::sin(yaw)*scale;m.v[8]=std::sin(yaw)*scale;m.v[10]=std::cos(yaw)*scale;m.v[5]=scale;m.v[12]=p.x;m.v[13]=p.y;m.v[14]=p.z;return m;}
struct Vertex{V p,n,c;};
struct Mesh {
 std::vector<Vertex> v;GLuint vao=0,vbo=0;
 void tri(V a,V b,V c,V color){V n=norm(cross(b-a,c-a));v.push_back({a,n,color});v.push_back({b,n,color});v.push_back({c,n,color});}
 void quad(V a,V b,V c,V d,V color){tri(a,b,c,color);tri(a,c,d,color);}
 void box(V p,V size,V color,float yaw=0){V q[8];for(int i=0;i<8;i++){V a{(i&1?.5f:-.5f)*size.x,(i&2?.5f:-.5f)*size.y,(i&4?.5f:-.5f)*size.z};q[i]=p+V{a.x*std::cos(yaw)+a.z*std::sin(yaw),a.y,-a.x*std::sin(yaw)+a.z*std::cos(yaw)};}quad(q[0],q[4],q[6],q[2],color);quad(q[5],q[1],q[3],q[7],color);quad(q[2],q[6],q[7],q[3],color);quad(q[4],q[0],q[1],q[5],color);quad(q[1],q[0],q[2],q[3],color);quad(q[4],q[5],q[7],q[6],color);}
 void wheel(V p,float radius,float width,V color){for(int i=0;i<12;i++){float a=i*2*pi/12,b=(i+1)*2*pi/12;V x{0,std::sin(a)*radius,std::cos(a)*radius},y{0,std::sin(b)*radius,std::cos(b)*radius};quad(p+x+V{-width/2,0,0},p+y+V{-width/2,0,0},p+y+V{width/2,0,0},p+x+V{width/2,0,0},color);tri(p+V{width/2,0,0},p+x+V{width/2,0,0},p+y+V{width/2,0,0},color*.7f);tri(p+V{-width/2,0,0},p+y+V{-width/2,0,0},p+x+V{-width/2,0,0},color*.7f);}}
 void release(){if(vao)glDeleteVertexArrays(1,&vao);if(vbo)glDeleteBuffers(1,&vbo);vao=vbo=0;v.clear();}
 void upload(){glGenVertexArrays(1,&vao);glBindVertexArray(vao);glGenBuffers(1,&vbo);glBindBuffer(GL_ARRAY_BUFFER,vbo);glBufferData(GL_ARRAY_BUFFER,v.size()*sizeof(Vertex),v.data(),GL_STATIC_DRAW);for(int i=0;i<3;i++){glEnableVertexAttribArray(i);glVertexAttribPointer(i,3,GL_FLOAT,GL_FALSE,sizeof(Vertex),(void*)(i*sizeof(V)));}}
};
Track track;Mesh world,vehicles[3],cube,orb,bolt,wheelMesh,shadow;GLuint program;GLint vpLoc,modelLoc,eyeLoc,glowLoc;int selected=0,phase=0,ownId=0;float timeNow=0;
struct Display {int id=0,model=0;V p,target;float yaw=0,targetYaw=0,speed=0,boost=0,shield=0,charge=0,hit=0,wheelAngle=0;};
std::vector<Display> cars;std::array<float,12> cooldown{};std::vector<Shot> bullets;
void buildVehicle(Mesh &m,int kind){
 V color=kind==0?V{1,.65f,.08f}:kind==1?V{.08f,.66f,.78f}:V{.85f,.23f,.13f};V dark{.09f,.13f,.18f},glass{.25f,.68f,.78f},metal{.55f,.59f,.61f};
 m.box({0,.7f,0},{2,.35f,3.9f},dark);m.box({0,1.05f,.5f},{2.1f,.55f,2.8f},color);m.box({0,1.9f,.75f},{1.8f,1.4f,1.6f},color);m.box({0,2.05f,1.56f},{1.5f,.65f,.04f},glass);m.box({0,2.52f,.75f},{1.96f,.13f,1.85f},color*.8f);
 for(float side:{-1.f,1.f}){m.box({side*.915f,2.05f,.7f},{.03f,.62f,1.18f},glass);m.box({side*1.12f,1.83f,1.3f},{.24f,.3f,.2f},metal);m.box({side*.72f,1.12f,1.98f},{.35f,.25f,.05f},{1,.95f,.6f});m.box({side*.73f,.95f,-1.98f},{.28f,.2f,.06f},{.9f,.07f,.03f});}
 m.box({0,.78f,2.03f},{2.15f,.2f,.2f},metal);m.box({0,1.23f,2},{.8f,.37f,.06f},dark);for(int i=0;i<4;i++)m.box({-.3f+i*.2f,1.24f,2.04f},{.05f,.28f,.03f},metal);
 if(kind==0){m.box({0,1.25f,-.85f},{1.8f,.5f,1.25f},color);m.box({0,2,-1},{.45f,1.6f,.5f},color);m.box({0,2.8f,-.1f},{.45f,.4f,2.7f},color);m.box({0,2.17f,1.25f},{.07f,.9f,.07f},dark);m.box({.12f,1.73f,1.25f},{.3f,.1f,.14f},metal);for(int i=0;i<3;i++)m.box({0,2.8f,-.85f+i*.4f},{.47f,.42f,.12f},dark);}
 if(kind==1){m.box({0,1.65f,-1.45f},{2.05f,1.55f,1.35f},{.82f,.83f,.72f});m.box({0,1.7f,-2.14f},{1.9f,1.35f,.05f},color);for(float x:{-.97f,.97f})for(int i=0;i<5;i++)m.box({x,1.7f,-1.95f+i*.25f},{.08f,1.35f,.07f},metal);m.box({.86f,2.3f,-.08f},{.15f,1,.15f},metal);}
 if(kind==2){m.box({0,1.5f,-1.05f},{2.3f,.35f,1.9f},color);m.box({-1.04f,1.97f,-1.1f},{.22f,.75f,1.9f},color);m.box({1.04f,1.97f,-1.1f},{.22f,.75f,1.9f},color);m.box({0,1.96f,-1.94f},{2.2f,.75f,.2f},color);for(int i=0;i<5;i++)m.box({-.7f+i*.32f,1.83f,-1.2f},{.45f,.35f,.7f},{.3f,.24f,.32f},i*.7f);}
}
void buildWorld(){
 world.box({0,-2,0},{2400,2,2400},{.37f,.46f,.27f});
 std::vector<float> samples;for(auto &n:track.nodes)samples.push_back(n.s);for(float r:track.ramps())for(float offset:{0.f,16.f,26.f})samples.push_back(r+offset);std::sort(samples.begin(),samples.end());
 for(size_t i=0;i<samples.size();i++){auto a=track.at(samples[i]),b=track.at(samples[(i+1)%samples.size()]);float w=a.width/2,wb=b.width/2;V up{0,.04f,0};
  bool ramp=false;for(float r:track.ramps())if(a.s>=r&&a.s<r+16)ramp=true;
  V asphalt=ramp?(int(a.s)%4<2?V{.95f,.63f,.12f}:V{.27f,.3f,.36f}):(i%5?V{.22f,.24f,.29f}:V{.23f,.25f,.3f});
  world.quad(a.p-a.right*w+up,b.p-b.right*wb+up,b.p+b.right*wb+up,a.p+a.right*w+up,asphalt);
  for(float side:{-1.f,1.f}){
   V edgeA=a.p+a.right*((w+3.2f)*side),edgeB=b.p+b.right*((wb+3.2f)*side);
   world.quad(a.p+a.right*((w+1)*side),b.p+b.right*((wb+1)*side),edgeB,edgeA,{.5f,.42f,.3f});
   world.quad(edgeA,edgeB,{edgeB.x,-1,edgeB.z},{edgeA.x,-1,edgeA.z},{.4f,.32f,.23f});
   world.quad(a.p+a.right*(w*side)+up,b.p+b.right*(wb*side)+up,b.p+b.right*((wb+1)*side)+up,a.p+a.right*((w+1)*side)+up,i%2?V{.92f,.87f,.66f}:V{.8f,.22f,.15f});
   V railA=a.p+a.right*((w+2.8f)*side),railB=b.p+b.right*((wb+2.8f)*side);
   V mid=(railA+railB)*.5f+V{0,.75f,0};float yaw=std::atan2(railB.x-railA.x,railB.z-railA.z);world.box(mid,{.65f,1.5f,length(railB-railA)+.08f},track.id>0?(i%8<4?V{.9f,.13f,.08f}:V{.92f,.92f,.83f}):(i%4<2?V{.95f,.66f,.13f}:V{.19f,.24f,.28f}),yaw);
  }
  if(i%5==0)world.box(a.p+V{0,.06f,0},{.18f,.03f,2},{.83f,.81f,.59f},std::atan2(a.t.x,a.t.z));
 }
 for(float s:{420.f,1040.f})for(int k=0;k<8;k++){auto n=track.at(s+k*1.2f);world.box(n.p+V{0,.08f,0},{10,.08f,.8f},k%2?V{.08f,.75f,.8f}:V{.7f,1,.74f},std::atan2(n.t.x,n.t.z));}
 auto start=track.at(0);float startYaw=std::atan2(start.t.x,start.t.z);for(int x=0;x<16;x++)for(int z=0;z<3;z++)world.box(start.p+start.right*(x*1.2f-9)+start.t*(z*1.2f)+V{0,.08f,0},{1.2f,.05f,1.2f},(x+z)%2?V{.9f,.92f,.86f}:V{.08f,.12f,.17f},startYaw);
 for(float side:{-1.f,1.f})world.box(start.p+start.right*12*side+V{0,4.5f,0},{.8f,9,.8f},{.08f,.3f,.43f});world.box(start.p+V{0,9,0},{25,1.7f,.7f},{.08f,.3f,.43f},startYaw);
 if(track.id==0){
 for(int i=0;i<18;i++){float s=i*74.f+30;auto n=track.at(s);float side=i%2?1.f:-1.f;V pos=n.p+n.right*(side*(24+i%3*7));V col=i%3==0?V{.75f,.31f,.18f}:i%3==1?V{.13f,.48f,.53f}:V{.57f,.57f,.44f};world.box(pos+V{0,3,0},{10,6,5},col);for(int k=-4;k<=4;k+=2)world.box(pos+V{float(k),3,-2.55f},{.15f,6,.12f},col*.7f);}
 for(int i=0;i<5;i++){auto n=track.at(760+i*49);V pos=n.p+n.right*26;V col{.94f,.61f,.13f};world.box(pos+V{0,9,0},{1.5f,18,1.5f},col);world.box(pos+V{-8,18,0},{25,1.3f,1.6f},col);world.box(pos+V{-17,12,0},{.15f,12,.15f},{.17f,.21f,.23f});world.box(pos+V{-17,6,0},{1,.4f,.6f},{.19f,.24f,.26f});for(int k=0;k<7;k++)world.box(pos+V{0,2.f+k*2.2f,0},{1.7f,.2f,1.7f},{.3f,.3f,.22f});}
 for(int i=0;i<8;i++){auto n=track.at(380+i*31);V pos=n.p+n.right*(23+i%3*6);for(int j=0;j<4;j++)world.box(pos+V{0,float(j*4),0},{20.f-j*4,5,18.f-j*3},{.45f+j*.025f,.34f+j*.02f,.26f+j*.02f},i*.6f);}
 for(int i=0;i<70;i++){float a=i*2*pi/70;V p{std::cos(a)*(320+i%4*25),-2,std::sin(a)*(255+i%5*15)};float h=35+i%7*12,r=30+i%4*7;V peak=p+V{0,h,0};for(int j=0;j<6;j++){float b=j*2*pi/6,c=(j+1)*2*pi/6;world.tri(p+V{std::cos(b)*r,0,std::sin(b)*r},peak,p+V{std::cos(c)*r,0,std::sin(c)*r},{.32f+(i%3)*.025f,.38f+(i%3)*.03f,.37f});}}
 for(int i=0;i<65;i++){float s=i*21;auto n=track.at(s);V p=n.p+n.right*(i%2?17.f:-17.f);world.box(p+V{0,1.8f,0},{.15f,3.6f,.15f},{.45f,.47f,.43f});world.box(p+V{0,3.7f,0},{1.1f,.25f,.35f},{1,.9f,.4f});}
 }else if(track.id==1){
  auto pixel=[](float x,float y){return V{(x-300)*1.05f,0,(200-y)*1.05f};};
  // Flat tyre rings: hollow centres and sidewalls, laid out beyond the barriers.
  for(float distance=0;distance<track.total;distance+=5.5f){auto n=track.at(distance);for(float side:{-1.f,1.f}){V p=n.p+n.right*(side*16);V col=int(distance/5.5f)%3==0?V{.8f,.1f,.06f}:int(distance/5.5f)%3==1?V{.85f,.86f,.8f}:V{.12f,.18f,.14f};for(int j=0;j<10;j++){float a=j*2*pi/10,b=(j+1)*2*pi/10;V outerA{std::cos(a)*1.25f,0,std::sin(a)*1.25f},outerB{std::cos(b)*1.25f,0,std::sin(b)*1.25f},up{0,.8f,0};world.quad(p+outerA,p+outerB,p+outerB+up,p+outerA+up,col);world.quad(p+outerA+up,p+outerB+up,p+outerB*.55f+up,p+outerA*.55f+up,col);}}}
  for(V p:{pixel(160,377),pixel(405,377),pixel(298,24)}){world.box(p,{112,1,23},{.65f,.64f,.57f});for(int row=0;row<4;row++){world.box(p+V{0,1.f+row*.9f,float(row*5-8)},{108,.65f,3.4f},{1,.73f,.22f});for(int seat=0;seat<18;seat++)world.box(p+V{float(seat*6-51),1.45f+row*.9f,float(row*5-8)},{.15f,.15f,3.5f},{1,.93f,.68f});}}
  V parking=pixel(554,230);world.box(parking+V{0,-.3f,0},{61,.5f,335},{.26f,.28f,.29f});
  for(int i=0;i<10;i++){V p=parking+V{0,0,float(i*30-135)};world.box(p+V{0,.04f,10},{56,.04f,.3f},{.9f,.9f,.8f});world.box(p+V{8,1.2f,0},{7,2.2f,13},i%2?V{.05f,.45f,.8f}:V{.85f,.14f,.06f});world.box(p+V{8,2.6f,-.5f},{6,1.5f,6},{.55f,.77f,.85f});}
  for(int i=0;i<4;i++){V p=pixel(405+i*39,18);world.box(p+V{0,4,0},{31,8,24},{.86f,.85f,.77f});world.box(p+V{0,4,-12.1f},{24,6,.3f},{.13f,.21f,.24f});world.box(p+V{0,8.5f,0},{33,1,26},{.82f,.15f,.08f});}
  for(V p:{pixel(30,280),pixel(180,53),pixel(219,165),pixel(403,251),pixel(306,372),pixel(33,369)}){world.box(p+V{0,2,0},{1.2f,4,1.2f},{.36f,.24f,.12f});for(int j=0;j<8;j++){float a=j*pi/4,b=(j+1)*pi/4;world.tri(p+V{std::cos(a)*7,2,std::sin(a)*7},p+V{0,12,0},p+V{std::cos(b)*7,2,std::sin(b)*7},{.22f,.51f,.15f});}}
 }
 if(track.id>=2){
  V accent=std::array<V,9>{{{.8f,.15f,.17f},{.85f,.2f,.1f},{.92f,.65f,.1f},{.15f,.3f,.8f},{.85f,.12f,.15f},{.15f,.6f,.3f},{.8f,.15f,.2f},{.85f,.64f,.12f},{.15f,.45f,.3f}}}[track.id-2];
  for(int i=0;i<24;i++){auto n=track.at(track.total*i/24);V p=n.p+n.right*(i%2?32.f:-32.f);auto closest=track.project(p);if(length(p-closest.n.p)<closest.n.width*.5f+17)continue;
   float yaw=std::atan2(n.t.x,n.t.z);world.box(p+V{0,1,0},{15,2,7},{.5f,.53f,.54f},yaw);for(int row=0;row<3;row++)world.box(p+V{0,2.f+row,0}+n.right*float(row*2),{13,.6f,2},accent,yaw);
   world.box(p+V{0,8,0},{.25f,16,.25f},{.7f,.73f,.74f});world.box(p+V{3,14,0},{6,3,.12f},accent);
  }
 }
 world.upload();if(vehicles[0].vao)return;for(int i=0;i<3;i++){buildVehicle(vehicles[i],i);vehicles[i].upload();}cube.box({0,0,0},{1.65f,1.65f,1.65f},{.3f,.95f,.85f});cube.box({0,0,.84f},{.35f,.95f,.06f},{1,.95f,.6f});cube.upload();orb.box({0,0,0},{.5f,.5f,.5f},{1,.62f,.13f});orb.upload();bolt.box({0,0,0},{.1f,.1f,1.8f},{.1f,.95f,1});bolt.upload();
 wheelMesh.wheel({},.55f,.4f,{.055f,.07f,.09f});
 for(float side:{-1.f,1.f}){wheelMesh.wheel({side*.215f,0,0},.29f,.03f,{.55f,.59f,.61f});wheelMesh.box({side*.235f,0,0},{.035f,.48f,.08f},{.13f,.19f,.25f});}wheelMesh.upload();
 for(int i=0;i<20;i++){float a=i*2*pi/20,b=(i+1)*2*pi/20;shadow.tri({0,.105f,0},{1.45f*std::cos(a),.105f,2.3f*std::sin(a)},{1.45f*std::cos(b),.105f,2.3f*std::sin(b)},{.08f,.095f,.11f});}shadow.upload();
}
GLuint shader(GLenum type,const char *src){auto s=glCreateShader(type);glShaderSource(s,1,&src,nullptr);glCompileShader(s);GLint ok;glGetShaderiv(s,GL_COMPILE_STATUS,&ok);if(!ok){char log[2048];glGetShaderInfoLog(s,2048,nullptr,log);std::printf("Shader: %s\n",log);}return s;}
void draw(Mesh &m,M model,float glow=0){glUniformMatrix4fv(modelLoc,1,false,model.v);glUniform1f(glowLoc,glow);glBindVertexArray(m.vao);glDrawArrays(GL_TRIANGLES,0,int(m.v.size()));}
void drawVehicle(int model,V p,float yaw,float spin,float glow,float steer=0){
 Track::Projection ground;if(track.id==0)ground=track.project(p);float pitch=std::atan2(ground.n.t.y,1.f)*std::cos(yaw-std::atan2(ground.n.t.x,ground.n.t.z));
 M tilt=identity();tilt.v[5]=tilt.v[10]=std::cos(pitch);tilt.v[6]=-std::sin(pitch);tilt.v[9]=std::sin(pitch);
 M base=mul(transform(p,yaw),tilt);V shadowPos=p;shadowPos.y=ground.n.p.y;draw(shadow,mul(transform(shadowPos,yaw),tilt));draw(vehicles[model],base,glow);
 M roll=identity();roll.v[5]=roll.v[10]=std::cos(spin);roll.v[6]=std::sin(spin);roll.v[9]=-std::sin(spin);
 for(float side:{-1.f,1.f})for(float z:{-1.3f,1.25f})draw(wheelMesh,mul(mul(base,transform({side*1.1f,.56f,z},z>0?steer:0)),roll));
}
double last=0;V eye{},look{};bool cameraInit=false;int previewMode=0;bool visible=true;
void frame(){double now=emscripten_get_now();if(!visible||(phase==0&&now-last<32))return;float dt=clamp(float((now-last)/1000),0,.05f);last=now;timeNow+=dt;int w,h;emscripten_get_canvas_element_size("#game",&w,&h);glViewport(0,0,w,h);glClearColor(.56f,.73f,.74f,1);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);glUseProgram(program);
 Display *local=nullptr;for(auto &c:cars){float f=1-std::exp(-dt*18);c.p=c.p+(c.target-c.p)*f;c.yaw+=angle(c.targetYaw-c.yaw)*f;c.wheelAngle+=c.speed*dt/.55f;if(c.id==ownId)local=&c;}
 V desiredEye,desiredLook;
 if(phase>0&&local){V f{std::sin(local->yaw),0,std::cos(local->yaw)};desiredEye=local->p-f*(8.8f+local->speed*.025f)+V{0,4.3f,0};desiredLook=local->p+f*7+V{0,1.1f,0};}
 else{auto n=track.at(90);float a=-.65f+std::sin(timeNow*.18f)*.15f;V f{std::sin(a),0,std::cos(a)};desiredLook=n.p+V{0,1.2f,0};desiredEye=n.p+f*10+V{0,4.6f,0};}
 if(!cameraInit){eye=desiredEye;look=desiredLook;cameraInit=true;}float cf=1-std::exp(-dt*9);eye=eye+(desiredEye-eye)*cf;look=look+(desiredLook-look)*cf;
 M vp=mul(perspective(float(w)/std::max(1,h)),camera(eye,look));glUniformMatrix4fv(vpLoc,1,false,vp.v);glUniform3f(eyeLoc,eye.x,eye.y,eye.z);draw(world,identity());
 if(phase==0){auto n=track.at(90);drawVehicle(selected,n.p,.2f,0,0);}
 else for(auto &c:cars){drawVehicle(c.model,c.p,c.yaw,c.wheelAngle,c.shield>0?.45f:c.hit>0?.2f:0,clamp(angle(c.targetYaw-c.yaw)*4,-.4f,.4f));if(c.boost>0||c.charge>.4f)for(float side:{-1.f,1.f}){V p=c.p+V{std::sin(c.yaw)*-2+std::cos(c.yaw)*side,.4f,std::cos(c.yaw)*-2-std::sin(c.yaw)*side};draw(bolt,transform(p,c.yaw,1+std::sin(timeNow*40)*.2f),.8f);}}
 int k=0;for(float s:track.itemRows())for(float side:{-1.f,0.f,1.f}){if(cooldown[k++]>0)continue;auto n=track.at(s);draw(cube,transform(n.p+n.right*(side*n.width*.28f)+V{0,1.8f+std::sin(timeNow*2+k)*.2f,0},timeNow+k),.35f);}
 for(auto &b:bullets)draw(orb,transform(b.p,timeNow*8,b.type==4?2.f:1.f),.5f);
}
extern "C" {
 EMSCRIPTEN_KEEPALIVE void set_visible(int value){visible=value!=0;if(visible)last=emscripten_get_now();}
 EMSCRIPTEN_KEEPALIVE void set_map(int id){id=std::clamp(id,0,mapCount-1);if(track.id==id)return;world.release();track=Track(id);cars.clear();bullets.clear();cooldown.fill(0);cameraInit=false;buildWorld();}
 EMSCRIPTEN_KEEPALIVE void set_mode(int p,int id,int model){if(phase!=p)cameraInit=false;phase=p;ownId=id;selected=std::clamp(model,0,2);}
 EMSCRIPTEN_KEEPALIVE void clear_cars(){cars.clear();cameraInit=false;}
 EMSCRIPTEN_KEEPALIVE void set_car(int id,int model,float x,float y,float z,float yaw,float speed,float boost,float shield,float charge,float hit){auto it=std::find_if(cars.begin(),cars.end(),[&](auto &c){return c.id==id;});if(it==cars.end()){Display d;d.id=id;d.p=d.target={x,y,z};d.yaw=d.targetYaw=yaw;cars.push_back(d);it=std::prev(cars.end());}it->target={x,y,z};it->targetYaw=yaw;it->model=model;it->speed=speed;it->boost=boost;it->shield=shield;it->charge=charge;it->hit=hit;}
 EMSCRIPTEN_KEEPALIVE void set_pickup(int i,float value){if(i>=0&&i<12)cooldown[i]=value;}
 EMSCRIPTEN_KEEPALIVE void clear_shots(){bullets.clear();}
 EMSCRIPTEN_KEEPALIVE void add_shot(float x,float y,float z,int type){Shot s;s.p={x,y,z};s.type=type;bullets.push_back(s);}
}
int main(){EmscriptenWebGLContextAttributes attrs;emscripten_webgl_init_context_attributes(&attrs);attrs.majorVersion=2;attrs.alpha=false;attrs.antialias=true;auto context=emscripten_webgl_create_context("#game",&attrs);if(context<=0){EM_ASM(window.dispatchEvent(new Event('racing-gpu-error')));return 1;}emscripten_webgl_make_context_current(context);
 const char *vs=R"(#version 300 es
 layout(location=0)in vec3 p;layout(location=1)in vec3 n;layout(location=2)in vec3 color;uniform mat4 vp,model;out vec3 col;out vec3 pos;out vec3 normal;void main(){vec4 world=model*vec4(p,1);pos=world.xyz;normal=mat3(model)*n;col=color;gl_Position=vp*world;})";
 const char *fs=R"(#version 300 es
 precision highp float;in vec3 col,pos,normal;uniform vec3 eye;uniform float glow;out vec4 frag;void main(){float light=.48+.52*max(0.,dot(normalize(normal),normalize(vec3(-.5,1.,.6))));vec3 c=col*light+vec3(.05,.17,.12)*glow;float fog=smoothstep(130.,370.,distance(pos,eye));frag=vec4(mix(c,vec3(.56,.73,.74),fog),1);})";
 program=glCreateProgram();glAttachShader(program,shader(GL_VERTEX_SHADER,vs));glAttachShader(program,shader(GL_FRAGMENT_SHADER,fs));glLinkProgram(program);vpLoc=glGetUniformLocation(program,"vp");modelLoc=glGetUniformLocation(program,"model");eyeLoc=glGetUniformLocation(program,"eye");glowLoc=glGetUniformLocation(program,"glow");glEnable(GL_DEPTH_TEST);buildWorld();EM_ASM(window.dispatchEvent(new Event('racing-ready')));emscripten_set_main_loop(frame,0,1);
}
