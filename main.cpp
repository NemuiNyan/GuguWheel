#include "setup.h"
#include "ui/launcher_window.h"
#include <shobjidl.h>
#include <iostream>
#include <sstream>
using namespace gw;
namespace app {
enum Page{Home,Paths,Help,Uninstall,Keys,Licenses,Updates,GameOpen};
Page page=Home;
P dir;State state;
std::vector<P> roots;
bool full=false;
S note,reason;
int cursor=0,hover=0;
ULONGLONG last=0;

S hot=L"Q",draft;
int scroll=0;
std::vector<S> lines;
bool supported(S key){
 return (key.size()==1&&key[0]>='A'&&key[0]<='Z')||std::regex_match(key,std::wregex(L"F([1-9]|1[012])|Alpha[0-9]|Space|Tab"));
}
std::string configText(P d){
 if(d.empty())return "";
 guard(d,cfg);
 auto f=d/cfg;
 if(!fs::exists(f))return "[Wheel]\r\nEnabled = true\r\n";
 if(fs::file_size(f)>1024*1024)stop(L"配置过大，未修改");
 return bytes(f);
}
std::string keyEdit(std::string& s,std::string replacement=""){
 size_t start=s.compare(0,3,"\xef\xbb\xbf")==0?3:0,at=S::npos;
 bool inside=false;
 std::string result="Q",nl=s.find("\r\n")!=std::string::npos?"\r\n":"\n";
 while(start<s.size()){
 auto end=s.find('\n',start);if(end==S::npos)end=s.size();
 auto row=s.substr(start,end-start);
 if(!row.empty()&&row.back()=='\r')row.pop_back();
 if(row.find_first_not_of(" \t")!=S::npos&&row[row.find_first_not_of(" \t")]=='['){
 inside=std::regex_match(row,std::regex("\\s*\\[Wheel\\]\\s*"));
 if(inside)at=std::min(s.size(),end+1);
 }
 std::smatch hit;
 if(inside&&std::regex_match(row,hit,std::regex("\\s*Hotkey\\s*=\\s*([A-Za-z0-9]*)\\s*"))){
 result=hit[1].str();
 if(!replacement.empty())s.replace(start,row.size(),"Hotkey = "+replacement);
 return result;
 }
 start=end+1;
 }
 if(!replacement.empty()){
 if(at==S::npos){s+=nl+"[Wheel]"+nl;at=s.size();}
 s.insert(at,(at&&s[at-1]!='\n'?nl:"")+"Hotkey = "+replacement+nl);
 }
 return result;
}
void readKey(){
 hot=L"Q";
 try{auto s=configText(dir);auto v=keyEdit(s);hot=S(v.begin(),v.end());}catch(...){}
}
void saveKey(P d,S k){
 if(!supported(k))stop(L"请重新选择按键");
 validate(d);
 if(!supportedWheel(d/dll))stop(L"请先安装或升级轮盘");
 if(running())stop(L"请先退出游戏，再保存快捷键");
 auto s=configText(d);std::string ascii;for(wchar_t ch:k)ascii.push_back(static_cast<char>(ch));keyEdit(s,ascii);
 Tx tx;
 try{
 auto tmp=d/cfg;tmp+=L".new-"+std::to_wstring(GetCurrentProcessId());
 tx.put(tmp,s);
 if(!MoveFileExW(tmp.c_str(),(d/cfg).c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH))stop(L"无法保存设置",GetLastError());
 }catch(...){tx.rollback();throw;}
}
void capture(WPARAM vk){
 if(page!=Keys)return;
 if(vk>='A'&&vk<='Z')draft=S(1,wchar_t(vk));
 else if(vk>='0'&&vk<='9')draft=L"Alpha"+S(1,wchar_t(vk));
 else if(vk>=VK_F1&&vk<=VK_F12)draft=L"F"+std::to_wstring(vk-VK_F1+1);
 else if(vk==VK_SPACE)draft=L"Space";
 else if(vk==VK_TAB)draft=L"Tab";
 else {note=L"请选择字母、数字、F1–F12、空格或 Tab";return;}
 note=L"点击「保存设置」生效，请避开已有快捷键";
}
void license(){
 lines.clear();scroll=0;
 for(int id:{325,323,322}){
 auto raw=payload(id);int len=MultiByteToWideChar(CP_UTF8,0,raw.data(),(int)raw.size(),nullptr,0);
 S s(len,0);MultiByteToWideChar(CP_UTF8,0,raw.data(),(int)raw.size(),s.data(),len);
 std::wistringstream input(s);S l;
 while(std::getline(input,l)){
 if(!l.empty()&&l.back()=='\r')l.pop_back();
 while(l.size()>78){auto pos=l.rfind(L' ',78);if(pos==S::npos||pos<30)pos=78;
 lines.push_back(l.substr(0,pos));l.erase(0,pos);}
 lines.push_back(l);}
 lines.push_back(L"");
 }
 page=Licenses;
}
void scan(){

 roots=find();
 if(dir.empty()&&roots.size()==1)dir=roots[0];
 state=inspect(dir);
 if(!dir.empty()&&std::find(roots.begin(),roots.end(),dir)==roots.end())roots.push_back(dir);
 readKey();cursor=0;
}
void browse(HWND owner){
 IFileOpenDialog* dlg=nullptr;
 if(SUCCEEDED(CoCreateInstance(CLSID_FileOpenDialog,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&dlg)))){
 DWORD flags=0;dlg->GetOptions(&flags);dlg->SetOptions(flags|FOS_PICKFOLDERS|FOS_FORCEFILESYSTEM|FOS_PATHMUSTEXIST);
 dlg->SetTitle(L"GuguWheel · 选择游戏文件夹");
 if(SUCCEEDED(dlg->Show(owner))){
 IShellItem* item=nullptr;
 if(SUCCEEDED(dlg->GetResult(&item))){
 PWSTR name=nullptr;if(SUCCEEDED(item->GetDisplayName(SIGDN_FILESYSPATH,&name))){
 auto d=normalize(name);CoTaskMemFree(name);
 if(d.empty())note=L"请选择含 Draw&Guess.exe 的 beta 目录";
 else{dir=d;page=Home;scan();note=L"游戏目录已更新";}}
 item->Release();}}
 dlg->Release();}
}
int execute(Action a,S& message){
 try{if(int(a)==4)saveKey(dir,draft);else apply(dir,a);return 0;}catch(Error e){message=e.msg;return needAdmin(e.code)?5:1;}
 catch(fs::filesystem_error& e){message=L"目录访问失败，请检查文件权限";return needAdmin(e.code().value())?5:1;}
 catch(...){message=L"操作失败，请重新检查游戏目录";return 1;}
}

