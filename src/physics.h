#pragma once
#include <string>
#include <vector>

// Optional manually stepped arcade physics. No Verlet integration.
class PhysicsWorld {
public:
 struct Body { std::string name; bool is2D; float x,y,z,w,h,d,mass,vx,vy,vz,resistance; };
 PhysicsWorld();
 bool Add2D(const std::string&,float,float,float,float,float);
 bool Add3D(const std::string&,float,float,float,float,float,float,float);
 bool Push(const std::string&,float,float,float);
 bool Step(float);
 void SetGround(float);
 int Count() const { return (int)bodies_.size(); }
 const Body& Get(int i) const { return bodies_[i]; }
 const std::string& Error() const { return error_; }
private:
 std::vector<Body> bodies_; float ground_; bool groundSet_; std::string error_;
 int Find(const std::string&) const;
};
