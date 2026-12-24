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
#pragma comment(lib,"d3d9.lib")
#pragma comment(lib,"d3dx9.lib")
#pragma comment(lib,"xapilib.lib")

static IDirect3D9* d3d=0; static IDirect3DDevice9* dev=0; static ID3DXFont* font=0;
static std::vector<std::string> code, consoleLines;
static std::string filename="Hdd1:\\Basic360\\untitled.bas", status="Ready";
static int cx=0,cy=0,top=0,focus=1,selectedFile=0;
static bool alive=true,dirty=false,docsOpen=true,consoleOpen=true,runMode=false,waiting=false,ctrlDown=false;
static std::string prompt,inputText;
static DWORD lastButtons=0;
struct V2 { float x,y,z,rhw; DWORD color; };
static const DWORD FVF2=D3DFVF_XYZRHW|D3DFVF_DIFFUSE;
struct V3 { float x,y,z; };
static const DWORD FVF3=D3DFVF_XYZ;
static std::vector<std::string> projectFiles;
static void PumpInput(); static void Render();
struct DrawCommand { std::string name; std::vector<double> a; };
static std::vector<DrawCommand> drawCommands; static bool cubeRequested=false; static float cubeScale=1.0f;
static void Graphics(const std::string& name,const std::vector<double>& a){if(name=="clear"){drawCommands.clear();cubeRequested=false;}else if(name=="cube"){cubeRequested=true;cubeScale=(float)a[0];if(cubeScale<0.1f)cubeScale=0.1f;if(cubeScale>3.0f)cubeScale=3.0f;}else{DrawCommand c;c.name=name;c.a=a;drawCommands.push_back(c);if(drawCommands.size()>100)drawCommands.erase(drawCommands.begin());}}

