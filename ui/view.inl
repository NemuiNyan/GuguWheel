namespace app{
enum Page{Home,Paths,Help,Uninstall,Keys,Licenses,Updates,GameOpen};
extern Page page;extern gw::Action pendingAction;extern bool waiting;void poll(HWND);extern gw::P dir;extern gw::State state;
extern std::vector<gw::P> roots;extern int cursor,hover;
extern gw::S hot,draft;extern int scroll;extern std::vector<gw::S> lines;void capture(WPARAM);
extern bool full;extern gw::S reason,note;
void click(HWND,int);int extra(float,float);
}
namespace gugu {
static void PaintPage(Gdiplus::Graphics* g,const FrameAnim& anim){
 using namespace app;using namespace Gdiplus;
 using gw::S;
 const Color ink(73,94,128),blue(49,115,170),muted(90,118,150),paper(255,255,255),rose(172,81,88);
 g->SetTextRenderingHint(TextRenderingHintAntiAliasGridFit);
 auto box=[&](float x,float y,float w,float h,float radius,Color fill,Color edge){
 GraphicsPath path;AddRoundRect(&path,x,y,w,h,radius);
 SolidBrush brush(fill);g->FillPath(&brush,&path);Pen line(edge,2.f);g->DrawPath(&line,&path);};
 auto text=[&](S s,float x,float y,float w,float h,float size,Color col,bool bold=false,bool center=false){
 Font font(L"Microsoft YaHei UI",size,bold?FontStyleBold:FontStyleRegular,UnitPixel);
 SolidBrush brush(col);StringFormat fmt;fmt.SetAlignment(center?StringAlignmentCenter:StringAlignmentNear);
 fmt.SetLineAlignment(StringAlignmentCenter);fmt.SetFormatFlags(StringFormatFlagsNoWrap);
 fmt.SetTrimming(StringTrimmingEllipsisPath);g->DrawString(s.c_str(),-1,&font,RectF(x,y,w,h),&fmt,&brush);};
 S left=L"游戏目录",middle=L"安装轮盘",right=L"使用教程",status=L"请先退出游戏，再安装或卸载";
 if(page==Home){
 text(L"GuguWheel    /    1.2.2",163,479,632,44,28,blue,true);
 S title=dir.empty()?L"请选择游戏目录":!state.issue.empty()?L"请检查加载环境":state.update?L"发现新版本，可更新":state.previous?L"旧版轮盘可升级":state.present?L"轮盘已安装":L"游戏已就绪";
 if(state.update)middle=L"更新插件";else if(state.previous)middle=L"升级轮盘";else if(state.present)middle=L"卸载轮盘";
 if(dir.empty()||!state.issue.empty())middle=L"检测环境";
 box(145,532,680,135,32,Color(222,255,255,255),Color(193,217,241));
 text(title,174,538,616,60,32,ink,true);
 text(dir.empty()?L"点击下方「游戏目录」手动选择":dir.wstring(),174,594,622,57,26,muted);
 if(dir.empty())status=L"未选择游戏目录，请从列表选择或手动指定";
 else if(!state.issue.empty())status=state.issue;
 else if(state.update)status=L"检测到旧版插件，更新会保留快捷键和配置";
 else if(state.present)status=L"照常启动 Strokora，进入画板后按 "+hot+L" 呼出轮盘";
 else if(state.fresh)status=L"首次安装自动配置 BepInEx 6   ·   无需联网";
 else if(state.previous)status=L"升级会迁移现有轮盘，并保留快捷键";
 }else{
 box(132,166,1272,526,52,Color(251,254,252,253),Color(180,207,232));
 S title=page==GameOpen?L"游戏正在运行":page==Keys?L"唤出键设置":page==Licenses?L"开源许可证":page==Updates?L"更新说明":page==Help?L"使用教程":page==Paths?L"游戏目录":L"卸载轮盘";
 text(title,204,191,798,82,49,ink,true);
 if(page==Help){
 box(928,198,392,62,30,hover==10?Color(185,221,255):Color(222,239,255),Color(185,217,248));
 text(L"更新说明   ·   1.2.2",928,198,392,62,28,blue,true,true);
 }else text(L"GuguWheel    /    1.2.2",939,202,365,58,29,blue,true,true);
 left=L"返回首页";
 if(page==Help){
 left=L"唤出键设置";middle=L"知道了";right=L"开源许可证";
 const wchar_t* names[]={L"安装",L"呼出",L"展开",L"取色",L"取消"};
 const S body[]={L"退出游戏后安装，再照常启动 Strokora 和游戏。",L"在画板轻按 "+hot+L" 后点选，或按住并滑到图标后松开。",L"悬停橡皮、选区或渐变，向外滑动选择二级工具。",L"选起始色或终点色后，单击画布取色。",L"按 Esc 或右键取消。可在左下角修改唤出键。"};
 for(int i=0;i<5;++i){float y=294+i*73;box(204,y,134,56,25,Color(229,242,255),Color(210,229,244));
 text(names[i],204,y,134,56,29,blue,true,true);text(body[i],371,y,974,56,30,ink);}
 status=L"部分笔刷需要在 Strokora 中启用多种笔刷工具";
 }else if(page==GameOpen){
 left=L"取消";middle=waiting?L"等待退出":L"已退出，重试";right=waiting?L"已发送请求":L"确认关闭游戏";
 S op=pendingAction==gw::Install?((state.update||state.previous)?L"更新轮盘":L"安装轮盘"):pendingAction==gw::Full?L"卸载轮盘和 BepInEx":L"卸载轮盘";
 text(L"请先保存作品，退出游戏后再"+op+L"。",200,290,1150,82,38,ink,true);
 box(201,399,1134,164,28,Color(232,244,255),Color(196,218,243));
 text(L"手动退出游戏后，点「已退出，重试」继续。",242,418,1050,58,31,blue,true);
 text(L"点「确认关闭游戏」将请求游戏正常退出，退出后自动继续。",242,482,1070,58,30,ink);
 text(L"未保存的内容可能丢失。取消操作不会撤回已发出的关闭请求。",201,583,1150,69,28,rose);
 status=L"等待游戏退出期间不会改动安装文件";
 }else if(page==Keys){
 left=L"取消";middle=L"保存设置";right=L"恢复默认";
 text(L"直接按下想用的单个按键",205,275,1126,70,33,ink,true,true);
 box(563,363,410,136,35,Color(226,242,255),Color(142,190,235));
 text(draft,563,363,410,136,57,blue,true,true);
 text(L"当前唤出键   "+hot+L"       /       默认   Q",200,514,1136,63,29,ink,true,true);
 text(L"支持字母、数字、F1–F12、空格和 Tab，请避开冲突按键。",182,587,1172,62,28,muted,false,true);
 status=L"安装轮盘后，退出游戏再保存设置";
 }else if(page==Licenses){
 left=L"上一页";middle=L"返回教程";right=L"下一页";
 for(int i=0;i<10&&i+scroll<int(lines.size());++i)text(lines[i+scroll],190,274+i*39,1160,39,23,ink);
 status=L"滚轮滚动   ·   "+std::to_wstring(scroll+1)+L" – "+std::to_wstring(std::min(scroll+10,int(lines.size())))+L"  /  "+std::to_wstring(lines.size());
 }else if(page==Updates){
 left=L"返回教程";middle=L"知道了";right=L"返回教程";
 const wchar_t* rows[]={L"安装和卸载前检测游戏，确认后可请求正常退出。",L"教程页可自定义轮盘唤出键，默认使用 Q。",L"卸载页可单独恢复默认快捷键，保留轮盘。",L"开源许可证可在教程页离线查看。"};
 for(int i=0;i<4;i++)text(L"•    "+S(rows[i]),216,301+i*85,1128,68,34,ink);
 status=L"GuguWheel    ·    安装助手更新";
 }else if(page==Paths){
 middle=L"手动选择";right=L"重新检测";
 if(roots.empty())text(L"未找到 Steam 游戏库，请手动选择游戏的 beta 文件夹。",195,364,1150,110,34,muted,false,true);
 for(int i=0;i<4&&cursor+i<int(roots.size());++i){float y=299+i*80;bool chosen=roots[cursor+i]==dir;
 box(209,y,1118,69,23,hover==6+i||chosen?Color(224,241,255):paper,Color(201,222,241));
 text(chosen?L"当前":L"选择",226,y,110,69,27,blue,true,true);
 text(roots[cursor+i].wstring(),350,y,939,69,27,ink);}
 status=roots.size()>4?L"滚动列表查看更多目录，点击路径选定":L"点击路径选定，或手动选择包含 Draw&Guess.exe 的目录";
 }else{
 left=L"取消";middle=L"确认卸载";right=L"恢复默认快捷键";
 text(L"默认只移除 GuguWheel，保留快捷键与其他插件。",211,284,1136,66,34,ink,true);
 text(dir.wstring(),211,351,1114,54,27,muted);
 box(240,433,1056,114,30,full?Color(255,238,233):Color(231,243,255),Color(191,215,235));
 box(280,464,51,51,13,paper,blue);
 if(full){Pen check(blue,6.f);g->DrawLine(&check,289,486,303,501);g->DrawLine(&check,303,501,324,475);}
 text(L"同时卸载 BepInEx",365,433,850,114,36,reason.empty()?ink:muted,true);
 text(reason.empty()?L"卸载后，依赖此环境的其他插件也会停用，插件文件与配置保留。":reason,209,564,1138,88,29,rose);
 status=full?L"将移除轮盘和匹配的共享加载组件":L"当前唤出键   "+hot+L"   ·   恢复默认快捷键只改回 Q，不会卸载轮盘";
 }}
 for(int i=0;i<3;++i){auto r=kButtons[i];bool main=i==1;
 if(page==Updates&&!main)continue;
 float a=anim.hover[i],p=anim.press[i];
 auto blend=[](Color a,Color b,float t){return Color(BYTE(a.GetR()+(b.GetR()-a.GetR())*t),BYTE(a.GetG()+(b.GetG()-a.GetG())*t),BYTE(a.GetB()+(b.GetB()-a.GetB())*t));};
 Color bg=blend(main?Color(84,158,219):Color(255,253,252),main?Color(37,121,201):Color(209,234,255),a);
 box(r.x,r.y+8,r.w,r.h,kBtnRadius,Color(52,82,123,172),Color(0,0,0,0));
 box(r.x,r.y,r.w,r.h,kBtnRadius,blend(bg,main?Color(32,98,169):Color(165,207,247),p),main?Color(63,132,194):blend(Color(163,184,212),Color(82,152,219),a));
 auto name=i==0?left:i==1?middle:right;
 text(name,r.x,r.y-2,r.w,r.h,name.size()>6?37:43,main?paper:blend(ink,blue,a),true,true);}
 text(note.empty()?status:note,137,870,1262,56,26,ink,true,true);
 box(1344,124,68,68,32,Color(236,255,255,255),Color(190,211,232));
 Pen cross(ink,4.5f);g->DrawLine(&cross,1366,146,1390,170);g->DrawLine(&cross,1390,146,1366,170);
}

