#include <xtl.h>
#include <xinput.h>
#include <d3d9.h>
#include <d3dx9.h>
#include <direct.h>
#include <string>
#include <vector>
#include <cstdio>
#include <cstring>
#include <sstream>
#include <cmath>
#include "interpreter.h"
#include "renderer.h"
#include "physics.h"
#include "montserrat_font.h" // Generated from Montserrat-Regular.ttf before each build.
#include <map>
#pragma comment(lib,"d3d9.lib")
#pragma comment(lib,"d3dx9.lib")
#pragma comment(lib,"xapilib.lib")

static IDirect3D9* d3d=0; static IDirect3DDevice9* dev=0; static IDirect3DTexture9* textTexture=0;
static std::vector<std::string> code, consoleLines;
static std::string filename="Hdd1:\\Basic360\\untitled.bas", status="Ready";
static int cx=0,cy=0,top=0,focus=1;
static bool alive=true,dirty=false,docsOpen=true,consoleOpen=true,runMode=false,waiting=false,ctrlDown=false;
static std::string prompt,inputText;
static DWORD lastButtons=0;
struct V2 { float x,y,z,rhw; DWORD color; };
static const DWORD FVF2=D3DFVF_XYZRHW|D3DFVF_DIFFUSE;
struct V3 { float x,y,z; };
static const DWORD FVF3=D3DFVF_XYZ;
static std::vector<std::string> projectFiles; static bool fileDialog=false; static int fileSelection=0,fileTop=0;
static void PumpInput(); static void Render();
struct DrawCommand { std::string name; std::vector<double> a; };
static std::vector<DrawCommand> drawCommands; static Renderer3D sceneRenderer; static PhysicsWorld* physicsWorld=0; static std::map<std::string,D3DXVECTOR3> physicsPrevious;
static void Graphics(const std::string& name,const std::vector<double>& a){if(name=="clear"){drawCommands.clear();sceneRenderer.Clear();if(physicsWorld){delete physicsWorld;physicsWorld=0;}physicsPrevious.clear();}else if(name=="cube"){float q=(float)a[0];if(q<0.1f)q=0.1f;if(q>3.0f)q=3.0f;sceneRenderer.AddVisible("__cube",0,0,0,q*2,q*2,q*2);}else{DrawCommand c;c.name=name;c.a=a;drawCommands.push_back(c);if(drawCommands.size()>100)drawCommands.erase(drawCommands.begin(),drawCommands.begin()+drawCommands.size()-100);}}
static bool Scene(const std::string& op,const std::vector<BasicInterpreter::Value>& a){
 if(op=="clear"){sceneRenderer.Clear();return true;}
 if(op=="visible"||op=="hitbox")return op=="visible"?
  sceneRenderer.AddVisible(a[0].string,(float)a[1].Number(),(float)a[2].Number(),(float)a[3].Number(),(float)a[4].Number(),(float)a[5].Number(),(float)a[6].Number()):
  sceneRenderer.AddHitbox(a[0].string,(float)a[1].Number(),(float)a[2].Number(),(float)a[3].Number(),(float)a[4].Number(),(float)a[5].Number(),(float)a[6].Number());
 if(op=="move")return sceneRenderer.Move(a[0].string,(float)a[1].Number(),(float)a[2].Number(),(float)a[3].Number());
 if(op=="remove")return sceneRenderer.Remove(a[0].string);
 return false;
}
static bool Collision(const std::string& a,const std::string& b){return sceneRenderer.Collides(a,b);}
static bool Physics(const std::string&op,const std::vector<BasicInterpreter::Value>&a){
 if(op=="enable"){if(!physicsWorld)physicsWorld=new PhysicsWorld();return physicsWorld!=0;}
 if(!physicsWorld)return false;
 if(op=="physics_body2d")return physicsWorld->Add2D(a[0].string,(float)a[1].Number(),(float)a[2].Number(),(float)a[3].Number(),(float)a[4].Number(),(float)a[5].Number());
 if(op=="physics_body3d"){
  bool ok=physicsWorld->Add3D(a[0].string,(float)a[1].Number(),(float)a[2].Number(),(float)a[3].Number(),(float)a[4].Number(),(float)a[5].Number(),(float)a[6].Number(),(float)a[7].Number());
  if(ok){ok=sceneRenderer.AddVisible(a[0].string,(float)a[1].Number(),(float)a[2].Number(),(float)a[3].Number(),(float)a[4].Number(),(float)a[5].Number(),(float)a[6].Number());physicsPrevious[a[0].string]=D3DXVECTOR3((float)a[1].Number(),(float)a[2].Number(),(float)a[3].Number());}return ok;
 }
 if(op=="physics_push")return physicsWorld->Push(a[0].string,(float)a[1].Number(),(float)a[2].Number(),(float)a[3].Number());
 if(op=="physics_ground"){physicsWorld->SetGround((float)a[0].Number());return true;}
 if(op=="physics_step"){
  if(!physicsWorld->Step((float)a[0].Number()))return false;
  for(int i=0;i<physicsWorld->Count();++i){const PhysicsWorld::Body&b=physicsWorld->Get(i);if(!b.is2D){D3DXVECTOR3&old=physicsPrevious[b.name];sceneRenderer.Move(b.name,b.x-old.x,b.y-old.y,b.z-old.z);old=D3DXVECTOR3(b.x,b.y,b.z);}}
  return true;
 }
 return false;
}
static double Gamepad(const std::string&name){
 XINPUT_STATE s;if(XInputGetState(0,&s)!=ERROR_SUCCESS)return 0;DWORD b=s.Gamepad.wButtons;
 if(name=="A")return (b&XINPUT_GAMEPAD_A)?1:0;if(name=="B")return (b&XINPUT_GAMEPAD_B)?1:0;
 if(name=="X")return (b&XINPUT_GAMEPAD_X)?1:0;if(name=="Y")return (b&XINPUT_GAMEPAD_Y)?1:0;
 if(name=="UP")return (b&XINPUT_GAMEPAD_DPAD_UP)?1:0;if(name=="DOWN")return (b&XINPUT_GAMEPAD_DPAD_DOWN)?1:0;
 if(name=="LEFT")return (b&XINPUT_GAMEPAD_DPAD_LEFT)?1:0;if(name=="RIGHT")return (b&XINPUT_GAMEPAD_DPAD_RIGHT)?1:0;
 if(name=="START")return (b&XINPUT_GAMEPAD_START)?1:0;if(name=="BACK")return (b&XINPUT_GAMEPAD_BACK)?1:0;
 if(name=="LX")return s.Gamepad.sThumbLX/32767.0;if(name=="LY")return s.Gamepad.sThumbLY/32767.0;
 if(name=="RX")return s.Gamepad.sThumbRX/32767.0;if(name=="RY")return s.Gamepad.sThumbRY/32767.0;
 if(name=="LT")return s.Gamepad.bLeftTrigger/255.0;if(name=="RT")return s.Gamepad.bRightTrigger/255.0;return 0;
}


