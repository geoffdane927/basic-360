#include "renderer.h"
#include <cstring>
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
void Renderer3D::DrawBox(const Object&o){
 float x=o.position.x,y=o.position.y,z=o.position.z,hx=o.size.x*0.5f,hy=o.size.y*0.5f,hz=o.size.z*0.5f;
 RendererVertex p[8]={{x-hx,y-hy,z-hz,0xff55c8ff},{x-hx,y+hy,z-hz,0xff55c8ff},{x+hx,y+hy,z-hz,0xff55c8ff},{x+hx,y-hy,z-hz,0xff55c8ff},{x-hx,y-hy,z+hz,0xff55c8ff},{x-hx,y+hy,z+hz,0xff55c8ff},{x+hx,y+hy,z+hz,0xff55c8ff},{x+hx,y-hy,z+hz,0xff55c8ff}};
 const int e[24]={0,1,1,2,2,3,3,0,4,5,5,6,6,7,7,4,0,4,1,5,2,6,3,7};
 RendererVertex lines[24];for(int i=0;i<24;++i)lines[i]=p[e[i]];
 device_->DrawPrimitiveUP(D3DPT_LINELIST,12,lines,sizeof(RendererVertex));
}
void Renderer3D::Draw(const D3DVIEWPORT9&vp){
 if(!device_)return;
 D3DVIEWPORT9 old;device_->GetViewport(&old);D3DVIEWPORT9 target=vp;device_->SetViewport(&target);
 D3DXMATRIX world,view,proj;D3DXMatrixIdentity(&world);
 D3DXVECTOR3 eye(0,4,-9),at(0,0,0),up(0,1,0);
 D3DXMatrixLookAtLH(&view,&eye,&at,&up);D3DXMatrixPerspectiveFovLH(&proj,0.85f,(float)vp.Width/(float)vp.Height,0.1f,100.0f);
 device_->SetTransform(D3DTS_WORLD,&world);device_->SetTransform(D3DTS_VIEW,&view);device_->SetTransform(D3DTS_PROJECTION,&proj);
 device_->SetVertexShader(0);device_->SetPixelShader(0);device_->SetFVF(RENDERER_FVF);
 device_->SetRenderState(D3DRS_LIGHTING,FALSE);device_->SetRenderState(D3DRS_ZENABLE,TRUE);
 for(size_t i=0;i<objects_.size();++i)if(objects_[i].visible)DrawBox(objects_[i]);
 D3DXMATRIX id;D3DXMatrixIdentity(&id);device_->SetTransform(D3DTS_WORLD,&id);device_->SetTransform(D3DTS_VIEW,&id);device_->SetTransform(D3DTS_PROJECTION,&id);
 device_->SetRenderState(D3DRS_ZENABLE,TRUE);device_->SetViewport(&old);
}
