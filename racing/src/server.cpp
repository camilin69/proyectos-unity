#include "core.hpp"
#include "crow.h"
#include <atomic>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <map>
#include <mutex>
#include <thread>
using namespace racing;
using Connection=crow::websocket::connection;
struct Session {int id=0;std::string room;float lastInput=0;};
struct Room {Race race;int host=0;std::map<int,Connection*> peers;};
std::mutex mutex;std::map<std::string,Room> rooms;std::map<Connection*,Session> sessions;int nextId=1;
float seconds(){using namespace std::chrono;static auto start=steady_clock::now();return duration<float>(steady_clock::now()-start).count();}
void error(Connection &c,const std::string &s){crow::json::wvalue v;v["type"]="error";v["message"]=s;c.send_text(v.dump());}
crow::json::wvalue state(const std::string &code,Room &r){
 crow::json::wvalue v;v["type"]="state";v["code"]=code;v["map"]=r.race.track.id;v["host"]=r.host;v["phase"]=r.race.phase;v["clock"]=r.race.clock;v["countdown"]=r.race.countdown;v["laps"]=r.race.laps;v["powers"]=r.race.powers;v["length"]=r.race.track.total;
 std::vector<crow::json::wvalue> cars;for(auto &c:r.race.cars){crow::json::wvalue a;a["id"]=c.id;a["name"]=c.name;a["model"]=c.model;a["ready"]=c.ready;a["bot"]=c.bot;a["x"]=c.p.x;a["y"]=c.p.y;a["z"]=c.p.z;a["yaw"]=c.yaw;a["speed"]=c.speed;a["s"]=c.s;a["lap"]=c.lap;a["place"]=c.place;a["power"]=c.power;a["boost"]=c.boost;a["shield"]=c.shield;a["charge"]=c.charge;a["hit"]=c.hit;a["finished"]=c.finished;a["finishTime"]=c.finishTime;cars.push_back(std::move(a));}v["cars"]=std::move(cars);
 std::vector<crow::json::wvalue> items;for(auto &p:r.race.pickups)items.emplace_back(p.cooldown);v["pickups"]=std::move(items);
 std::vector<crow::json::wvalue> shots;for(auto &p:r.race.shots){crow::json::wvalue a;a["x"]=p.p.x;a["y"]=p.p.y;a["z"]=p.p.z;a["type"]=p.type;shots.push_back(std::move(a));}v["shots"]=std::move(shots);return v;
}
void detach(Connection *c){auto it=sessions.find(c);if(it==sessions.end())return;auto room=rooms.find(it->second.room);if(room!=rooms.end()){auto &r=room->second;r.peers.erase(it->second.id);std::erase_if(r.race.cars,[&](auto &p){return p.id==it->second.id;});if(r.peers.empty())rooms.erase(room);else if(r.host==it->second.id)r.host=r.peers.begin()->first;}sessions.erase(it);}
int main(int argc,char **argv){
 int port=argc>1?std::stoi(argv[1]):3000;std::string root=argc>2?argv[2]:"web";crow::SimpleApp app;
 auto file=[&](std::string name){static const std::map<std::string,std::string> allowed={{"index.html","text/html; charset=utf-8"},{"style.css","text/css"},{"app.js","application/javascript"},{"racing.js","application/javascript"},{"racing.wasm","application/wasm"}};if(!allowed.contains(name))return crow::response(404);std::ifstream f(std::filesystem::path(root)/name,std::ios::binary);if(!f)return crow::response(404);std::string body((std::istreambuf_iterator<char>(f)),{});crow::response res{200,std::move(body)};res.set_header("Content-Type",allowed.at(name));res.set_header("Cache-Control","no-cache");return res;};
 CROW_ROUTE(app,"/")([&]{return file("index.html");});
 // Register explicit assets: Crow prioritizes earlier parameter routes even for /ws.
 for(const std::string name:{"style.css","app.js","racing.js","racing.wasm"})
  app.route_dynamic("/"+name)([&,name]{return file(name);});
 CROW_ROUTE(app,"/api/health")([]{return crow::response("Mantenimiento Racing / C++ / protocol 1");});
 CROW_ROUTE(app,"/api/network")([]{crow::json::wvalue result;result["host"]="";try{asio::io_context io;asio::ip::tcp::resolver resolver(io);for(auto &entry:resolver.resolve(asio::ip::host_name(),"3000")){auto a=entry.endpoint().address();if(a.is_v4()&&!a.is_loopback()){result["host"]=a.to_string();break;}}}catch(...){}return result;});
 CROW_ROUTE(app,"/api/track")([](const crow::request &req){int map=0;try{if(req.url_params.get("map"))map=std::stoi(req.url_params.get("map"));}catch(...){}Track t(map);std::vector<crow::json::wvalue> points;for(auto &n:t.nodes){crow::json::wvalue v;v["x"]=n.p.x;v["z"]=n.p.z;points.push_back(std::move(v));}return crow::json::wvalue(std::move(points));});
 CROW_WEBSOCKET_ROUTE(app,"/ws")
 .max_payload(2048)
 .onopen([](Connection &c){std::lock_guard lock(mutex);sessions[&c]={nextId++,"",seconds()};})
 .onclose([](Connection &c,const std::string &,uint16_t){std::lock_guard lock(mutex);detach(&c);})
 .onmessage([](Connection &c,const std::string &data,bool binary){
  if(binary||data.size()>2048){error(c,"Mensaje no valido");return;}auto msg=crow::json::load(data);if(!msg||!msg.has("type")){error(c,"Mensaje incompleto");return;}
  std::lock_guard lock(mutex);if(!sessions.contains(&c))return;auto &session=sessions.at(&c);
  try{
   std::string type=msg["type"].s();
   if(type=="join"){
    if(!session.room.empty()){error(c,"Ya estas en una sala");return;}
    std::string code=msg.has("code")?std::string(msg["code"].s()):"";
    if(code.empty()){if(rooms.size()>=32){error(c,"Servidor lleno");return;}static std::mt19937 gen{std::random_device{}()};do{code="";for(int i=0;i<5;i++)code+="ABCDEFGHJKLMNPQRSTUVWXYZ23456789"[gen()%31];}while(rooms.contains(code));Room r;if(msg.has("map"))r.race=Race(std::clamp(int(msg["map"].i()),0,mapCount-1));r.host=session.id;rooms.emplace(code,std::move(r));}
    if(!rooms.contains(code)){error(c,"La sala no existe. Comprueba el codigo.");return;}auto &r=rooms.at(code);
    if(r.race.phase!=0){error(c,"La carrera ya comenzo. Espera a que regresen al lobby.");return;}if(r.peers.size()>=8){error(c,"Sala llena (8 jugadores)");return;}
    Car car;car.id=session.id;car.name=msg.has("name")?std::string(msg["name"].s()).substr(0,24):"Operador";car.model=msg.has("model")?std::clamp(int(msg["model"].i()),0,2):0;r.race.cars.push_back(car);r.peers[car.id]=&c;session.room=code;
    crow::json::wvalue v;v["type"]="welcome";v["id"]=car.id;c.send_text(v.dump());return;
   }
   if(session.room.empty()||!rooms.contains(session.room))return;auto &r=rooms.at(session.room);auto it=std::find_if(r.race.cars.begin(),r.race.cars.end(),[&](auto &p){return p.id==session.id;});if(it==r.race.cars.end())return;
   if(type=="input"){
    if(r.race.phase!=2)return;float throttle=float(msg["throttle"].d()),steer=float(msg["steer"].d());if(!std::isfinite(throttle)||!std::isfinite(steer))return;
    it->input.throttle=clamp(throttle,-1,1);it->input.steer=clamp(steer,-1,1);it->input.drift=msg["drift"].b();session.lastInput=seconds();
   }else if(type=="use"&&r.race.phase==2){it->input.use=true;}
   else if(type=="rescue"&&r.race.phase==2){it->input.rescue=true;}
   else if(type=="select"&&r.race.phase==0){it->model=std::clamp(int(msg["model"].i()),0,2);it->ready=false;}
   else if(type=="ready"&&r.race.phase==0){it->ready=!it->ready;}
   else if(type=="config"&&session.id==r.host&&r.race.phase==0){if(msg.has("map")){int map=std::clamp(int(msg["map"].i()),0,mapCount-1);if(map!=r.race.track.id){auto cars=std::move(r.race.cars);r.race=Race(map);r.race.cars=std::move(cars);}}r.race.laps=std::clamp(int(msg["laps"].i()),1,5);r.race.powers=msg["powers"].b();for(auto &p:r.race.cars)p.ready=false;}
   else if(type=="start"&&session.id==r.host&&r.race.phase==0){bool practice=msg.has("practice")&&msg["practice"].b();if(!practice&&(r.peers.size()<2||!std::all_of(r.race.cars.begin(),r.race.cars.end(),[](auto &p){return p.ready;}))){error(c,"Se necesitan al menos 2 jugadores listos");return;}if(practice){while(r.race.cars.size()<6){Car b;b.id=nextId++;b.model=int(r.race.cars.size())%3;b.bot=true;b.name=std::array<std::string,6>{"RIVET","TORQUE","DIESEL","TUERCA","ROCA","PISTON"}[r.race.cars.size()%6];r.race.cars.push_back(b);}}r.race.grid();}
   else if(type=="lobby"&&session.id==r.host&&(r.race.phase==3||r.race.phase==2)){r.race.phase=0;std::erase_if(r.race.cars,[](auto &p){return p.bot;});for(auto &p:r.race.cars){p.ready=false;p.input={};}}
  }catch(const std::exception &){error(c,"Datos de sala no validos");}
 });
 std::atomic<bool> running=true;std::thread simulation([&]{using namespace std::chrono;auto next=steady_clock::now();int tick=0;while(running){next+=microseconds(16667);{std::lock_guard lock(mutex);for(auto &[conn,s]:sessions)if(!s.room.empty()&&rooms.contains(s.room)&&::seconds()-s.lastInput>.3f)for(auto &p:rooms.at(s.room).race.cars)if(p.id==s.id)p.input={};for(auto &[code,r]:rooms){r.race.step(1.f/60);if(tick%3==0){auto data=state(code,r).dump();for(auto &[id,peer]:r.peers)peer->send_text(data);}}}tick++;std::this_thread::sleep_until(next);if(steady_clock::now()-next>milliseconds(100))next=steady_clock::now();}});
 std::cout<<"\nMANTENIMIENTO RACING\nhttp://localhost:"<<port<<"\nLAN: http://<IP-DE-ESTE-PC>:"<<port<<"\n";
 app.bindaddr("0.0.0.0").port(port).concurrency(2).loglevel(crow::LogLevel::Warning).run();running=false;simulation.join();
}

