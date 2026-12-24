#pragma once
#include <string>
#include <vector>
#include <map>
class BasicInterpreter {
public:
 struct Value {
  enum Kind { NUMBER, STRING, BOOLEAN, NONE } kind;
  double number; std::string string; bool boolean;
  Value():kind(NONE),number(0),boolean(false){}
  static Value Num(double n); static Value Str(const std::string& s); static Value Bool(bool b);
  std::string Text() const; double Number() const; bool Truth() const;
 };
 typedef std::string (*OutputFn)(const std::string&,bool);
 typedef std::string (*InputFn)(const std::string&);
 typedef void (*GraphicsFn)(const std::string&,const std::vector<double>&);
 typedef bool (*SceneFn)(const std::string&,const std::vector<Value>&);
 typedef bool (*CollisionFn)(const std::string&,const std::string&); typedef bool (*PhysicsFn)(const std::string&,const std::vector<Value>&); typedef double (*GamepadFn)(const std::string&);
 BasicInterpreter(OutputFn o,InputFn i,GraphicsFn g=0,SceneFn s=0,CollisionFn c=0,PhysicsFn p=0,GamepadFn gp=0); bool Run(const std::string& source);
 const std::string& Error() const{return error_;}
private:
 OutputFn output_; InputFn input_; GraphicsFn graphics_; SceneFn scene_; CollisionFn collision_; PhysicsFn physics_; GamepadFn gamepad_; std::map<std::string,Value> vars_;
 std::vector<std::string> lines_; std::string error_; int steps_;
 int Indent(const std::string&) const; std::string Trim(const std::string&) const;
 bool ExecuteBlock(int&,int); bool ExecuteLine(int&,int); Value Eval(const std::string&,bool*); void Fail(int,const std::string&);
};