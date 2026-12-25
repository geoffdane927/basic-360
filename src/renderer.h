#include <xtl.h>
#pragma once
#include <d3d9.h>
#include <d3dx9.h>
#include <string>
#include <vector>

// Small axis-aligned-box scene renderer and collision world.
// It deliberately exposes only a few operations so the BASIC language stays simple.
class Renderer3D {
public:
 struct Object {
  std::string name;
  D3DXVECTOR3 position;
  D3DXVECTOR3 size;
  bool visible;
 };
 Renderer3D();
 void SetDevice(IDirect3DDevice9* device);
 void Clear();
 bool AddVisible(const std::string& name,float x,float y,float z,float sx,float sy,float sz);
 bool AddHitbox(const std::string& name,float x,float y,float z,float sx,float sy,float sz);
 bool Move(const std::string& name,float dx,float dy,float dz);
 bool Remove(const std::string& name);
 bool Collides(const std::string& a,const std::string& b) const;
 void Draw(const D3DVIEWPORT9& viewport);
 const std::string& Error() const { return error_; }
private:
 IDirect3DDevice9* device_;
 std::vector<Object> objects_;
 std::string error_;
 int Find(const std::string& name) const;
 bool Add(const std::string& name,float x,float y,float z,float sx,float sy,float sz,bool visible);
 void DrawBox(const Object& object);
};
