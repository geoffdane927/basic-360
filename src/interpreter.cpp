#include <xtl.h>
#include "interpreter.h"
#include <cstdlib>
#include <cstdio>
#include <cstring>
#include <cmath>
#include <sstream>
#include <cctype>
#include <algorithm>
BasicInterpreter::Value BasicInterpreter::Value::Num(double n){Value v;v.kind=NUMBER;v.number=n;return v;}
BasicInterpreter::Value BasicInterpreter::Value::Str(const std::string&s){Value v;v.kind=STRING;v.string=s;return v;}
BasicInterpreter::Value BasicInterpreter::Value::Bool(bool b){Value v;v.kind=BOOLEAN;v.boolean=b;return v;}
std::string BasicInterpreter::Value::Text()const{if(kind==STRING)return string;if(kind==BOOLEAN)return boolean?"True":"False";if(kind==NONE)return "None";std::ostringstream o;o<<number;return o.str();}
double BasicInterpreter::Value::Number()const{if(kind==NUMBER)return number;if(kind==BOOLEAN)return boolean?1:0;if(kind==STRING)return atof(string.c_str());return 0;}
bool BasicInterpreter::Value::Truth()const{if(kind==NONE)return false;if(kind==BOOLEAN)return boolean;if(kind==NUMBER)return number!=0;return !string.empty();}
BasicInterpreter::BasicInterpreter(OutputFn o,InputFn i,GraphicsFn g,SceneFn s,CollisionFn c,PhysicsFn p,GamepadFn gp):output_(o),input_(i),graphics_(g),scene_(s),collision_(c),physics_(p),gamepad_(gp),steps_(0){}
std::string BasicInterpreter::Trim(const std::string&s)const{size_t a=s.find_first_not_of(" \t\r\n");if(a==std::string::npos)return "";size_t b=s.find_last_not_of(" \t\r\n");return s.substr(a,b-a+1);}
int BasicInterpreter::Indent(const std::string&s)const{int n=0;while(n<(int)s.size()&&s[n]==' ')++n;return n;}
void BasicInterpreter::Fail(int n,const std::string&m){std::ostringstream o;o<<"Line "<<(n+1)<<": "<<m;error_=o.str();}
class ExprParser {
 typedef BasicInterpreter::Value V;
 const std::string&s;size_t p;std::map<std::string,V>&vars;bool ok;
 void ws(){while(p<s.size()&&(s[p]==' '||s[p]=='\t'))++p;}
 bool eat(const char*t){ws();size_t n=strlen(t);if(s.compare(p,n,t)==0){p+=n;return true;}return false;}
 V atom(){ws();if(eat("(")){V v=orexpr();if(!eat(")"))ok=false;return v;}if(p>=s.size()){ok=false;return V();}
 if(s[p]=='"'||s[p]=='\''){char q=s[p++];std::string z;while(p<s.size()&&s[p]!=q){if(s[p]=='\\'&&p+1<s.size()){++p;char c=s[p++];z+=c=='n'?'\n':c=='t'?'\t':c;}else z+=s[p++];}if(p>=s.size()){ok=false;return V();}++p;return V::Str(z);}
 if(isdigit((unsigned char)s[p])||s[p]=='.'){size_t b=p;while(p<s.size()&&(isdigit((unsigned char)s[p])||s[p]=='.'))++p;return V::Num(atof(s.substr(b,p-b).c_str()));}
 if(isalpha((unsigned char)s[p])||s[p]=='_'){size_t b=p;while(p<s.size()&&(isalnum((unsigned char)s[p])||s[p]=='_'))++p;std::string n=s.substr(b,p-b);if(n=="True")return V::Bool(true);if(n=="False")return V::Bool(false);if(n=="None")return V();std::map<std::string,V>::iterator i=vars.find(n);if(i==vars.end()){ok=false;return V();}return i->second;}ok=false;return V();}
 V unary(){if(eat("-"))return V::Num(-unary().Number());if(eat("not"))return V::Bool(!unary().Truth());return atom();}
 V mul(){V a=unary();for(;;){if(eat("*"))a=V::Num(a.Number()*unary().Number());else if(eat("/")){double b=unary().Number();if(b==0){ok=false;return a;}a=V::Num(a.Number()/b);}else if(eat("%")){double b=unary().Number();if(b==0){ok=false;return a;}a=V::Num(fmod(a.Number(),b));}else return a;}}
 V add(){V a=mul();for(;;){if(eat("+")){V b=mul();a=(a.kind==V::STRING||b.kind==V::STRING)?V::Str(a.Text()+b.Text()):V::Num(a.Number()+b.Number());}else if(eat("-"))a=V::Num(a.Number()-mul().Number());else return a;}}
 V cmp(){V a=add();if(eat("=="))return V::Bool(a.Text()==add().Text());if(eat("!="))return V::Bool(a.Text()!=add().Text());if(eat("<="))return V::Bool(a.Number()<=add().Number());if(eat(">="))return V::Bool(a.Number()>=add().Number());if(eat("<"))return V::Bool(a.Number()<add().Number());if(eat(">"))return V::Bool(a.Number()>add().Number());return a;}
 V andexpr(){V a=cmp();while(eat("and"))a=V::Bool(a.Truth()&&cmp().Truth());return a;}
 V orexpr(){V a=andexpr();while(eat("or"))a=V::Bool(a.Truth()||andexpr().Truth());return a;}
public:ExprParser(const std::string&x,std::map<std::string,V>&v):s(x),p(0),vars(v),ok(true){}V parse(){V v=orexpr();ws();if(p<s.size())ok=false;return v;}bool good()const{return ok;}
};
static std::vector<std::string> SplitCallArgs(const std::string& body){
 std::vector<std::string> out;std::string part;char quote=0;bool escape=false;int depth=0;
 for(size_t i=0;i<body.size();++i){char c=body[i];if(escape){part+=c;escape=false;continue;}if(c=='\\'&&quote){part+=c;escape=true;continue;}if(quote){part+=c;if(c==quote)quote=0;continue;}if(c=='"'||c=='\''){quote=c;part+=c;continue;}if(c=='('){++depth;part+=c;continue;}if(c==')'){--depth;part+=c;continue;}if(c==','&&depth==0){out.push_back(part);part.clear();}else part+=c;}
 if(!part.empty()||!body.empty())out.push_back(part);return out;
}
BasicInterpreter::Value BasicInterpreter::Eval(const std::string&e,bool*ok){
 std::string t=Trim(e); 
 if(t.compare(0,7,"button(")==0&&t.size()>8&&t[t.size()-1]==')'){
  std::vector<std::string>a=SplitCallArgs(t.substr(7,t.size()-8));bool good=false;
  if(a.size()==1){Value v=Eval(a[0],&good);if(good&&v.kind==Value::STRING&&gamepad_){*ok=true;return Value::Num(gamepad_(v.string));}}
  *ok=false;return Value();
 }
 if(t.compare(0,9,"collides(")==0&&t.size()>10&&t[t.size()-1]==')'){
  std::vector<std::string>a=SplitCallArgs(t.substr(9,t.size()-10));
  if(a.size()==2&&collision_){bool x=false,y=false;Value av=Eval(a[0],&x),bv=Eval(a[1],&y);*ok=x&&y&&av.kind==Value::STRING&&bv.kind==Value::STRING;if(*ok)return Value::Bool(collision_(av.string,bv.string));}
  *ok=false;return Value();
 }
 ExprParser p(t,vars_);Value v=p.parse();*ok=p.good();return v;
}
bool BasicInterpreter::Run(const std::string&src){lines_.clear();vars_.clear();error_.clear();steps_=0;std::istringstream in(src);std::string s;while(std::getline(in,s))lines_.push_back(s);int n=0;return ExecuteBlock(n,0)&&error_.empty();}
bool BasicInterpreter::ExecuteBlock(int&n,int ind){while(n<(int)lines_.size()){std::string raw=lines_[n],s=Trim(raw);if(s.empty()||s[0]=='#'){++n;continue;}int d=Indent(raw);if(d<ind)return true;if(d>ind){Fail(n,"unexpected indentation");return false;}if(++steps_>100000){Fail(n,"step limit reached");return false;}if(!ExecuteLine(n,ind))return false;}return true;}
bool BasicInterpreter::ExecuteLine(int&n,int ind){
 int at=n;std::string s=Trim(lines_[n++]);if(s=="pass")return true;
 if(s=="clear()"){output_("",true);return true;}
 if(s.compare(0,3,"if ")==0){size_t c=s.find(':');if(c==std::string::npos){Fail(at,"expected ':'");return false;}bool ok=false;bool cond=Eval(s.substr(3,c-3),&ok).Truth();if(!ok){Fail(at,"invalid if condition");return false;}int b=n;while(b<(int)lines_.size()&&Trim(lines_[b]).empty())++b;if(b==(int)lines_.size()||Indent(lines_[b])<=ind){Fail(at,"expected indented block");return false;}int bi=Indent(lines_[b]);n=b;if(cond){if(!ExecuteBlock(n,bi))return false;}else{while(n<(int)lines_.size()&&(Trim(lines_[n]).empty()||Indent(lines_[n])>ind))++n;}int e=n;while(e<(int)lines_.size()&&Trim(lines_[e]).empty())++e;if(e<(int)lines_.size()&&Indent(lines_[e])==ind&&Trim(lines_[e])=="else:"){n=e+1;int q=n;while(q<(int)lines_.size()&&Trim(lines_[q]).empty())++q;if(q<(int)lines_.size()&&Indent(lines_[q])>ind){int ei=Indent(lines_[q]);n=q;if(!cond){if(!ExecuteBlock(n,ei))return false;}else while(n<(int)lines_.size()&&(Trim(lines_[n]).empty()||Indent(lines_[n])>ind))++n;}}return true;}
 if(s.compare(0,6,"while ")==0){size_t c=s.find(':');if(c==std::string::npos){Fail(at,"expected ':'");return false;}int b=n;while(b<(int)lines_.size()&&(Trim(lines_[b]).empty()||Indent(lines_[b])>ind))++b;if(b==n){Fail(at,"expected indented block");return false;}std::vector<std::string> body(lines_.begin()+n,lines_.begin()+b),old=lines_;int bi=Indent(body[0]);for(int k=0;k<10000;++k){bool ok=false;bool go=Eval(s.substr(6,c-6),&ok).Truth();if(!ok){Fail(at,"invalid while condition");lines_=old;return false;}if(!go)break;lines_=body;int q=0;if(!ExecuteBlock(q,bi)){lines_=old;return false;}if(++steps_>100000){Fail(at,"loop limit reached");lines_=old;return false;}}lines_=old;n=b;return true;}
 if(s.compare(0,4,"for ")==0){size_t in=s.find(" in "),r=s.find("range("),c=s.find(':');if(in==std::string::npos||r==std::string::npos||c==std::string::npos){Fail(at,"use for name in range(n):");return false;}size_t end=s.find(')',r);if(end==std::string::npos){Fail(at,"invalid range");return false;}bool ok=false;int count=(int)Eval(s.substr(r+6,end-r-6),&ok).Number();if(!ok||count<0||count>10000){Fail(at,"range must be 0..10000");return false;}std::string name=Trim(s.substr(4,in-4));int b=n;while(b<(int)lines_.size()&&(Trim(lines_[b]).empty()||Indent(lines_[b])>ind))++b;if(b==n){Fail(at,"expected indented block");return false;}std::vector<std::string> body(lines_.begin()+n,lines_.begin()+b),old=lines_;int bi=Indent(body[0]);for(int k=0;k<count;++k){vars_[name]=Value::Num(k);lines_=body;int q=0;if(!ExecuteBlock(q,bi)){lines_=old;return false;}}lines_=old;n=b;return true;}
 if(s=="physics_enable()"){std::vector<Value>a;if(!physics_||!physics_("enable",a)){Fail(at,"physics could not be enabled");return false;}return true;}
 const char* pn[]={"physics_body2d","physics_body3d","physics_push","physics_step","physics_ground"};
 for(int pi=0;pi<5;++pi){std::string pre=std::string(pn[pi])+"(";if(s.compare(0,pre.size(),pre)==0&&s[s.size()-1]==')'){
  std::vector<std::string>parts=SplitCallArgs(s.substr(pre.size(),s.size()-pre.size()-1));std::vector<Value>a;
  for(size_t j=0;j<parts.size();++j){bool good=false;Value v=Eval(parts[j],&good);if(!good){Fail(at,"invalid physics argument");return false;}a.push_back(v);}
  int need=pi==0?6:(pi==1?8:(pi==2?4:1));
  if((int)a.size()!=need||(pi<3&&a[0].kind!=Value::STRING)){Fail(at,"wrong physics argument count");return false;}
  if(!physics_||!physics_(pn[pi],a)){Fail(at,"physics operation failed; call physics_enable() first");return false;}return true;
 }}
 if(s=="clear_screen()"){if(graphics_)graphics_("clear",std::vector<double>());if(scene_)scene_("clear",std::vector<Value>());return true;}
 const char* sceneNames[]={"visible","hitbox","move","remove"};
 for(int si=0;si<4;++si){
  std::string prefix=std::string(sceneNames[si])+"(";
  if(s.compare(0,prefix.size(),prefix)==0&&s[s.size()-1]==')'){
   std::vector<std::string> parts=SplitCallArgs(s.substr(prefix.size(),s.size()-prefix.size()-1));
   std::vector<Value> args;
   for(size_t j=0;j<parts.size();++j){bool good=false;Value v=Eval(parts[j],&good);if(!good){Fail(at,"invalid scene argument");return false;}args.push_back(v);}
   int expected=si<2?7:(si==2?4:1);
   if((int)args.size()!=expected||args[0].kind!=Value::STRING){Fail(at,"visible/hitbox need name,x,y,z,width,height,depth; move needs name,dx,dy,dz");return false;}
   for(size_t j=1;j<args.size();++j)if(args[j].kind!=Value::NUMBER){Fail(at,"scene coordinates and dimensions must be numbers");return false;}
   if(!scene_||!scene_(sceneNames[si],args)){Fail(at,"scene operation failed (check object name and dimensions)");return false;}
   return true;
  }
 }
 const char* drawNames[]={"rect","line","circle","cube"};
 for(int gi=0;gi<4;++gi){
  std::string prefix=std::string(drawNames[gi])+"(";
  if(s.compare(0,prefix.size(),prefix)==0&&s[s.size()-1]==')'){
   std::vector<double> args;std::string body=s.substr(prefix.size(),s.size()-prefix.size()-1);std::stringstream parts(body);std::string part;
   while(std::getline(parts,part,',')){bool good=false;Value v=Eval(part,&good);if(!good){Fail(at,"graphics arguments must be numeric expressions");return false;}args.push_back(v.Number());}
   int need=gi==0?4:(gi==1?4:(gi==2?3:1));if((int)args.size()!=need){Fail(at,"wrong number of graphics arguments");return false;}
   if(graphics_)graphics_(drawNames[gi],args);return true;
  }
 }
 if(s.compare(0,6,"print(")==0&&s[s.size()-1]==')'){bool ok=false;Value v=Eval(s.substr(6,s.size()-7),&ok);if(!ok){Fail(at,"invalid print expression");return false;}output_(v.Text(),false);return true;}
 if(s.compare(0,6,"input(")==0&&s[s.size()-1]==')'){bool ok=false;Value v=Eval(s.substr(6,s.size()-7),&ok);if(!ok){Fail(at,"invalid input prompt");return false;}vars_["_input"]=Value::Str(input_(v.Text()));return true;}
 if(s.compare(0,6,"sleep(")==0&&s[s.size()-1]==')'){bool ok=false;int ms=(int)Eval(s.substr(6,s.size()-7),&ok).Number();if(!ok||ms<0||ms>60000){Fail(at,"sleep expects 0..60000");return false;}Sleep(ms);return true;}
 size_t eq=s.find('=');if(eq!=std::string::npos&&(eq+1==s.size()||s[eq+1]!='=')&&(eq==0||s[eq-1]!='=')){std::string name=Trim(s.substr(0,eq));if(name.empty()||!(isalpha((unsigned char)name[0])||name[0]=='_')){Fail(at,"invalid variable name");return false;}bool ok=false;std::string rhs=Trim(s.substr(eq+1));Value v;if(rhs.compare(0,6,"input(")==0&&rhs[rhs.size()-1]==41){Value p=Eval(rhs.substr(6,rhs.size()-7),&ok);if(ok)v=Value::Str(input_(p.Text()));}else v=Eval(rhs,&ok);if(!ok){Fail(at,"invalid expression or unknown variable");return false;}vars_[name]=v;return true;}
 Fail(at,"unknown statement");return false;
}