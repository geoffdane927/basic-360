#include "physics.h"
PhysicsWorld::PhysicsWorld():ground_(0.0f),groundSet_(false){}
int PhysicsWorld::Find(const std::string& n)const{for(size_t i=0;i<bodies_.size();++i)if(bodies_[i].name==n)return (int)i;return -1;}
bool PhysicsWorld::Add2D(const std::string&n,float x,float y,float w,float h,float m){
 if(n.empty()||Find(n)>=0||w<=0||h<=0||m<=0||bodies_.size()>=128){error_="invalid, duplicate, or too many physics bodies";return false;}
 Body b;b.name=n;b.is2D=true;b.x=x;b.y=y;b.z=0;b.w=w;b.h=h;b.d=0;b.mass=m;b.vx=b.vy=b.vz=0;b.resistance=1.25f;bodies_.push_back(b);error_.clear();return true;
}
bool PhysicsWorld::Add3D(const std::string&n,float x,float y,float z,float w,float h,float d,float m){
 if(n.empty()||Find(n)>=0||w<=0||h<=0||d<=0||m<=0||bodies_.size()>=128){error_="invalid, duplicate, or too many physics bodies";return false;}
 Body b;b.name=n;b.is2D=false;b.x=x;b.y=y;b.z=z;b.w=w;b.h=h;b.d=d;b.mass=m;b.vx=b.vy=b.vz=0;b.resistance=1.25f;bodies_.push_back(b);error_.clear();return true;
}
bool PhysicsWorld::Push(const std::string&n,float x,float y,float z){int i=Find(n);if(i<0){error_="unknown physics body: "+n;return false;}Body&b=bodies_[i];b.vx+=x/b.mass;b.vy+=y/b.mass;if(!b.is2D)b.vz+=z/b.mass;error_.clear();return true;}
void PhysicsWorld::SetGround(float y){ground_=y;groundSet_=true;}
bool PhysicsWorld::Step(float dt){
 if(dt<=0||dt>0.25f){error_="dt must be greater than 0 and at most 0.25 seconds";return false;}
 for(size_t i=0;i<bodies_.size();++i){Body&b=bodies_[i];float drag=1.0f/(1.0f+b.resistance*dt);
  if(b.is2D){b.vy+=30.0f*dt;b.vx*=drag;b.vy*=drag;b.x+=b.vx*dt;b.y+=b.vy*dt;if(groundSet_&&b.y+b.h*0.5f>ground_){b.y=ground_-b.h*0.5f;if(b.vy>0)b.vy=0;}}
  else{b.vy-=9.8f*dt;b.vx*=drag;b.vy*=drag;b.vz*=drag;b.x+=b.vx*dt;b.y+=b.vy*dt;b.z+=b.vz*dt;if(b.y-b.h*0.5f<ground_){b.y=ground_+b.h*0.5f;if(b.vy<0)b.vy=0;}}
 }
 error_.clear();return true;
}