Action pendingAction=Install;
Page previousPage=Home;
bool waiting=false;
ULONGLONG deadline=0;
#ifdef GW_TEST
bool simulated=false;
#endif
bool gameActive(){
#ifdef GW_TEST
 if(simulated)return true;
#endif
 return running();
}
struct Target{P exe;HWND window=nullptr;};
BOOL CALLBACK matchWindow(HWND hwnd,LPARAM data){
 auto& target=*reinterpret_cast<Target*>(data);
 if(!IsWindowVisible(hwnd)||GetWindow(hwnd,GW_OWNER))return TRUE;
 DWORD pid=0;GetWindowThreadProcessId(hwnd,&pid);
 HANDLE h=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION,FALSE,pid);
 if(!h)return TRUE;
 wchar_t path[32768];DWORD size=32768;
 bool ok=QueryFullProcessImageNameW(h,0,path,&size)&&!_wcsicmp(path,target.exe.c_str());
 CloseHandle(h);
 if(ok){target.window=hwnd;return FALSE;}
 return TRUE;
}
bool requestClose(){
#ifdef GW_TEST
 return simulated;
#else
 Target target{dir/L"Draw&Guess.exe"};
 EnumWindows(matchWindow,reinterpret_cast<LPARAM>(&target));
 return target.window && PostMessageW(target.window,WM_CLOSE,0,0);
#endif
}
void perform(HWND h,Action a){
 if(a!=SaveHotkey && gameActive()){
  previousPage=page;pendingAction=a;page=GameOpen;waiting=false;note.clear();last=GetTickCount64();return;
 }

 S msg;int rc=execute(a,msg);
 if(rc==5&&!IsUserAnAdmin()){
 wchar_t exe[32768]={};GetModuleFileNameW(nullptr,exe,32768);
 S args=L"--apply "+std::to_wstring(a)+L" \""+dir.wstring()+L"\"";
 if(int(a)==4)args+=L" "+draft;
 SHELLEXECUTEINFOW si{sizeof(si)};si.hwnd=h;si.fMask=SEE_MASK_NOCLOSEPROCESS|SEE_MASK_NOASYNC;
 si.lpFile=exe;si.lpVerb=L"runas";si.lpParameters=args.c_str();si.nShow=SW_NORMAL;
 if(!ShellExecuteExW(&si)){msg=GetLastError()==ERROR_CANCELLED?L"已取消授权，操作未完成":L"无法申请管理员权限";}
 else{
 WaitForSingleObject(si.hProcess,INFINITE);DWORD exitCode=1;GetExitCodeProcess(si.hProcess,&exitCode);CloseHandle(si.hProcess);
 rc=int(exitCode);if(rc)msg=L"管理员操作未完成，请检查文件占用和游戏目录";
 }}
 if(int(a)==4){
 if(rc)note=msg;
 else{readKey();if(page==Keys)page=Help;full=false;note=L"已保存唤出键   ·   "+hot;}
 return;
 }
 page=Home;scan();note=rc?msg:a==Install?L"安装完成，照常启动游戏即可":a==Full?L"已卸载轮盘与 BepInEx，其他插件及配置已保留":L"轮盘已卸载，设置和加载环境已保留";
 last=GetTickCount64();
}