struct TextVertex { float x,y,z,rhw; DWORD color; float u,v; };
static const DWORD TEXT_FVF=D3DFVF_XYZRHW|D3DFVF_DIFFUSE|D3DFVF_TEX1;
static int GlyphFor(unsigned char ch){if(ch<32||ch>126)ch='?';return (int)ch-32;}
static int TextWidth(const std::string&s){int w=0;for(size_t i=0;i<s.size();++i)w+=g_MontserratGlyphs[GlyphFor((unsigned char)s[i])].advance;return w;}
static bool InitTextFont(){
 if(!dev)return false;
 if(FAILED(dev->CreateTexture(MONTSERRAT_ATLAS_WIDTH,MONTSERRAT_ATLAS_HEIGHT,1,0,D3DFMT_A8R8G8B8,D3DPOOL_DEFAULT,&textTexture,0)))return false;
 D3DLOCKED_RECT lock;if(FAILED(textTexture->LockRect(0,&lock,0,0)))return false;
 for(int y=0;y<MONTSERRAT_ATLAS_HEIGHT;++y){
  DWORD*dst=(DWORD*)((BYTE*)lock.pBits+y*lock.Pitch);
  for(int x=0;x<MONTSERRAT_ATLAS_WIDTH;++x)dst[x]=g_MontserratPixels[y*MONTSERRAT_ATLAS_WIDTH+x];
 }
 textTexture->UnlockRect(0);return true;
}
static void Text(int x,int y,const std::string&s,DWORD c,int width=1200){
 if(!dev||!textTexture)return;
 std::vector<TextVertex> v;v.reserve(s.size()*6);int pen=x;
 for(size_t i=0;i<s.size();++i){
  const MontserratGlyph&g=g_MontserratGlyphs[GlyphFor((unsigned char)s[i])];
  if(pen+g.advance>x+width)break;
  if(g.w>0&&g.h>0){
   float x0=(float)pen,x1=x0+g.w,y0=(float)(y+g.yOffset),y1=y0+g.h;
   float u0=(float)g.x/(float)MONTSERRAT_ATLAS_WIDTH,v0=(float)g.y/(float)MONTSERRAT_ATLAS_HEIGHT;
   float u1=(float)(g.x+g.w)/(float)MONTSERRAT_ATLAS_WIDTH,v1=(float)(g.y+g.h)/(float)MONTSERRAT_ATLAS_HEIGHT;
   TextVertex q[6]={{x0,y0,0,1,c,u0,v0},{x1,y0,0,1,c,u1,v0},{x1,y1,0,1,c,u1,v1},{x0,y0,0,1,c,u0,v0},{x1,y1,0,1,c,u1,v1},{x0,y1,0,1,c,u0,v1}};
   for(int k=0;k<6;++k)v.push_back(q[k]);
  }
  pen+=g.advance;
 }
 if(v.empty())return;
 dev->SetTexture(0,textTexture);dev->SetVertexShader(0);dev->SetPixelShader(0);dev->SetFVF(TEXT_FVF);
 dev->SetRenderState(D3DRS_ALPHABLENDENABLE,TRUE);dev->SetRenderState(D3DRS_SRCBLEND,D3DBLEND_SRCALPHA);dev->SetRenderState(D3DRS_DESTBLEND,D3DBLEND_INVSRCALPHA);
 dev->SetTextureStageState(0,D3DTSS_COLOROP,D3DTOP_MODULATE);dev->SetTextureStageState(0,D3DTSS_COLORARG1,D3DTA_TEXTURE);dev->SetTextureStageState(0,D3DTSS_COLORARG2,D3DTA_DIFFUSE);
 dev->SetTextureStageState(0,D3DTSS_ALPHAOP,D3DTOP_MODULATE);dev->SetTextureStageState(0,D3DTSS_ALPHAARG1,D3DTA_TEXTURE);dev->SetTextureStageState(0,D3DTSS_ALPHAARG2,D3DTA_DIFFUSE);
 dev->SetSamplerState(0,D3DSAMP_MINFILTER,D3DTEXF_LINEAR);dev->SetSamplerState(0,D3DSAMP_MAGFILTER,D3DTEXF_LINEAR);
 dev->DrawPrimitiveUP(D3DPT_TRIANGLELIST,(UINT)(v.size()/3),&v[0],sizeof(TextVertex));
 dev->SetTexture(0,0);dev->SetRenderState(D3DRS_ALPHABLENDENABLE,FALSE);
}
static DWORD RGB(int r,int g,int b){return D3DCOLOR_XRGB(r,g,b);}
static void Quad(float x,float y,float w,float h,DWORD c){
 V2 v[6]={{x,y,0,1,c},{x+w,y,0,1,c},{x+w,y+h,0,1,c},{x,y,0,1,c},{x+w,y+h,0,1,c},{x,y+h,0,1,c}};
 dev->SetVertexShader(0);dev->SetPixelShader(0);dev->SetFVF(FVF2);dev->DrawPrimitiveUP(D3DPT_TRIANGLELIST,2,v,sizeof(V2));
}
static void Edge(float x,float y,float w,float h,DWORD c){
 V2 v[8]={{x,y,0,1,c},{x+w,y,0,1,c},{x+w,y,0,1,c},{x+w,y+h,0,1,c},{x+w,y+h,0,1,c},{x,y+h,0,1,c},{x,y+h,0,1,c},{x,y,0,1,c}};
 dev->SetFVF(FVF2);dev->DrawPrimitiveUP(D3DPT_LINELIST,4,v,sizeof(V2));
}
static void AddConsole(const std::string&s){std::istringstream in(s);std::string l;while(std::getline(in,l))consoleLines.push_back(l);if(consoleLines.size()>80)consoleLines.erase(consoleLines.begin(),consoleLines.begin()+consoleLines.size()-80);}
static std::string Output(const std::string&s,bool clear){if(clear){consoleLines.clear();return "";}AddConsole(s);return "";}
static std::string Input(const std::string&p){prompt=p;inputText.clear();waiting=true;while(waiting&&alive){PumpInput();Render();Sleep(10);}return inputText;}
static void RefreshFileList(){
 projectFiles.clear();WIN32_FIND_DATAA fd;HANDLE h=FindFirstFileA("Hdd1:\\Basic360\\*.bas",&fd);
 if(h!=INVALID_HANDLE_VALUE){do{if(!(fd.dwFileAttributes&FILE_ATTRIBUTE_DIRECTORY))projectFiles.push_back(fd.cFileName);}while(FindNextFileA(h,&fd));FindClose(h);}
 if(projectFiles.empty())projectFiles.push_back("(no .bas files)");
 if(fileSelection>=(int)projectFiles.size())fileSelection=(int)projectFiles.size()-1;
 if(fileSelection<0)fileSelection=0;
}
static void KeepFileSelectionVisible(){if(fileSelection<fileTop)fileTop=fileSelection;if(fileSelection>=fileTop+12)fileTop=fileSelection-11;}
static bool ValidFileName(const std::string&name){
 if(name.empty()||name=="."||name==".."||name.find_first_of("\\/:*?\"<>|")!=std::string::npos)return false;
 return name.size()<=48;
}
static void SaveAs(){
 std::string name=Input("Save as (filename.bas):");
 if(name.empty()){status="Save cancelled";return;}
 if(name.size()<4||name.substr(name.size()-4)!=".bas")name+=".bas";
 if(!ValidFileName(name)){status="Invalid filename - use letters, numbers, - and _";return;}
 _mkdir("Hdd1:\\Basic360");
 filename="Hdd1:\\Basic360\\"+name;
 Save();
}
static void Save(){
 if(filename.empty()){SaveAs();return;}
 _mkdir("Hdd1:\\Basic360");
 FILE*f=fopen(filename.c_str(),"wb");if(!f){status="Save failed - check Hdd1:\\Basic360";return;}
 bool ok=true;
 for(size_t i=0;i<code.size();++i){if(fwrite(code[i].c_str(),1,code[i].size(),f)!=code[i].size()||fwrite("\r\n",1,2,f)!=2){ok=false;break;}}
 if(fclose(f)!=0)ok=false;
 if(!ok){status="Save failed while writing file";return;}
 dirty=false;status="Saved "+filename;RefreshFileList();
}
static void Load(){
 FILE*f=fopen(filename.c_str(),"rb");if(!f){status="File not found: "+filename;return;}
 std::vector<std::string> loaded;char b[512];while(fgets(b,sizeof(b),f)){std::string s=b;while(!s.empty()&&(s[s.size()-1]=='\n'||s[s.size()-1]=='\r'))s.erase(s.size()-1);loaded.push_back(s);}fclose(f);
 code.swap(loaded);if(code.empty())code.push_back("");cx=cy=top=0;dirty=false;status="Loaded "+filename;
}
static bool ConfirmDocumentChange(const std::string&action){
 if(!dirty)return true;
 std::string answer=Input("Save changes before "+action+"? y/n");
 if(answer=="y"||answer=="Y"){Save();if(dirty){status="Could not save - action cancelled";return false;}return true;}
 if(answer=="n"||answer=="N")return true;
 status="Cancelled";return false;
}
static void OpenSelectedFile(){
 if(projectFiles.empty()||projectFiles[fileSelection]=="(no .bas files)"){status="No BASIC files found";fileDialog=false;return;}
 filename="Hdd1:\\Basic360\\"+projectFiles[fileSelection];fileDialog=false;Load();
}
static void OpenDialog(){if(!ConfirmDocumentChange("opening another file"))return;RefreshFileList();fileDialog=true;fileSelection=0;fileTop=0;status="Choose a .bas file and press A/Enter";}
static void NewFile(){if(!ConfirmDocumentChange("creating a new file"))return;fileDialog=false;code.clear();code.push_back("");cx=cy=top=0;dirty=false;filename.clear();status="New file - use Save to name it";}
static void Insert(char c){while(cy>=(int)code.size())code.push_back("");std::string&s=code[cy];if(cx>(int)s.size())cx=(int)s.size();s.insert(s.begin()+cx,c);++cx;dirty=true;}
static void Back(){if(cy>=(int)code.size())return;if(cx>0){code[cy].erase(cx-1,1);--cx;}else if(cy>0){cx=(int)code[cy-1].size();code[cy-1]+=code[cy];code.erase(code.begin()+cy);--cy;}dirty=true;}
static void Newline(){while(cy>=(int)code.size())code.push_back("");std::string tail=code[cy].substr(cx);code[cy].erase(cx);int indent=0;while(indent<(int)code[cy].size()&&code[cy][indent]==' ')++indent;if(code[cy].find(':')!=std::string::npos)indent+=4;code.insert(code.begin()+cy+1,tail);++cy;cx=0;for(int i=0;i<indent;++i)Insert(' ');dirty=true;}
static void KeepCursorVisible(){if(cy<top)top=cy;if(cy>=top+23)top=cy-22;}
static void DrawPreview(){
 Quad(930,360,340,306,RGB(12,18,25));Edge(930,360,340,306,RGB(70,125,170));Text(946,370,"GRAPHICS PREVIEW",RGB(255,210,90));
 for(size_t i=0;i<drawCommands.size();++i){DrawCommand &c=drawCommands[i];
  if(c.name=="rect"){float x=(float)c.a[0],y=(float)c.a[1],w=(float)c.a[2],h=(float)c.a[3];Quad(940+x,400+y,w,h,RGB(65,160,225));}
  else if(c.name=="line"){V2 v[2]={{940+(float)c.a[0],400+(float)c.a[1],0,1,RGB(245,190,70)},{940+(float)c.a[2],400+(float)c.a[3],0,1,RGB(245,190,70)}};dev->SetFVF(FVF2);dev->DrawPrimitiveUP(D3DPT_LINELIST,1,v,sizeof(V2));}
  else if(c.name=="circle"){float x=940+(float)c.a[0],y=400+(float)c.a[1],r=(float)c.a[2];for(int j=0;j<32;++j){float a=j*6.2831853f/32,b=(j+1)*6.2831853f/32;V2 v[2]={{x+cosf(a)*r,y+sinf(a)*r,0,1,RGB(90,220,150)},{x+cosf(b)*r,y+sinf(b)*r,0,1,RGB(90,220,150)}};dev->SetFVF(FVF2);dev->DrawPrimitiveUP(D3DPT_LINELIST,1,v,sizeof(V2));}}
 }
 if(physicsWorld){for(int pi=0;pi<physicsWorld->Count();++pi){const PhysicsWorld::Body&b=physicsWorld->Get(pi);if(b.is2D)Quad(940+b.x-b.w*0.5f,400+b.y-b.h*0.5f,b.w,b.h,RGB(90,220,150));}}
 D3DVIEWPORT9 vp;vp.X=930;vp.Y=400;vp.Width=340;vp.Height=266;vp.MinZ=0.0f;vp.MaxZ=1.0f;sceneRenderer.Draw(vp);
 if(drawCommands.empty())Text(946,635,"Use visible() and hitbox() to build a scene",RGB(125,145,165));
}
static void DrawDocs(){
 if(!docsOpen)return;
 Quad(930,48,340,340,RGB(27,33,43));Edge(930,48,340,340,RGB(70,125,170));
 Text(948,60,"LANGUAGE REFERENCE",RGB(255,210,90),300);
 Text(948,94,"Variables / output",RGB(115,200,255));
 Text(948,118,"score = 10   print(score)",RGB(225,230,238));
 Text(948,142,"name = input(\"Name? \")",RGB(225,230,238));
 Text(948,180,"Decisions / loops",RGB(115,200,255));
 Text(948,204,"if score > 5:   for i in range(10):",RGB(225,230,238));
 Text(948,240,"3D scene",RGB(115,200,255));
 Text(948,264,"visible(name,x,y,z,w,h,d)",RGB(225,230,238));
 Text(948,288,"hitbox(...)  move(name,dx,dy,dz)",RGB(225,230,238));
 Text(948,312,"collides(a,b)  remove(name)",RGB(225,230,238));
 Text(948,342,"Input: button(\"A\") / button(\"LX\")",RGB(115,200,255));
 Text(948,366,"Physics: physics_enable(); physics_step(dt)",RGB(225,230,238));
}
static void Render(){
 if(!dev)return;dev->Clear(0,0,D3DCLEAR_TARGET|D3DCLEAR_ZBUFFER,RGB(15,19,26),1,0);
 if(SUCCEEDED(dev->BeginScene())){
  Quad(0,0,1280,42,RGB(29,39,52));Text(16,10,"BASIC-360",RGB(255,210,90));Text(170,10,"File: New Ctrl+N  Open F3  Save F2   Run F5",RGB(205,215,230));Text(900,10,"A: Select   B: Back   LB/RB: Panel",RGB(130,190,230));
  Quad(0,42,178,625,RGB(23,29,38));Text(14,56,"PROJECT",RGB(255,210,90));Text(22,88,"v  BASIC360",RGB(170,205,235));for(int fi=0;fi<(int)projectFiles.size()&&fi<10;++fi)Text(34,116+fi*27,projectFiles[fi],focus==0&&fileSelection==fi?RGB(255,210,90):RGB(220,225,235),138);Text(14,410,"WORKSPACE",RGB(255,210,90));Text(22,254,"Editor",focus==1?RGB(255,210,90):RGB(180,190,205));Text(22,282,"Graphics",focus==2?RGB(255,210,90):RGB(180,190,205));Text(22,310,"Console",focus==3?RGB(255,210,90):RGB(180,190,205));
  Quad(178,42,742,625,RGB(20,25,33));Quad(178,42,742,34,RGB(34,43,56));Text(194,50,filename.find("hello.bas")!=std::string::npos?"hello.bas":"untitled.bas",RGB(255,210,90));Text(320,50,dirty?"* modified":"saved",RGB(130,155,175));
  for(int i=0;i<23&&top+i<(int)code.size();++i){int y=86+i*23;if(top+i==cy)Quad(188,y-2,720,22,RGB(35,48,64));char n[16];sprintf(n,"%03d",top+i+1);Text(194,y,n,RGB(90,115,140));Text(244,y,code[top+i],RGB(225,230,238),680);}
  if(focus==1&&!runMode)Text(244+TextWidth(code[cy].substr(0,cx)),86+(cy-top)*23,"_",RGB(255,210,90));
  if(consoleOpen){Quad(178,574,742,93,RGB(13,17,23));Text(194,582,"OUTPUT / CONSOLE",RGB(255,210,90));int st=(int)consoleLines.size()-3;if(st<0)st=0;for(int i=st;i<(int)consoleLines.size();++i)Text(194,606+(i-st)*19,consoleLines[i],RGB(205,220,230));}
  Quad(930,42,350,625,RGB(22,28,37));DrawPreview();DrawDocs();
  if(waiting){Quad(330,300,620,90,RGB(40,49,63));Edge(330,300,620,90,RGB(100,170,220));Text(350,318,prompt,RGB(255,255,255),580);Text(350,350,inputText+"_",RGB(255,210,90),580);}
  
  if(fileDialog){Quad(300,150,680,420,RGB(28,36,48));Edge(300,150,680,420,RGB(95,155,205));Text(330,170,"OPEN BASIC FILE",RGB(255,210,90));Text(330,202,"Hdd1:\\Basic360\\*.bas",RGB(150,195,225));for(int fi=fileTop;fi<(int)projectFiles.size()&&fi<fileTop+12;++fi){int fy=238+(fi-fileTop)*25;if(fi==fileSelection)Quad(320,fy-3,640,23,RGB(48,67,88));Text(340,fy,projectFiles[fi],fi==fileSelection?RGB(255,210,90):RGB(225,230,238),600);}Text(330,545,"UP/DOWN select   A/ENTER open   B/ESC cancel",RGB(150,195,225));}
  Quad(0,667,1280,53,RGB(29,39,52));Text(14,678,"F1 Docs   F2 Save   F3 Open   F4 Save As   F5 Run   Ctrl+N New",RGB(145,190,225));Text(14,699,status,RGB(255,210,90));
  dev->EndScene();
 }dev->Present(0,0,0,0);
}
static void Run(){
 std::string src;for(size_t i=0;i<code.size();++i)src+=code[i]+"\n";consoleLines.clear();drawCommands.clear();sceneRenderer.Clear();if(physicsWorld){delete physicsWorld;physicsWorld=0;}physicsPrevious.clear();runMode=true;focus=2;
 BasicInterpreter vm(Output,Input,Graphics,Scene,Collision,Physics,Gamepad);if(!vm.Run(src))AddConsole("ERROR: "+vm.Error());AddConsole("=== program finished ===");status="Finished - F5 runs again; F1 toggles docs";
}
static void Activate(){if(focus==0){OpenDialog();}else if(focus==1){status="Editor focused - type code";}else if(focus==2){runMode=!runMode;status=runMode?"Graphics preview active":"Graphics preview paused";}else{consoleOpen=!consoleOpen;status=consoleOpen?"Console shown":"Console hidden";}}
static void Controller(){
 for(DWORD p=0;p<4;++p){XINPUT_STATE s;if(XInputGetState(p,&s)!=ERROR_SUCCESS)continue;DWORD b=s.Gamepad.wButtons,edge=b&~lastButtons;lastButtons=b;
  if(fileDialog){if(edge&XINPUT_GAMEPAD_DPAD_UP&&fileSelection>0){--fileSelection;KeepFileSelectionVisible();}if(edge&XINPUT_GAMEPAD_DPAD_DOWN&&fileSelection+1<(int)projectFiles.size()){++fileSelection;KeepFileSelectionVisible();}if(edge&XINPUT_GAMEPAD_A)OpenSelectedFile();if(edge&XINPUT_GAMEPAD_B){fileDialog=false;status="Open cancelled";}continue;}
  if(edge&XINPUT_GAMEPAD_DPAD_UP){if(focus==0){if(fileSelection>0)--fileSelection;}else if(focus==1&&cy>0){--cy;if(cx>(int)code[cy].size())cx=(int)code[cy].size();KeepCursorVisible();}else focus=(focus+3)%4;}
  if(edge&XINPUT_GAMEPAD_DPAD_DOWN){if(focus==0){if(fileSelection+1<(int)projectFiles.size())++fileSelection;}else if(focus==1&&cy+1<(int)code.size()){++cy;if(cx>(int)code[cy].size())cx=(int)code[cy].size();KeepCursorVisible();}else focus=(focus+1)%4;}
  if(edge&XINPUT_GAMEPAD_DPAD_LEFT){if(focus==1&&cx>0)--cx;else if(focus==1)focus=0;else focus=(focus+3)%4;}
  if(edge&XINPUT_GAMEPAD_DPAD_RIGHT){if(focus==1&&cx<(int)code[cy].size())++cx;else if(focus==1)focus=2;else focus=(focus+1)%4;}
  if(edge&XINPUT_GAMEPAD_A)Activate();
  if(edge&XINPUT_GAMEPAD_B){if(docsOpen)docsOpen=false;else if(runMode)runMode=false;else focus=1;}
  if(edge&XINPUT_GAMEPAD_X)docsOpen=!docsOpen;
  if(edge&XINPUT_GAMEPAD_Y)consoleOpen=!consoleOpen;
  if(edge&XINPUT_GAMEPAD_LEFT_SHOULDER)focus=(focus+3)%4;
  if(edge&XINPUT_GAMEPAD_RIGHT_SHOULDER)focus=(focus+1)%4;
 }
}
static void PumpInput(){
 Controller();
 for(DWORD p=0;p<4;++p){XINPUT_KEYSTROKE k;while(XInputGetKeystroke(p,0,&k)==ERROR_SUCCESS){WORD v=k.VirtualKey;if(v==VK_CONTROL){ctrlDown=(k.Flags&XINPUT_KEYSTROKE_KEYDOWN)!=0;continue;}if(!(k.Flags&XINPUT_KEYSTROKE_KEYDOWN))continue;bool ctrl=ctrlDown;
  if(waiting){if(v==VK_ESCAPE){waiting=false;inputText.clear();}else if(v==VK_RETURN)waiting=false;else if(v==VK_BACK&&!inputText.empty())inputText.erase(inputText.size()-1);else if(k.Unicode>=32&&k.Unicode<127)inputText+=(char)k.Unicode;continue;}
  if(v==VK_ESCAPE){if(fileDialog){fileDialog=false;status="Open cancelled";}else if(runMode)runMode=false;else docsOpen=false;continue;}
  if(ctrl&&v=='S'){Save();continue;}if(ctrl&&v=='O'){OpenDialog();continue;}if(ctrl&&v=='N'){NewFile();continue;}if(ctrl&&v=='Q'){alive=false;continue;}
  if(fileDialog){if(v==VK_UP&&fileSelection>0){--fileSelection;KeepFileSelectionVisible();}else if(v==VK_DOWN&&fileSelection+1<(int)projectFiles.size()){++fileSelection;KeepFileSelectionVisible();}else if(v==VK_RETURN)OpenSelectedFile();continue;}
  if(v==VK_F1){docsOpen=!docsOpen;continue;}if(v==VK_F2){Save();continue;}if(v==VK_F3){OpenDialog();continue;}if(v==VK_F4){SaveAs();continue;}if(v==VK_F5){Run();continue;}
  if(focus!=1||runMode)continue;
  if(v==VK_LEFT){if(cx>0)--cx;else if(cy>0){--cy;cx=(int)code[cy].size();}}
  else if(v==VK_RIGHT){if(cx<(int)code[cy].size())++cx;else if(cy+1<(int)code.size()){++cy;cx=0;}}
  else if(v==VK_UP){if(cy>0)--cy;if(cx>(int)code[cy].size())cx=(int)code[cy].size();}
  else if(v==VK_DOWN){if(cy+1<(int)code.size())++cy;if(cx>(int)code[cy].size())cx=(int)code[cy].size();}
  else if(v==VK_BACK)Back();else if(v==VK_RETURN)Newline();else if(v==VK_TAB){for(int i=0;i<4;++i)Insert(' ');}else if(k.Unicode>=32&&k.Unicode<127)Insert((char)k.Unicode);
  KeepCursorVisible();
 }}
}
int main(){
 _mkdir("Hdd1:\\Basic360");FILE*ex=fopen("Hdd1:\\Basic360\\hello.bas","rb");if(!ex){ex=fopen("Hdd1:\\Basic360\\hello.bas","wb");if(ex){const char*demo="# BASIC-360 3D collision demo\r\nvisible(\\"player\\", 0, 0, 0, 1, 1, 1)\r\nhitbox(\\"wall\\", 3, 0, 0, 1, 3, 5)\r\nstep = 0\r\nwhile step < 5:\r\n    move(\\"player\\", 1, 0, 0)\r\n    if collides(\\"player\\", \\"wall\\"):\r\n        print(\\"Collision!\\")\r\n        step = 5\r\n    else:\r\n        print(\\"Moving...\\")\r\n        step = step + 1\r\n";fwrite(demo,1,strlen(demo),ex);fclose(ex);}}else fclose(ex);code.push_back("# BASIC-360 graphical IDE");code.push_back("print(\"Hello from Xbox 360!\")");code.push_back("");RefreshFileList();
 d3d=Direct3DCreate9(D3D_SDK_VERSION);if(!d3d)return 0;D3DPRESENT_PARAMETERS pp;ZeroMemory(&pp,sizeof(pp));pp.BackBufferWidth=1280;pp.BackBufferHeight=720;pp.BackBufferFormat=D3DFMT_X8R8G8B8;pp.BackBufferCount=1;pp.SwapEffect=D3DSWAPEFFECT_DISCARD;pp.Windowed=FALSE;pp.EnableAutoDepthStencil=TRUE;pp.AutoDepthStencilFormat=D3DFMT_D24S8;
 if(FAILED(d3d->CreateDevice(D3DADAPTER_DEFAULT,D3DDEVTYPE_HAL,0,D3DCREATE_HARDWARE_VERTEXPROCESSING,&pp,&dev)))return 0;
 if(!InitTextFont())return 0;sceneRenderer.SetDevice(dev);
 while(alive){PumpInput();Render();Sleep(8);}if(textTexture)textTexture->Release();if(dev)dev->Release();if(d3d)d3d->Release();return 0;
}