static void Text(int x,int y,const std::string&s,DWORD c,int width=1200){
 if(!font)return; std::wstring w; for(size_t i=0;i<s.size();++i) w+=(unsigned char)s[i]<128?(wchar_t)(unsigned char)s[i]:L'?';
 RECT r={x,y,x+width,y+22}; font->DrawTextW(0,w.c_str(),-1,&r,DT_NOCLIP,c);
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
static void Save(){
 FILE*f=fopen(filename.c_str(),"wb");if(!f){status="Save failed - check storage device";return;}
 for(size_t i=0;i<code.size();++i){fwrite(code[i].c_str(),1,code[i].size(),f);fwrite("\r\n",1,2,f);}fclose(f);dirty=false;status="Saved "+filename;
}
static void Load(){
 FILE*f=fopen(filename.c_str(),"rb");if(!f){status="File not found: "+filename;return;}
 code.clear();char b[512];while(fgets(b,sizeof(b),f)){std::string s=b;while(!s.empty()&&(s[s.size()-1]=='\n'||s[s.size()-1]=='\r'))s.erase(s.size()-1);code.push_back(s);}fclose(f);if(code.empty())code.push_back("");cx=cy=top=0;dirty=false;status="Loaded "+filename;
}
static void NewFile(){code.clear();code.push_back("");cx=cy=top=0;dirty=false;filename="Hdd1:\\Basic360\\untitled.bas";status="New file";}
static void Insert(char c){while(cy>=(int)code.size())code.push_back("");std::string&s=code[cy];if(cx>(int)s.size())cx=(int)s.size();s.insert(s.begin()+cx,c);++cx;dirty=true;}
static void Back(){if(cy>=(int)code.size())return;if(cx>0){code[cy].erase(cx-1,1);--cx;}else if(cy>0){cx=(int)code[cy-1].size();code[cy-1]+=code[cy];code.erase(code.begin()+cy);--cy;}dirty=true;}
static void Newline(){while(cy>=(int)code.size())code.push_back("");std::string tail=code[cy].substr(cx);code[cy].erase(cx);int indent=0;while(indent<(int)code[cy].size()&&code[cy][indent]==' ')++indent;if(code[cy].find(':')!=std::string::npos)indent+=4;code.insert(code.begin()+cy+1,tail);++cy;cx=0;for(int i=0;i<indent;++i)Insert(' ');dirty=true;}
static void KeepCursorVisible(){if(cy<top)top=cy;if(cy>=top+23)top=cy-22;}
static void DrawCube(){
 D3DVIEWPORT9 oldvp;dev->GetViewport(&oldvp);D3DVIEWPORT9 vp={930,360,340,306,0.0f,1.0f};dev->SetViewport(&vp);
 D3DXMATRIX world,view,proj;static float angle=0;angle+=0.006f;
 D3DXMatrixRotationYawPitchRoll(&world,angle,angle*0.7f,0);
 D3DXVECTOR3 eye(0,0,-4),at(0,0,0),up(0,1,0);D3DXMatrixLookAtLH(&view,&eye,&at,&up);D3DXMatrixPerspectiveFovLH(&proj,0.85f,1.5f,0.1f,100);
 dev->SetTransform(D3DTS_WORLD,&world);dev->SetTransform(D3DTS_VIEW,&view);dev->SetTransform(D3DTS_PROJECTION,&proj);
 dev->SetVertexShader(0);dev->SetPixelShader(0);dev->SetFVF(FVF3);dev->SetRenderState(D3DRS_LIGHTING,FALSE);dev->SetRenderState(D3DRS_ZENABLE,FALSE);
 float q=cubeScale;V3 p[8]={{-q,-q,-q},{-q,q,-q},{q,q,-q},{q,-q,-q},{-q,-q,q},{-q,q,q},{q,q,q},{q,-q,q}};
 int e[24]={0,1,1,2,2,3,3,0,4,5,5,6,6,7,7,4,0,4,1,5,2,6,3,7};V3 lines[24];for(int i=0;i<24;++i)lines[i]=p[e[i]];
 dev->DrawPrimitiveUP(D3DPT_LINELIST,12,lines,sizeof(V3));
 D3DXMATRIX id;D3DXMatrixIdentity(&id);dev->SetTransform(D3DTS_WORLD,&id);dev->SetTransform(D3DTS_VIEW,&id);dev->SetTransform(D3DTS_PROJECTION,&id);dev->SetRenderState(D3DRS_ZENABLE,TRUE);dev->SetViewport(&oldvp);
}
static void DrawPreview(){
 Quad(930,360,340,306,RGB(12,18,25));Edge(930,360,340,306,RGB(70,125,170));Text(946,370,"GRAPHICS PREVIEW",RGB(255,210,90));
 for(size_t i=0;i<drawCommands.size();++i){DrawCommand &c=drawCommands[i];
  if(c.name=="rect"){float x=(float)c.a[0],y=(float)c.a[1],w=(float)c.a[2],h=(float)c.a[3];Quad(940+x,400+y,w,h,RGB(65,160,225));}
  else if(c.name=="line"){V2 v[2]={{940+(float)c.a[0],400+(float)c.a[1],0,1,RGB(245,190,70)},{940+(float)c.a[2],400+(float)c.a[3],0,1,RGB(245,190,70)}};dev->SetFVF(FVF2);dev->DrawPrimitiveUP(D3DPT_LINELIST,1,v,sizeof(V2));}
  else if(c.name=="circle"){float x=940+(float)c.a[0],y=400+(float)c.a[1],r=(float)c.a[2];for(int j=0;j<32;++j){float a=j*6.2831853f/32,b=(j+1)*6.2831853f/32;V2 v[2]={{x+cosf(a)*r,y+sinf(a)*r,0,1,RGB(90,220,150)},{x+cosf(b)*r,y+sinf(b)*r,0,1,RGB(90,220,150)}};dev->SetFVF(FVF2);dev->DrawPrimitiveUP(D3DPT_LINELIST,1,v,sizeof(V2));}}
 }
 if(cubeRequested)DrawCube();else Text(946,635,"Run a script with cube(1) for 3D",RGB(125,145,165));
}
static void DrawDocs(){
 if(!docsOpen)return;
 Quad(930,48,340,292,RGB(27,33,43));Edge(930,48,340,292,RGB(70,125,170));
 Text(948,60,"LANGUAGE REFERENCE",RGB(255,210,90),300);
 Text(948,94,"Variables / output",RGB(115,200,255));
 Text(948,118,"score = 10   print(score)",RGB(225,230,238));
 Text(948,142,"name = input(\"Name? \")",RGB(225,230,238));
 Text(948,180,"Decisions / loops",RGB(115,200,255));
 Text(948,204,"if score > 5:   for i in range(10):",RGB(225,230,238));
 Text(948,240,"Graphics",RGB(115,200,255));
 Text(948,264,"clear_screen()  rect(x,y,w,h)",RGB(225,230,238));
 Text(948,288,"line(x1,y1,x2,y2)  circle(x,y,r)  cube(size)",RGB(225,230,238));
}
static void Render(){
 if(!dev)return;dev->Clear(0,0,D3DCLEAR_TARGET|D3DCLEAR_ZBUFFER,RGB(15,19,26),1,0);
 if(SUCCEEDED(dev->BeginScene())){
  Quad(0,0,1280,42,RGB(29,39,52));Text(16,10,"BASIC-360",RGB(255,210,90));Text(170,10,"File   Edit   Run   View   Help",RGB(205,215,230));Text(900,10,"A: Select   B: Back   LB/RB: Panel",RGB(130,190,230));
  Quad(0,42,178,625,RGB(23,29,38));Text(14,56,"PROJECT",RGB(255,210,90));Text(22,88,"v  BASIC360",RGB(170,205,235));Text(34,116,"untitled.bas",focus==0&&selectedFile==0?RGB(255,210,90):RGB(235,235,240));Text(34,146,"hello.bas",focus==0&&selectedFile==1?RGB(255,210,90):RGB(180,190,205));Text(14,224,"WORKSPACE",RGB(255,210,90));Text(22,254,"Editor",focus==1?RGB(255,210,90):RGB(180,190,205));Text(22,282,"Graphics",focus==2?RGB(255,210,90):RGB(180,190,205));Text(22,310,"Console",focus==3?RGB(255,210,90):RGB(180,190,205));
  Quad(178,42,742,625,RGB(20,25,33));Quad(178,42,742,34,RGB(34,43,56));Text(194,50,filename.find("hello.bas")!=std::string::npos?"hello.bas":"untitled.bas",RGB(255,210,90));Text(320,50,dirty?"* modified":"saved",RGB(130,155,175));
  for(int i=0;i<23&&top+i<(int)code.size();++i){int y=86+i*23;if(top+i==cy)Quad(188,y-2,720,22,RGB(35,48,64));char n[16];sprintf(n,"%03d",top+i+1);Text(194,y,n,RGB(90,115,140));Text(244,y,code[top+i],RGB(225,230,238),680);}
  if(focus==1&&!runMode)Text(244+cx*10,86+(cy-top)*23,"_",RGB(255,210,90));
  if(consoleOpen){Quad(178,574,742,93,RGB(13,17,23));Text(194,582,"OUTPUT / CONSOLE",RGB(255,210,90));int st=(int)consoleLines.size()-3;if(st<0)st=0;for(int i=st;i<(int)consoleLines.size();++i)Text(194,606+(i-st)*19,consoleLines[i],RGB(205,220,230));}
  Quad(930,42,350,625,RGB(22,28,37));DrawPreview();DrawDocs();
  if(waiting){Quad(330,300,620,90,RGB(40,49,63));Edge(330,300,620,90,RGB(100,170,220));Text(350,318,prompt,RGB(255,255,255),580);Text(350,350,inputText+"_",RGB(255,210,90),580);}
  
  Quad(0,667,1280,53,RGB(29,39,52));Text(14,678,"F1 Docs   F2 Save   F3 Open   F5 Run   Ctrl+S Save   Ctrl+Q Quit",RGB(145,190,225));Text(14,699,status,RGB(255,210,90));
  dev->EndScene();
 }dev->Present(0,0,0,0);
}
static void Run(){
 std::string src;for(size_t i=0;i<code.size();++i)src+=code[i]+"\n";consoleLines.clear();drawCommands.clear();cubeRequested=false;cubeScale=1.0f;runMode=true;focus=2;
 BasicInterpreter vm(Output,Input,Graphics);if(!vm.Run(src))AddConsole("ERROR: "+vm.Error());AddConsole("=== program finished ===");status="Finished - F5 runs again; F1 toggles docs";
}
static void Activate(){if(focus==0){filename=selectedFile==0?"Hdd1:\\Basic360\\untitled.bas":"Hdd1:\\Basic360\\hello.bas";Load();}else if(focus==1){status="Editor focused - type code";}else if(focus==2){runMode=!runMode;status=runMode?"Graphics preview active":"Graphics preview paused";}else{consoleOpen=!consoleOpen;status=consoleOpen?"Console shown":"Console hidden";}}
static void Controller(){
 for(DWORD p=0;p<4;++p){XINPUT_STATE s;if(XInputGetState(p,&s)!=ERROR_SUCCESS)continue;DWORD b=s.Gamepad.wButtons,edge=b&~lastButtons;lastButtons=b;
  if(edge&XINPUT_GAMEPAD_DPAD_UP){if(focus==0)selectedFile=selectedFile?0:1;else if(focus==1&&cy>0){--cy;if(cx>(int)code[cy].size())cx=(int)code[cy].size();KeepCursorVisible();}else focus=(focus+3)%4;}
  if(edge&XINPUT_GAMEPAD_DPAD_DOWN){if(focus==0)selectedFile=selectedFile?0:1;else if(focus==1&&cy+1<(int)code.size()){++cy;if(cx>(int)code[cy].size())cx=(int)code[cy].size();KeepCursorVisible();}else focus=(focus+1)%4;}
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
  if(waiting){if(v==VK_RETURN)waiting=false;else if(v==VK_BACK&&!inputText.empty())inputText.erase(inputText.size()-1);else if(k.Unicode>=32&&k.Unicode<127)inputText+=(char)k.Unicode;continue;}
  if(v==VK_ESCAPE){if(runMode)runMode=false;else docsOpen=false;continue;}
  if(ctrl&&v=='S'){Save();continue;}if(ctrl&&v=='O'){Load();continue;}if(ctrl&&v=='N'){NewFile();continue;}if(ctrl&&v=='Q'){alive=false;continue;}
  if(v==VK_F1){docsOpen=!docsOpen;continue;}if(v==VK_F2){Save();continue;}if(v==VK_F3){Load();continue;}if(v==VK_F5){Run();continue;}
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
 _mkdir("Hdd1:\\Basic360");FILE*ex=fopen("Hdd1:\\Basic360\\hello.bas","rb");if(!ex){ex=fopen("Hdd1:\\Basic360\\hello.bas","wb");if(ex){const char*demo="# BASIC-360 graphics demo\r\nclear_screen()\r\nrect(18, 18, 110, 60)\r\nline(0, 0, 260, 210)\r\ncircle(170, 110, 34)\r\ncube(1.1)\r\n";fwrite(demo,1,strlen(demo),ex);fclose(ex);}}else fclose(ex);code.push_back("# BASIC-360 graphical IDE");code.push_back("print(\"Hello from Xbox 360!\")");code.push_back("");projectFiles.push_back("untitled.bas");
 d3d=Direct3DCreate9(D3D_SDK_VERSION);if(!d3d)return 0;D3DPRESENT_PARAMETERS pp;ZeroMemory(&pp,sizeof(pp));pp.BackBufferWidth=1280;pp.BackBufferHeight=720;pp.BackBufferFormat=D3DFMT_X8R8G8B8;pp.BackBufferCount=1;pp.SwapEffect=D3DSWAPEFFECT_DISCARD;pp.Windowed=FALSE;pp.EnableAutoDepthStencil=TRUE;pp.AutoDepthStencilFormat=D3DFMT_D24S8;
 if(FAILED(d3d->CreateDevice(D3DADAPTER_DEFAULT,D3DDEVTYPE_HAL,0,D3DCREATE_HARDWARE_VERTEXPROCESSING,&pp,&dev)))return 0;
 D3DXCreateFontW(dev,17,0,FW_NORMAL,1,FALSE,DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,DEFAULT_QUALITY,DEFAULT_PITCH|FF_DONTCARE,L"Arial",&font);
 while(alive){PumpInput();Render();Sleep(8);}if(font)font->Release();if(dev)dev->Release();if(d3d)d3d->Release();return 0;
}