void poll(HWND h){
 if(page!=GameOpen||!waiting)return;
 if(!gameActive()){
  waiting=false;page=previousPage;perform(h,pendingAction);return;
 }
 if(GetTickCount64()>=deadline){
  waiting=false;note=L"游戏还在运行，请手动退出后重试。不会强制关闭。";
 }
}
bool singleButton(){return page==Updates;}
int extra(float x,float y){
 
 if(page==Help&&x>=928&&x<=1320&&y>=198&&y<=260)return 10;
 if(page==Uninstall&&x>=240&&x<1296&&y>=433&&y<547)return 5;
 if(page==Paths&&x>=210&&x<1326&&y>=297&&y<617){
 int n=int((y-297)/80);if(cursor+n<int(roots.size()))return 6+n;}
 return 0;
}
void click(HWND h,int key){
 try{
 if(page==GameOpen){
  if(key==4||key==1){page=previousPage;waiting=false;note.clear();return;}
  if(waiting||GetTickCount64()-last<650)return;
  if(key!=2&&key!=3)return;
  if(!gameActive()){page=previousPage;perform(h,pendingAction);return;}
  if(key==2){note=L"仍检测到游戏，请保存作品并退出后再试。";return;}
  if(!requestClose()){note=L"未找到对应游戏窗口，请手动退出游戏后重试。";return;}
  waiting=true;deadline=GetTickCount64()+30000;note=L"正在等待游戏退出，请处理游戏内的保存提示。";return;
 }
 if(GetTickCount64()-last<650)return;
 if(key==4){if(page==Home)DestroyWindow(h);else{page=(page==Keys||page==Licenses||page==Updates)?Help:Home;note.clear();}return;}
 if(key==0)return;
 note.clear();
 if(page==Home){
 if(key==3){page=Help;readKey();return;}
 if(key==1||dir.empty()){page=Paths;scan();return;}
 if(key!=2)return;
 state=inspect(dir);
 if(!state.issue.empty()){note=state.issue;return;}
 if(state.present&&!state.previous&&!state.update){page=Uninstall;full=false;reason=fullIssue(dir);return;}
 perform(h,Install);return;
 }
 if(page==Help){if(key==1){draft=hot;page=Keys;}else if(key==2)page=Home;else if(key==3)license();else if(key==10)page=Updates;return;}
 if(page==Keys){
 if(key==1)page=Help;
 if(key==2)perform(h,SaveHotkey);
 if(key==3){draft=L"Q";note=L"点击「保存设置」恢复默认键 Q";}
 return;}
 if(page==Updates){if(key==2)page=Help;return;}
 if(page==Licenses){
 if(key==2)page=Help;
 else scroll=std::clamp(scroll+(key==1?-10:10),0,std::max(0,int(lines.size())-10));
 return;}
 if(page==Paths){
 if(key==1)page=Home;
 if(key==2)browse(h);
 if(key==3){scan();note=L"已重新检测 Steam 游戏库";}
 if(key>=6&&cursor+key-6<int(roots.size())){dir=roots[cursor+key-6];state=inspect(dir);readKey();page=Home;}
 return;}
 if(key==5){if(reason.empty())full=!full;else note=reason;}
 if(key==1)page=Home;
 if(key==2)perform(h,full?Full:Remove);
 if(key==3){draft=L"Q";perform(h,SaveHotkey);}
 }catch(...){note=L"无法完成操作，请检查游戏目录";}
}
}
#ifdef GW_TEST
int wmain(){
 using namespace app;
 try{
 auto out=fs::current_path()/L"preview";fs::create_directories(out);
 scan();std::wcout<<L"discovery count "<<roots.size()<<L" present "<<state.present<<L" legacy "<<state.previous<<L" issue "<<state.issue<<std::endl;
 auto shot=[&](S n){if(!gugu::LauncherWindow::RenderShot((out/(n+L".png")).wstring(),L"",0,0,0))throw 1;};
 shot(L"home");page=Paths;shot(L"paths");page=Help;shot(L"help");page=Keys;draft=L"V";shot(L"keys");page=Updates;shot(L"updates");license();shot(L"licenses");page=Uninstall;full=false;shot(L"uninstall");
 gugu::LauncherWindow::RenderShot((out/L"hover.png").wstring(),L"",2,0,740);
 if(running()){std::cout<<"game running"<<std::endl;return 4;}
 P tmp=out/(L"fixture-"+std::to_wstring(GetTickCount64()));
 auto make=[&](P root){
 fs::create_directories(root/L"MonoBleedingEdge");fs::create_directories(root/L"Draw&Guess_Data/Managed");
 for(auto f:{L"Draw&Guess.exe",L"Draw&Guess_Data/Managed/Assembly-CSharp.dll",L"Draw&Guess_Data/Managed/UnityEngine.CoreModule.dll"})std::ofstream(root/f)<<"fixture";};
 auto check=[](bool b,int i){if(!b)throw i;};
 auto d=tmp/L"steamapps/common/Draw & Guess/beta";make(d);check(find(tmp).size()==1,2);
 apply(d,Install);check(inspect(d).present&&fullIssue(d).empty(),3);
 dir=d;page=Help;click(nullptr,1);capture('V');click(nullptr,2);
 check(hot==L"V"&&page==Help,31);
 std::ofstream(d/cfg)<<"[Extra]\nHotkey = Z\n[Wheel]\nEnabled = false\nHotkey = V\n";
 page=Uninstall;click(nullptr,3);check(page==Uninstall&&hot==L"Q"&&matches(d/dll,324)&&bytes(d/cfg).find("Enabled = false")!=S::npos&&bytes(d/cfg).find("Hotkey = Z")!=S::npos,32);
 page=Help;click(nullptr,3);check(page==Licenses&&lines.size()>100,33);
 fs::remove(d/cfg);
 simulated=true;
 page=Home;perform(nullptr,Install);check(page==GameOpen,41);shot(L"game-install");
 last=0;click(nullptr,2);check(page==GameOpen&&!waiting,42);click(nullptr,1);check(page==Home,43);
 page=Uninstall;perform(nullptr,Full);check(page==GameOpen&&pendingAction==Full,44);shot(L"game-remove");
 last=0;click(nullptr,3);check(waiting,45);deadline=0;poll(nullptr);check(!waiting&&page==GameOpen,46);
 click(nullptr,4);check(page==Uninstall&&fs::exists(d/dll),47);
 perform(nullptr,Remove);last=0;click(nullptr,3);simulated=false;poll(nullptr);
 check(page==Home&&!fs::exists(d/dll)&&!waiting,48);
 if(fs::exists(L"tests/wheel110.bin")){
 if(fs::exists(L"tests/wheel110.bin"))fs::copy_file(L"tests/wheel110.bin",d/dll);
 check(inspect(d).issue.empty(),49);
 saveKey(d,L"V");saveKey(d,L"Q");readKey();check(hot==L"Q",50);fs::remove(d/cfg);
 apply(d,Remove);
 }else std::cout<<"SKIP wheel110 fixture"<<std::endl;
 std::ofstream(d/dll)<<"unknown";
 try{apply(d,Remove);throw 51;}catch(Error&){}
 check(bytes(d/dll)=="unknown",52);fs::remove(d/dll);
 page=Home;simulated=true;perform(nullptr,Install);last=0;simulated=false;click(nullptr,2);
 check(page==Home&&matches(d/dll,324),53);
 auto other=d/L"BepInEx/plugins/Other.dll";std::ofstream(other)<<"other";
 apply(d,Remove);check(!fs::exists(d/dll)&&fs::exists(d/L"winhttp.dll"),4);
 apply(d,Install);std::ofstream(d/L"doorstop_config.ini",std::ios::app)<<"\n# modified";
 check(!fullIssue(d).empty(),5);
 try{apply(d,Full);throw 6;}catch(Error&){}
 check(fs::exists(d/dll),7);
 std::ofstream(d/L"doorstop_config.ini",std::ios::binary)<<payload(301);
 apply(d,Full);check(!fs::exists(d/dll)&&!fs::exists(d/L"winhttp.dll")&&bytes(other)=="other",8);
 if(fs::exists(L"tests/legacy.bin")){
 if(fs::exists(L"tests/legacy.bin"))fs::copy_file(L"tests/legacy.bin",d/old);
 fs::create_directories((d/prior).parent_path());std::ofstream(d/prior)<<"[Wheel]\nHotkey = V\n";
 apply(d,Install);check(!fs::exists(d/old)&&bytes(d/cfg).find("Hotkey = V")!=std::string::npos,10);
 apply(d,Full);check(bytes(other)=="other"&&fs::exists(d/cfg),11);
 }else std::cout<<"SKIP legacy fixture"<<std::endl;
 auto blocked=tmp/L"locked";make(blocked);fs::create_directories(blocked/dll);
 try{apply(blocked,Install);throw 12;}catch(Error&){}
 check(!fs::exists(blocked/L"winhttp.dll"),13);
 check(needAdmin(ERROR_ACCESS_DENIED)&&!needAdmin(ERROR_CANCELLED),9);
 std::wcout<<L"PASS"<<std::endl;return 0;
 }catch(int code){return code;}catch(Error e){std::wcerr<<e.msg;return 21;}catch(...){return 22;}
}
#else
int WINAPI wWinMain(HINSTANCE,HINSTANCE,LPWSTR,int){
 using namespace app;
 int n=0;auto args=CommandLineToArgvW(GetCommandLineW(),&n);
 if((n==4||n==5)&&S(args[1])==L"--apply"&&IsUserAnAdmin()){
 int a=_wtoi(args[2]);if(a<1||a>4||(a==4)!=(n==5))return 2;if(a==4){draft=args[4];if(!supported(draft))return 2;}dir=args[3];S msg;return execute(Action(a),msg);}
 if(n!=1)return 2;
 LocalFree(args);CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED);
 try{scan();gugu::LauncherWindow w;w.Run({}, {}, {});}catch(...){return 3;}
 CoUninitialize();return 0;
}
#endif
