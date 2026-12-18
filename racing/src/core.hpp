#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <random>
#include <string>
#include <vector>

namespace racing {
#include "circuits.hpp"
constexpr int mapCount=11;
constexpr float pi=3.14159265359f;
constexpr float topSpeed=160.f/3.6f; // Internal speed is metres per second.
struct V { float x=0,y=0,z=0; V operator+(V b)const{return{x+b.x,y+b.y,z+b.z};} V operator-(V b)const{return{x-b.x,y-b.y,z-b.z};} V operator*(float s)const{return{x*s,y*s,z*s};} };
inline float dot(V a,V b){return a.x*b.x+a.y*b.y+a.z*b.z;}
inline float length(V a){return std::sqrt(dot(a,a));}
inline V norm(V a){return a*(1/std::max(.0001f,length(a)));}
inline float angle(float a){while(a>pi)a-=2*pi;while(a<-pi)a+=2*pi;return a;}
inline float clamp(float x,float a,float b){return std::max(a,std::min(b,x));}
struct Node {V p,t,right;float s=0,width=19;};
struct Track {
 std::vector<Node> nodes;float total=0;int id=0;
 explicit Track(int map=0):id(std::clamp(map,0,mapCount-1)){
  std::vector<V> p={{-155,0,-150},{-95,0,-155},{-45,3,-125},{10,7,-155},{65,10,-125},{115,7,-160},{170,3,-145},{210,6,-105},{180,13,-55},{220,20,-5},{190,25,45},{210,23,100},{170,18,145},{115,13,160},{70,16,125},{20,22,160},{-35,26,130},{-85,22,165},{-140,15,145},{-185,9,115},{-160,5,65},{-205,2,20},{-175,5,-25},{-215,2,-75},{-200,0,-125}};
  if(id==1){
   // Centreline traced from the supplied image, pixels converted to world metres.
   p={{145,0,328},{220,0,328},{240,0,315},{242,0,235},{256,0,205},{294,0,190},{328,0,205},{343,0,235},{343,0,310},{359,0,328},{460,0,328},{493,0,311},{500,0,285},{486,0,256},{420,0,188},{360,0,126},{307,0,75},{222,0,73},{202,0,85},{200,0,125},{192,0,146},{169,0,155},{145,0,147},{136,0,126},{135,0,101},{125,0,82},{105,0,74},{84,0,79},{72,0,100},{71,0,180},{80,0,203},{107,0,211},{145,0,211},{167,0,224},{174,0,245},{164,0,267},{143,0,279},{105,0,279},{82,0,300},{82,0,319},{103,0,328}};
   for(auto &point:p)point={(point.x-300)*1.05f,0,(200-point.z)*1.05f};
  }
  if(id>=2){auto &shape=circuitShapes()[id-2];float minX=1e9f,maxX=-1e9f,minY=1e9f,maxY=-1e9f;for(auto q:shape.points){minX=std::min(minX,q[0]);maxX=std::max(maxX,q[0]);minY=std::min(minY,q[1]);maxY=std::max(maxY,q[1]);}p.clear();for(auto q:shape.points)p.push_back({(q[0]-(minX+maxX)/2)*shape.scale,0,((minY+maxY)/2-q[1])*shape.scale});}
  const int count=int(p.size());
  for(int i=0;i<count;i++)for(int j=0;j<32;j++){
   float u=j/32.f;V a=p[(i+count-1)%count],b=p[i],c=p[(i+1)%count],d=p[(i+2)%count];
   // Centripetal Catmull-Rom prevents a cusp when adjacent control spans differ greatly.
   float t0=0,t1=std::sqrt(length(b-a)),t2=t1+std::sqrt(length(c-b)),t3=t2+std::sqrt(length(d-c)),t=t1+(t2-t1)*u;
   auto blend=[](V x,V y,float tx,float ty,float v){return x*((ty-v)/(ty-tx))+y*((v-tx)/(ty-tx));};
   V a1=blend(a,b,t0,t1,t),a2=blend(b,c,t1,t2,t),a3=blend(c,d,t2,t3,t);
   V q=blend(blend(a1,a2,t0,t2,t),blend(a2,a3,t1,t3,t),t1,t2,t);
   if(!nodes.empty())total+=length(q-nodes.back().p);
   nodes.push_back({q,{},{},total,20});
  }
  total+=length(nodes.front().p-nodes.back().p);
  for(size_t i=0;i<nodes.size();i++){auto &n=nodes[i];n.t=norm(nodes[(i+1)%nodes.size()].p-nodes[(i+nodes.size()-1)%nodes.size()].p);n.right=norm(V{n.t.z,0,-n.t.x});}
 }
 Node at(float s)const{
  s=std::fmod(s+total*100,total);auto it=std::upper_bound(nodes.begin(),nodes.end(),s,[](float a,const Node &b){return a<b.s;});
  size_t i=it==nodes.begin()?0:size_t(it-nodes.begin()-1),j=(i+1)%nodes.size();float end=j?nodes[j].s:total;
  float f=(s-nodes[i].s)/std::max(.01f,end-nodes[i].s);Node n=nodes[i];n.p=n.p*(1-f)+nodes[j].p*f;n.t=norm(n.t*(1-f)+nodes[j].t*f);n.right=norm(V{n.t.z,0,-n.t.x});n.s=s;
  if(id>0){n.width=id==1?24:14;return n;}
  // Smooth funnels into three narrow passages; widths describe the asphalt.
  n.width=18;
  for(float center:{.29f,.53f,.79f}){float d=std::abs(s/total-center);if(d<.065f)n.width-=8*(.5f+.5f*std::cos(pi*d/.065f));}
  if(s<70||s>total-60)n.width=20;
  for(float ramp:ramps()){float d=s-ramp;if(d>=0&&d<26){float slope=d<16?.2f:-.32f;n.p.y+=d<16?d*.2f:3.2f-(d-16)*.32f;n.t=norm(V{n.t.x,n.t.y+slope,n.t.z});}}
  return n;
 }
 std::vector<float> ramps()const{if(id>0)return {};return{total*.18f,total*.62f};}
 std::array<float,4> itemRows()const{return{total*.12f,total*.36f,total*.57f,total*.84f};}
 struct Projection {Node n;float d=0;};
 Projection project(V p)const{
  float best=1e20f,bestF=0;size_t closest=0;
  for(size_t i=0;i<nodes.size();i++){auto &a=nodes[i];auto &b=nodes[(i+1)%nodes.size()];float vx=b.p.x-a.p.x,vz=b.p.z-a.p.z;float f=clamp(((p.x-a.p.x)*vx+(p.z-a.p.z)*vz)/std::max(.001f,vx*vx+vz*vz),0,1);float dx=p.x-a.p.x-vx*f,dz=p.z-a.p.z-vz*f;float d2=dx*dx+dz*dz;if(d2<best){best=d2;closest=i;bestF=f;}}
  auto &a=nodes[closest];size_t next=(closest+1)%nodes.size();float end=next?nodes[next].s:total;
  Projection out;out.n=at(a.s+(end-a.s)*bestF);out.d=dot(p-out.n.p,out.n.right);
  return out;
 }
};
struct Input {float throttle=0,steer=0;bool drift=false,use=false,rescue=false;};
struct Car {
 int id=0,model=0,power=0,place=1,lap=1;std::string name="Operador";bool bot=false,ready=false,finished=false;
 V p;float yaw=0,speed=0,s=0,progress=-20,charge=0,boost=0,shield=0,stun=0,hit=0,finishTime=0,aiTimer=0,rescueCooldown=0,verticalSpeed=0,bounce=0;bool airborne=false;
 Input input;
};
struct Pickup {float s=0,d=0,cooldown=0;};
struct Shot {int owner=0,type=0;V p,velocity;float life=0;};
struct Race {
 Track track;std::vector<Car> cars;std::vector<Pickup> pickups;std::vector<Shot> shots;std::mt19937 rng{64064};
 int phase=0,laps=3;float clock=0,countdown=3,finishClock=0;bool powers=true;
 explicit Race(int map=0):track(map){for(float s:track.itemRows())for(float side:{-1.f,0.f,1.f})pickups.push_back({s,side*track.at(s).width*.28f,0});}
 void grid(){clock=0;countdown=3;finishClock=0;phase=1;shots.clear();for(auto &i:pickups)i.cooldown=0;int k=0;for(auto &c:cars){c.progress=-18-7*(k/2);auto n=track.at(c.progress);c.p=n.p+n.right*((k%2?1:-1)*3.f);c.yaw=std::atan2(n.t.x,n.t.z);c.s=n.s;c.speed=0;c.power=0;c.finished=false;c.finishTime=0;c.lap=1;c.charge=c.boost=c.shield=c.stun=c.hit=0;c.input={};k++;}}
 void rescue(Car &c){float safe=std::floor(std::max(0.f,c.progress)/170)*170-5;auto n=track.at(safe);c.p=n.p;c.s=n.s;c.progress=safe;c.yaw=std::atan2(n.t.x,n.t.z);c.speed=0;c.shield=2;c.charge=0;c.rescueCooldown=5;c.airborne=false;c.verticalSpeed=0;c.bounce=0;}
 void hurt(Car &c,float loss){if(c.shield>0)return;c.speed*=1-loss;c.stun=.7f;c.hit=.5f;c.charge=0;}
 void rebound(Car &c,V outward){
  V forward{std::sin(c.yaw),0,std::cos(c.yaw)};float incidence=dot(forward,outward);
  if(c.speed*incidence<=0)return;
  if(std::abs(incidence)>.55f&&std::abs(c.speed)>3){c.speed=-std::copysign(clamp(std::abs(c.speed)*.42f,3.f,9.f),c.speed);c.bounce=.35f;}
  else c.speed*=.75f;
  c.hit=.35f;c.charge=0;c.boost=0;
 }
 void wallImpact(Car &c,V outward){
  V f{std::sin(c.yaw),0,std::cos(c.yaw)};V velocity=f*c.speed;float normal=dot(velocity,outward);if(normal<=.05f)return;
  float incidence=std::abs(dot(f,outward));
  if(incidence>.85f){c.speed=-std::copysign(std::max(2.f,std::abs(c.speed)*.55f),c.speed);c.bounce=.25f;}
  else{velocity=velocity-outward*(normal*1.25f);float retained=length(velocity)*.985f;c.yaw=std::atan2(velocity.x,velocity.z);c.speed=retained;}
  c.hit=.2f;c.charge=0;
 }
 void use(Car &c){if(!powers||!c.power||c.finished)return;int item=c.power;c.power=0;V f{std::sin(c.yaw),0,std::cos(c.yaw)};
  if(item==1){for(int i=-1;i<=1;i++){float a=c.yaw+i*.09f;shots.push_back({c.id,1,c.p+f*3.5f,V{std::sin(a)*52,0,std::cos(a)*52},.8f});}}
  if(item==2)c.shield=3.5f;
  if(item==3)c.boost=1.3f;
  if(item==4)shots.push_back({c.id,4,c.p-f*4,{},20});
  if(item==5){for(auto &v:cars)if(v.id!=c.id&&length(v.p-c.p)<18&&dot(norm(v.p-c.p),f)>.45f){hurt(v,.2f);v.boost=0;}}
 }
 void step(float dt){
  if(phase==0||phase==3)return;
  if(phase==1){for(auto &c:cars){c.airborne=false;c.verticalSpeed=0;c.bounce=0;}countdown-=dt;if(countdown<=0)phase=2;return;}
  clock+=dt;for(auto &p:pickups)p.cooldown=std::max(0.f,p.cooldown-dt);
  for(auto &c:cars){
   for(float *t:{&c.boost,&c.shield,&c.stun,&c.hit,&c.rescueCooldown,&c.bounce})*t=std::max(0.f,*t-dt);
   if(c.finished){c.speed*=std::exp(-dt*2);continue;}
   if(c.bot){auto target=track.at(c.s+(track.id>=2?10+c.speed*.3f:18+c.speed*.45f));float targetYaw=std::atan2(target.p.x-c.p.x,target.p.z-c.p.z);float error=angle(targetYaw-c.yaw);float desired=clamp(27.f-std::abs(error)*16.f,8.f,27.f);if(track.id>=2){auto near=track.at(c.s),ahead=track.at(c.s+20);float curve=std::abs(angle(std::atan2(ahead.t.x,ahead.t.z)-std::atan2(near.t.x,near.t.z)))/20;desired=std::min(desired,std::sqrt(8.f/std::max(.005f,curve)));}c.input.throttle=c.speed>desired+2?-.8f:c.speed>desired?0.f:1.f;c.input.steer=clamp(error*1.6f,-1,1);c.input.drift=std::abs(error)>.2f&&std::abs(error)<.7f;c.aiTimer+=dt;if(c.power&&c.aiTimer>3){c.input.use=true;c.aiTimer=0;}}
   if(c.input.use){use(c);c.input.use=false;}
   if(c.input.rescue&&c.rescueCooldown==0&&std::abs(c.speed)<2){rescue(c);}c.input.rescue=false;
   auto proj=track.project(c.p);float maxSpeed=topSpeed;if(std::abs(proj.d)>proj.n.width*.5f)maxSpeed*=.55f;
   if(c.stun>0)maxSpeed*=.7f;
   float throttle=c.bounce>0?0:clamp(c.input.throttle,-1,1);float engine=c.model==0?8.f:c.model==1?8.5f:7.5f;float accel=throttle>=0?throttle*(engine+(c.boost>0?3.f:0.f)):throttle*(c.speed>1?30.f:7.f);
   if(!c.airborne)accel-=proj.n.t.y*4;
   c.speed=clamp(c.speed+(accel-c.speed*(throttle==0?.06f:.12f))*dt,c.bounce>0?-topSpeed*.65f:-5.f,topSpeed);
   if(c.speed>maxSpeed)c.speed=std::max(maxSpeed,c.speed-9.f*dt);
   bool drift=c.input.drift&&c.speed>7&&std::abs(c.input.steer)>.12f&&std::abs(proj.d)<proj.n.width*.5f;
   if(drift)c.charge=std::min(2.5f,c.charge+dt);else if(c.charge>0){if(c.charge>.8f)c.boost=std::min(1.5f,c.boost+(c.charge>1.7f?1.2f:.8f));c.charge=0;}
   c.yaw=angle(c.yaw+clamp(c.input.steer,-1,1)*(.57f+std::min(std::abs(c.speed),45.f)*.012f)*(c.model==0?1.08f:c.model==1?.94f:1.02f)*(drift?1.38f:1)*dt*(c.speed<0?-1:1)*std::min(1.f,std::abs(c.speed)/3));
   c.p=c.p+V{std::sin(c.yaw),0,std::cos(c.yaw)}*(c.speed*dt);auto now=track.project(c.p);float limit=now.n.width*.5f+.6f;
   if(std::abs(now.d)>limit){float y=c.p.y;c.p=now.n.p+now.n.right*clamp(now.d,-limit+.15f,limit-.15f);c.p.y=y;wallImpact(c,now.n.right*(now.d>0?1.f:-1.f));}
   if(!c.airborne&&c.speed>8)for(float ramp:track.ramps())if(c.s<ramp+16&&now.n.s>=ramp+16&&now.n.s-c.s<3){c.airborne=true;c.verticalSpeed=4+c.speed*.2f;c.p.y=std::max(c.p.y,proj.n.p.y);}
   if(c.airborne){c.verticalSpeed-=18*dt;c.p.y+=c.verticalSpeed*dt;if(c.p.y<=now.n.p.y){c.p.y=now.n.p.y;c.verticalSpeed=0;c.airborne=false;}}
   else c.p.y=now.n.p.y;
   float delta=now.n.s-c.s;if(delta>track.total*.5f)delta-=track.total;if(delta<-track.total*.5f)delta+=track.total;
   if(std::abs(delta)<std::abs(c.speed)*dt+4)c.progress+=delta;c.s=now.n.s;c.lap=std::min(laps,1+int(std::max(0.f,c.progress)/track.total));
   if((c.s>420&&c.s<430)||(c.s>1040&&c.s<1050))c.boost=std::max(c.boost,1.f);
   if(powers&&!c.power)for(auto &p:pickups)if(p.cooldown<=0){auto n=track.at(p.s);if(length(c.p-(n.p+n.right*p.d))<2.6f){c.power=1+int(rng()%5);p.cooldown=8;break;}}
   if(c.progress>=track.total*laps){c.finished=true;c.finishTime=clock;if(finishClock==0)finishClock=clock;}
  }
  for(size_t a=0;a<cars.size();a++)for(size_t b=a+1;b<cars.size();b++){auto &x=cars[a],&y=cars[b];if(x.finished||y.finished||std::abs(x.p.y-y.p.y)>2.2f)continue;V off=x.p-y.p;off.y=0;float d=length(off);if(d<2.5f&&d>.001f){V push=off*((2.5f-d)*.5f/d);x.p=x.p+push;y.p=y.p-push;V n=off*(1/d);V vx{std::sin(x.yaw)*x.speed,0,std::cos(x.yaw)*x.speed},vy{std::sin(y.yaw)*y.speed,0,std::cos(y.yaw)*y.speed};if(dot(vx-vy,n)<-2){rebound(x,n*-1);rebound(y,n);}}}
  for(auto &s:shots){s.life-=dt;s.p=s.p+s.velocity*dt;auto n=track.project(s.p);s.p.y=n.n.p.y+.5f;if(std::abs(n.d)>n.n.width*.5f+2)s.life=0;for(auto &c:cars)if(c.id!=s.owner&&length(c.p-s.p)<2.3f&&s.life>0){hurt(c,.25f);s.life=0;}}
  std::erase_if(shots,[](auto &s){return s.life<=0;});
  std::vector<Car*> order;for(auto &c:cars)order.push_back(&c);std::stable_sort(order.begin(),order.end(),[](auto a,auto b){if(a->finished!=b->finished)return a->finished;if(a->finished)return a->finishTime<b->finishTime;return a->progress>b->progress;});int place=1;for(auto c:order)c->place=place++;
  if((finishClock>0&&clock-finishClock>30)||clock>600||(!cars.empty()&&std::all_of(cars.begin(),cars.end(),[](auto &c){return c.finished;})))phase=3;
 }
};
}
