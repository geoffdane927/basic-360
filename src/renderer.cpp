#include "renderer.h"
#include <cmath>

struct RendererVertex { float x,y,z; DWORD color; };
static const DWORD RENDERER_FVF=D3DFVF_XYZ|D3DFVF_DIFFUSE;
Renderer3D::Renderer3D():device_(0){}
void Renderer3D::SetDevice(IDirect3DDevice9* d){device_=d;}
void Renderer3D::Clear(){objects_.clear();error_.clear();}
int Renderer3D::Find(const std::string& n)const{for(size_t i=0;i<objects_.size();++i)if(objects_[i].name==n)return (int)i;return -1;}
bool Renderer3D::Add(const std::string& n,float x,float y,float z,float sx,float sy,float sz,bool visible){
 if(n.empty()){error_="object name cannot be empty";return false;}
 if(Find(n)>=0){error_="object already exists: "+n;return false;}
 if(objects_.size()>=128){error_="scene object limit (128) reached";return false;}
 if(sx<=0||sy<=0||sz<=0){error_="object dimensions must be positive";return false;}
 Object o;o.name=n;o.position=D3DXVECTOR3(x,y,z);o.size=D3DXVECTOR3(sx,sy,sz);o.visible=visible;objects_.push_back(o);error_.clear();return true;
}
bool Renderer3D::AddVisible(const std::string&n,float x,float y,float z,float sx,float sy,float sz){return Add(n,x,y,z,sx,sy,sz,true);}
bool Renderer3D::AddHitbox(const std::string&n,float x,float y,float z,float sx,float sy,float sz){return Add(n,x,y,z,sx,sy,sz,false);}
bool Renderer3D::Move(const std::string&n,float x,float y,float z){int i=Find(n);if(i<0){error_="unknown object: "+n;return false;}objects_[i].position+=D3DXVECTOR3(x,y,z);error_.clear();return true;}
bool Renderer3D::Remove(const std::string&n){int i=Find(n);if(i<0){error_="unknown object: "+n;return false;}objects_.erase(objects_.begin()+i);error_.clear();return true;}
bool Renderer3D::Collides(const std::string&a,const std::string&b)const{
 int ia=Find(a),ib=Find(b);if(ia<0||ib<0)return false;
 const Object&x=objects_[ia];const Object&y=objects_[ib];
 return fabsf(x.position.x-y.position.x)*2.0f<(x.size.x+y.size.x) &&
        fabsf(x.position.y-y.position.y)*2.0f<(x.size.y+y.size.y) &&
        fabsf(x.position.z-y.position.z)*2.0f<(x.size.z+y.size.z);
}

// Xbox 360's D3DDevice does not expose the desktop D3D9 SetTransform API.
// Project the box corners on the CPU and submit clip-space vertices instead.
static bool ProjectPoint(const D3DXVECTOR3& p,RendererVertex& out){
 const float eyeX=0.0f,eyeY=4.0f,eyeZ=-9.0f;
 const float forwardX=0.0f,forwardY=-0.4061385f,forwardZ=0.9138115f;
 const float rightX=1.0f,rightY=0.0f,rightZ=0.0f;
 const float upX=0.0f,upY=0.9138115f,upZ=0.4061385f;
 float dx=p.x-eyeX,dy=p.y-eyeY,dz=p.z-eyeZ;
 float cx=dx*rightX+dy*rightY+dz*rightZ;
 float cy=dx*upX+dy*upY+dz*upZ;
 float cz=dx*forwardX+dy*forwardY+dz*forwardZ;
 if(cz<0.15f)return false;
 const float tanHalf=0.45f;
 float nx=cx/(cz*tanHalf*(340.0f/266.0f));
 float ny=cy/(cz*tanHalf);
 // Preview occupies x=930..1270 and y=400..666 of the 1280x720 display.
 float sx=1100.0f+nx*133.0f;
 float sy=533.0f-ny*133.0f;
 out.x=(sx/640.0f)-1.0f;
 out.y=1.0f-(sy/360.0f);
 out.z=0.5f;
 out.color=0xff55c8ff;
 return true;
}
void Renderer3D::DrawBox(const Object&o){
 float x=o.position.x,y=o.position.y,z=o.position.z,hx=o.size.x*0.5f,hy=o.size.y*0.5f,hz=o.size.z*0.5f;
 D3DXVECTOR3 p[8]={
  D3DXVECTOR3(x-hx,y-hy,z-hz),D3DXVECTOR3(x-hx,y+hy,z-hz),
  D3DXVECTOR3(x+hx,y+hy,z-hz),D3DXVECTOR3(x+hx,y-hy,z-hz),
  D3DXVECTOR3(x-hx,y-hy,z+hz),D3DXVECTOR3(x-hx,y+hy,z+hz),
  D3DXVECTOR3(x+hx,y+hy,z+hz),D3DXVECTOR3(x+hx,y-hy,z+hz)
 };
 const int edges[24]={0,1,1,2,2,3,3,0,4,5,5,6,6,7,7,4,0,4,1,5,2,6,3,7};
 RendererVertex lines[24];int count=0;
 for(int i=0;i<24;i+=2){
  RendererVertex a,b;
  if(ProjectPoint(p[edges[i]],a)&&ProjectPoint(p[edges[i+1]],b)){lines[count++]=a;lines[count++]=b;}
 }
 if(count){device_->SetFVF(RENDERER_FVF);device_->DrawPrimitiveUP(D3DPT_LINELIST,count/2,lines,sizeof(RendererVertex));}
}
void Renderer3D::Draw(const D3DVIEWPORT9&vp){
 (void)vp;
 if(!device_)return;
 device_->SetVertexShader(0);device_->SetPixelShader(0);device_->SetFVF(RENDERER_FVF);
 for(size_t i=0;i<objects_.size();++i)if(objects_[i].visible)DrawBox(objects_[i]);
}
