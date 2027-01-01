#pragma once
#include <windows.h>
#include <shlobj.h>
#include <shellapi.h>
namespace app { bool singleButton(); int extra(float,float); }
#include <tlhelp32.h>
#include <filesystem>
#include <fstream>
#include <regex>
#include <set>
#include <vector>
#include <string>
#include <algorithm>
#include <shlwapi.h>
#include <wincrypt.h>
namespace gw {
namespace fs=std::filesystem;
using S=std::wstring;using P=fs::path;
struct Item {const wchar_t* path; int id;};
static const Item items[]={
#include "items.inc"
};
const P dll=L"BepInEx/plugins/GuguWheel.dll",old=L"BepInEx/plugins/DG.BrushWheel.dll";
const P cfg=L"BepInEx/config/com.dsh.guguwheel.cfg",prior=L"BepInEx/config/com.dsh.dg.brushwheel.cfg";
struct Error{S msg;DWORD code;};
[[noreturn]] inline void stop(S s,DWORD n=0){throw Error{s,n};}
inline std::string payload(int id){
 auto r=FindResourceW(nullptr,MAKEINTRESOURCEW(id),RT_RCDATA);
 if(!r)stop(L"安装包不完整");
 return std::string((char*)LockResource(LoadResource(nullptr,r)),SizeofResource(nullptr,r));
}
inline std::string bytes(P f){
 std::ifstream in(f,std::ios::binary);
 if(!in)stop(L"无法读取 "+f.filename().wstring(),GetLastError());
 return std::string(std::istreambuf_iterator<char>(in),{});
}
inline bool matches(P f,int id){auto s=payload(id);return fs::file_size(f)==s.size()&&bytes(f)==s;}
inline bool knownHash(P f,const wchar_t* expected){
 if(fs::file_size(f)>5000000)return false;
 auto s=bytes(f);BYTE hash[32];DWORD n=32;
 if(!CryptHashCertificate2(L"SHA256",0,nullptr,(BYTE*)s.data(),DWORD(s.size()),hash,&n))return false;
 S h;for(auto b:hash){wchar_t t[3];swprintf_s(t,L"%02X",b);h+=t;}
 return h==expected;
}
inline bool supportedWheel(P f){
 return matches(f,324)||knownHash(f,L"5DA6636CB2382CE80C9BBDD805E194CEC6C4FED97B859782DC5E9C1318F71DC6");
}
inline bool legacy(P f){
 return knownHash(f,L"1CD828728925BD7978308C6762EF58EF95D1989070A9488CFBA0CB55DAF42BF7");
}
inline bool game(P dir){
 return !dir.empty()&&fs::is_regular_file(dir/L"Draw&Guess.exe")&&fs::is_directory(dir/L"MonoBleedingEdge")&&
 fs::is_regular_file(dir/L"Draw&Guess_Data/Managed/Assembly-CSharp.dll")&&fs::is_regular_file(dir/L"Draw&Guess_Data/Managed/UnityEngine.CoreModule.dll");
}
inline P normalize(P dir){
 for(P d:{dir/L"beta",dir,dir/L"steamapps/common/Draw & Guess/beta",dir/L"common/Draw & Guess/beta"})
 if(game(d))return fs::canonical(d);return {};
}
inline std::vector<P> find(P base={}){
 std::vector<P> libs,hits;
 if(!base.empty())libs.push_back(base);
 else{
 for(auto hive:{HKEY_CURRENT_USER,HKEY_LOCAL_MACHINE}){
 wchar_t tmp[1024]={};DWORD len=sizeof(tmp);
 if(!RegGetValueW(hive,hive==HKEY_CURRENT_USER?L"Software\\Valve\\Steam":L"SOFTWARE\\WOW6432Node\\Valve\\Steam",hive==HKEY_CURRENT_USER?L"SteamPath":L"InstallPath",RRF_RT_REG_SZ,nullptr,tmp,&len))libs.emplace_back(tmp);
 }
 for(wchar_t c='C';c<='Z';++c){S drive=S(1,c)+L":\\";
 if(GetDriveTypeW(drive.c_str())==DRIVE_FIXED)for(auto name:{L"Program Files (x86)/Steam",L"SteamLibrary",L"Steam",L"Program Files/Steam",L"Games/Steam"})libs.push_back(P(drive)/name);}
 }
 for(auto dir:std::vector<P>(libs))try{
 auto vdf=dir/L"steamapps/libraryfolders.vdf";if(!fs::exists(vdf))continue;
 auto data=bytes(vdf);std::regex re("\"(?:path|[0-9]+)\"\\s*\"([^\"]+)\"");
 for(std::sregex_iterator i(data.begin(),data.end(),re),end;i!=end;++i){
 auto path=fs::u8path(std::regex_replace((*i)[1].str(),std::regex("\\\\\\\\"),"\\"));
 if(path.is_absolute()&&path.root_name().wstring().size()==2)libs.push_back(path);
 }
 }catch(...){}
 for(auto dir:libs)try{
 auto acf=dir/L"steamapps/appmanifest_1483870.acf";P name=L"Draw & Guess";
 if(fs::exists(acf)){auto s=bytes(acf);std::smatch m;
 if(std::regex_search(s,m,std::regex("\"installdir\"\\s*\"([^\"/:\\\\]+)\"")))name=fs::u8path(m[1].str());}
 auto hit=normalize(dir/L"steamapps/common"/name);
 if(!hit.empty()&&std::none_of(hits.begin(),hits.end(),[&](P h){return !_wcsicmp(h.c_str(),hit.c_str());}))hits.push_back(hit);
 }catch(...){}
 return hits;
}
inline bool running(){
 auto snap=CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS,0);if(snap==INVALID_HANDLE_VALUE)return true;
 PROCESSENTRY32W e{sizeof(e)};bool busy=false;
 if(Process32FirstW(snap,&e))do{if(!_wcsicmp(e.szExeFile,L"Draw&Guess.exe")){busy=true;break;}}while(Process32NextW(snap,&e));
 CloseHandle(snap);return busy;
}
inline void guard(P dir,P rel){
 for(auto component:rel){
 dir/=component;auto a=GetFileAttributesW(dir.c_str());
 if(a==INVALID_FILE_ATTRIBUTES){auto n=GetLastError();if(n==ERROR_PATH_NOT_FOUND||n==ERROR_FILE_NOT_FOUND)continue;stop(L"无法读取安装位置",n);}
 if(a&FILE_ATTRIBUTE_REPARSE_POINT)stop(L"目录包含链接，请选择实际游戏文件夹");
 }
}
inline void validate(P dir){
 if(!dir.is_absolute()||dir.root_name().wstring().size()!=2||!game(dir))stop(L"请选择含 Draw&Guess.exe 的 beta 文件夹");
 guard(dir.root_path(),dir.relative_path());
 for(auto it:items)guard(dir,it.path);for(auto f:{old,cfg,prior})guard(dir,f);
}
enum Action{Install=1,Remove,Full,SaveHotkey};
struct State {bool present=false,previous=false,update=false,fresh=false;S issue;};
inline State inspect(P dir){
 State st;
 try{
 validate(dir);
 st.present=fs::exists(dir/dll);st.previous=fs::exists(dir/old);
 if(st.present&&!supportedWheel(dir/dll))stop(L"发现不同版本的 GuguWheel，已保留原文件");
 if(st.present)st.update=!matches(dir/dll,324);
 if(st.previous&&!legacy(dir/old))stop(L"旧轮盘版本无法确认，请先移出插件目录");
 st.fresh=!fs::exists(dir/L"BepInEx/core")&&!fs::exists(dir/L"winhttp.dll")&&!fs::exists(dir/L"doorstop_config.ini")&&!fs::exists(dir/L".doorstop_version");
 if(st.fresh){
 if(fs::exists(dir/L"MelonLoader")||fs::exists(dir/L"version.dll"))stop(L"已有其他加载环境，请先检查兼容性");
 for(auto it:items)if(it.id!=324&&fs::exists(dir/it.path))stop(L"已有同名文件，请先检查游戏目录");
 }else{
 for(auto n:{L"winhttp.dll",L"doorstop_config.ini",L"BepInEx/core/BepInEx.Core.dll",L"BepInEx/core/0Harmony.dll",L"BepInEx/core/BepInEx.Unity.Mono.dll",L"BepInEx/core/BepInEx.Unity.Mono.Preloader.dll"})
 if(!fs::is_regular_file(dir/n))stop(L"加载环境不完整，请检查 BepInEx 6 Mono");
 auto ini=bytes(dir/L"doorstop_config.ini");
 if(!std::regex_search(ini,std::regex("(^|\\n)\\s*enabled\\s*=\\s*true\\s*(\\n|$)",std::regex::icase)) ||
 !std::regex_search(ini,std::regex("(^|\\n)\\s*target_assembly\\s*=\\s*BepInEx[\\\\/]core[\\\\/]BepInEx\\.Unity\\.Mono\\.Preloader\\.dll\\s*(\\n|$)",std::regex::icase)))stop(L"现有加载器已关闭或配置不兼容");
 }
 }catch(Error e){st.issue=e.msg;}catch(...){st.issue=L"无法读取目录，请检查路径和权限";}
 return st;
}
inline S fullIssue(P dir){
 try{
 validate(dir);
 for(auto it:items)if(it.id!=324&&fs::exists(dir/it.path)&&!matches(dir/it.path,it.id))
 return L"加载文件已更改，无法安全移除  ·  "+P(it.path).filename().wstring();
 if(fs::exists(dir/L"BepInEx/core"))for(auto& f:fs::directory_iterator(dir/L"BepInEx/core")){
 if(std::none_of(std::begin(items),std::end(items),[&](Item i){return P(i.path).filename()==f.path().filename();}))return L"发现其他核心文件，只能卸载轮盘";
 }
 return L"";
 }catch(...){return L"无法验证加载环境，仅可卸载轮盘";}
}
inline bool needAdmin(DWORD c){return c==ERROR_ACCESS_DENIED||c==ERROR_PRIVILEGE_NOT_HELD||c==ERROR_ELEVATION_REQUIRED;}
struct Tx {
 std::vector<P> created,dirs;std::vector<std::pair<P,P>> saved;
 void put(P f,const std::string& data){
 std::vector<P> parents;
 for(auto d=f.parent_path();!fs::exists(d);d=d.parent_path())parents.push_back(d);
 for(auto i=parents.rbegin();i!=parents.rend();++i){
 if(!CreateDirectoryW(i->c_str(),nullptr))stop(L"无法创建文件夹",GetLastError());dirs.push_back(*i);}
 HANDLE h=CreateFileW(f.c_str(),GENERIC_WRITE,0,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr);
 if(h==INVALID_HANDLE_VALUE)stop(L"无法写入 "+f.filename().wstring(),GetLastError());
 created.push_back(f);DWORD written=0;
 bool ok=WriteFile(h,data.data(),DWORD(data.size()),&written,nullptr)&&written==data.size()&&FlushFileBuffers(h);
 auto err=GetLastError();CloseHandle(h);if(!ok)stop(L"写入失败",err);
 if(bytes(f)!=data)stop(L"安装文件校验失败");
 }
 void take(P f){
 if(!fs::exists(f))return;
 auto dest=f.wstring()+L".guguwheel-"+std::to_wstring(GetCurrentProcessId())+L".tmp";
 if(!MoveFileW(f.c_str(),dest.c_str()))stop(L"请检查文件占用或权限",GetLastError());
 saved.emplace_back(f,dest);
 }
 bool rollback(){
 bool ok=true;for(auto& f:created)if(!DeleteFileW(f.c_str()))ok=false;
 for(auto& s:saved)if(!MoveFileW(s.second.c_str(),s.first.c_str()))ok=false;
 for(auto i=dirs.rbegin();i!=dirs.rend();++i)RemoveDirectoryW(i->c_str());
 return ok;
 }
};
inline void apply(P dir,Action action){
 validate(dir);if(running())stop(L"请先保存作品并退出游戏");
 State st=inspect(dir);if(!st.issue.empty())stop(st.issue);
 if(action==Full){auto issue=fullIssue(dir);if(!issue.empty())stop(issue);}
 if(action!=Install&&!st.present&&!st.previous)stop(L"未找到可卸载的轮盘");
 Tx tx;
 try{
 if(action==Install){
 if(st.fresh)for(auto i:items)if(i.id!=324)tx.put(dir/i.path,payload(i.id));
 if(!st.present)tx.put(dir/dll,payload(324));
 else if(st.update){tx.take(dir/dll);tx.put(dir/dll,payload(324));}
 if(st.previous&&fs::exists(dir/prior)&&!fs::exists(dir/cfg)){
 auto settings=bytes(dir/prior);std::smatch m;
 if(std::regex_search(settings,m,std::regex("(^|\\n)Hotkey\\s*=\\s*([A-Za-z0-9]+)\\s*(\\n|$)")))
 tx.put(dir/cfg,std::string("[Wheel]\r\nEnabled = ")+(std::regex_search(settings,std::regex("Enabled\\s*=\\s*false",std::regex::icase))?"false":"true")+"\r\nHotkey = "+m[2].str()+"\r\n");
 }
 if(st.previous)tx.take(dir/old);
 }else{
 tx.take(dir/dll);tx.take(dir/old);
 if(action==Full)for(auto i:items)if(i.id!=324)tx.take(dir/i.path);
 }
 }catch(...){if(!tx.rollback())stop(L"回滚未完成，请检查目录中的临时备份");throw;}
 for(auto& s:tx.saved)if(!DeleteFileW(s.second.c_str()))stop(L"已停用，但临时备份清理失败");
 if(action==Full)for(auto d:{L"BepInEx/core",L"BepInEx/plugins",L"BepInEx"})RemoveDirectoryW((dir/d).c_str());
}
}
