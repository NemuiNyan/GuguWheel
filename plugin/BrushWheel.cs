using System;
using System.IO;
using System.Runtime.InteropServices;
using UnityEngine;
using UnityEngine.UI;
using UnityEngine.InputSystem;
using Object = UnityEngine.Object;

namespace GuguWheel
{
    internal static class BrushWheel
    {
        static readonly string[] Names = { "普通画笔", "锋笔", "铅笔", "勾线笔", "马克笔", "毛笔", "平头笔", "喷枪",
            "形状", "渐变上色", "选区渐变", "矩形选区", "套索选区", "橡皮", "填充", "取色", "液化", "修正液", "单线橡皮", "多线橡皮", "起始色", "终点色", "单层", "全层" };
        static GameObject host;
        static RectTransform disk;
        static RawImage inner, outer, accent, selected, dividers;
        static Text title, hint, noticeText;
        static GameObject notice;
        static float noticeUntil;

        internal static void PickNotice(string message,float duration=0)
        {
            if(message==null)
            {
                if(notice!=null) notice.SetActive(false);
                noticeUntil=0;
                return;
            }
            if(notice==null)
            {
                notice=new GameObject("GuguWheel.GradientNotice",typeof(RectTransform));
                Object.DontDestroyOnLoad(notice);
                var canvas=notice.AddComponent<Canvas>();
                canvas.renderMode=RenderMode.ScreenSpaceOverlay;
                canvas.sortingOrder=32759;
                var bar=Rect(notice.transform,"Gradient",0);
                bar.anchorMin=bar.anchorMax=bar.pivot=new Vector2(.5f,1);
                bar.anchoredPosition=new Vector2(0,-18);
                bar.sizeDelta=new Vector2(358,38);
                var bg=bar.gameObject.AddComponent<Image>();
                bg.color=new Color32(26,48,55,228);
                bg.raycastTarget=false;
                var label=Rect(bar,"Hint",0);
                label.anchorMin=Vector2.zero;
                label.anchorMax=Vector2.one;
                noticeText=label.gameObject.AddComponent<Text>();
                noticeText.font=font;
                noticeText.fontSize=16;
                noticeText.color=Color.white;
                noticeText.alignment=TextAnchor.MiddleCenter;
                noticeText.raycastTarget=false;
            }
            noticeText.text=message;
            noticeUntil=duration>0 ? Time.unscaledTime+duration : 0;
            notice.SetActive(true);
        }
        static Font font;
        static Texture2D atlas;
        const int Liquid=16, Correction=17, Single=18, Multi=19;
        static readonly RawImage[] Icons = new RawImage[24];
        static RawImage fan, fanHighlight;
        internal static bool IsOpen => host!=null && host.activeSelf;
        static int branch=-1;
        static Texture2D options;
        static Text[] labels=new Text[4];
        static int activeEraser;
        static DrawModule board;
        static Vector2 start;
        static float opened, notifyUntil;
        static bool sticky, moved, closing, clicked;
        static bool penContact, penClick;
        static Vector2 lastPen;
        static int current, hover;
        static bool ready;

        static RectTransform Rect(Transform parent, string name, float size)
        {
            var rt = (RectTransform)new GameObject(name, typeof(RectTransform)).transform;
            rt.SetParent(parent,false);
            rt.sizeDelta = Vector2.one * size;
            return rt;
        }

        static RawImage Art(string name, int cell, float size)
        {
            var image=Rect(disk,name,size).gameObject.AddComponent<RawImage>();
            image.texture=atlas;
            image.uvRect=new Rect(cell%4*.25f, .75f-cell/4*.25f, .25f,.25f);
            image.raycastTarget=false;
            return image;
        }

        static Text Label(string name, float y, int px, Color32 color)
        {
            var rt = Rect(disk,name,108);
            rt.sizeDelta=new Vector2(110,34);
            rt.anchoredPosition=new Vector2(0,y);
            var t=rt.gameObject.AddComponent<Text>();
            t.font=font;
            t.fontSize=px;
            t.alignment=TextAnchor.MiddleCenter;
            t.color=color;
            t.raycastTarget=false;
            t.horizontalOverflow=HorizontalWrapMode.Overflow;
            t.verticalOverflow=VerticalWrapMode.Overflow;
            return t;
        }

        static void Create()
        {
            if (host != null) return;
            using (var stream=typeof(BrushWheel).Assembly.GetManifestResourceStream("Wheel.png"))
            using (var data=new MemoryStream())
            {
                stream.CopyTo(data);
                atlas=new Texture2D(2,2,TextureFormat.RGBA32,true);
                if (!ImageConversion.LoadImage(atlas,data.ToArray(),true))
                    throw new InvalidDataException("Wheel.png");
                atlas.wrapMode=TextureWrapMode.Clamp;
                atlas.filterMode=FilterMode.Trilinear;
                atlas.mipMapBias=-.2f;
            }
            using(var stream=typeof(BrushWheel).Assembly.GetManifestResourceStream("WheelOptions.png"))
            using(var bytes=new MemoryStream())
            {
                stream.CopyTo(bytes);
                options=new Texture2D(2,2,TextureFormat.RGBA32,true);
                if(!ImageConversion.LoadImage(options,bytes.ToArray(),true)) throw new InvalidDataException("WheelOptions.png");
                options.wrapMode=TextureWrapMode.Clamp;
                options.filterMode=FilterMode.Trilinear;
            }
            font=Font.CreateDynamicFontFromOSFont(new[]{"Microsoft YaHei","SimHei","Arial"},22);
            host=new GameObject("GuguWheel",typeof(RectTransform));
            Object.DontDestroyOnLoad(host);
            var canvas=host.AddComponent<Canvas>();
            canvas.renderMode=RenderMode.ScreenSpaceOverlay;
            canvas.sortingOrder=32760;
            host.AddComponent<GraphicRaycaster>();
            var blocker=Rect(host.transform,"Block drawing",0);
            blocker.anchorMin=Vector2.zero;
            blocker.anchorMax=Vector2.one;
            blocker.gameObject.AddComponent<Image>().color=Color.clear;
            disk=Rect(host.transform,"Wheel",460);
            disk.anchorMin=disk.anchorMax=Vector2.zero;
            Art("Shadow",4,460);
            inner=Art("Brush ring",0,460);
            outer=Art("Tool ring",1,460);
            Art("Hub",2,460);
            Art("Inner dividers",8,460);
            selected=Art("Current",2,43);
            accent=Art("Hover",6,460);
            dividers=Art("Outer dividers",5,460);
            fan=Art("Eraser options",10,608);
            fanHighlight=Art("Eraser hover",11,608);
            for (int i=0;i<Icons.Length;++i)
            {
                var icon=Art(Names[i],0,i<8?42:39);
                icon.uvRect=i<Liquid ? new Rect((i%8)/8f,.125f-(i/8)*.125f,.125f,.125f) :
                    new Rect(.75f+(i%2)*.125f,.875f-((i-Liquid)/2)*.125f,.125f,.125f);
                icon.rectTransform.anchoredPosition=Position(i,i<8?99:i<Correction?178:251);
                if(i>=20)
                {
                    icon.texture=options;
                    icon.uvRect=new Rect((i-20)*.25f,.25f,.25f,.25f);
                    icon.rectTransform.sizeDelta=Vector2.one*32;
                    labels[i-20]=Label(Names[i],0,13,new Color32(39,68,71,255));
                    labels[i-20].text=Names[i];
                }
                Icons[i]=icon;
            }
            title=Label("Name",0,15,new Color32(45,61,68,255));
            hint=Label("Action",-12,11,new Color32(37,114,102,255));
        }

        static Vector2 Position(int index, float radius)
        {
            float degrees=index<8 ? 45*index+22.5f : index<=Liquid ? (index-8)*40+20 : 220+(index-Single)*17;
            float a=degrees*Mathf.Deg2Rad;
            return new Vector2(Mathf.Sin(a),Mathf.Cos(a))*radius;
        }

        static void Display(int id)
        {
            bool expanded=branch>=9;
            bool pair=expanded && branch<13;
            int first=branch<11?20:22;
            float mid=(branch-8)*40+20;
            bool brushes=id>=0 && id<8, tools=id>=8 || expanded;
            fan.enabled=expanded;
            fan.texture=fanHighlight.texture=pair?options:atlas;
            fan.uvRect=pair?new Rect(0,.5f,.5f,.5f):new Rect(.5f,.25f,.25f,.25f);
            fanHighlight.uvRect=pair?new Rect(.5f,.5f,.5f,.5f):new Rect(.75f,.25f,.25f,.25f);
            fan.rectTransform.localRotation=Quaternion.Euler(0,0,pair?-mid:0);
            fanHighlight.enabled=id>=Correction && Allowed(id);
            if(id>=Correction) fanHighlight.rectTransform.localRotation=Quaternion.Euler(0,0,
                pair ? -mid-(id-first)*20+10 : -17*(id-Single));
            inner.color=Color.white;
            dividers.enabled=tools;
            outer.uvRect=new Rect(.25f,tools ? .75f : .25f,.25f,.25f);
            outer.color=new Color32(255,255,255,(byte)(tools?250:145));
            for(int i=0;i<Icons.Length;i++)
            {
                Icons[i].enabled=i<Correction || (branch==13 && i<20) || (pair && i>=first && i<first+2);
                if(i>=20)
                {
                    var label=labels[i-20];
                    label.enabled=Icons[i].enabled;
                    if(label.enabled)
                    {
                        float angle=(mid+(i-first)*20-10)*Mathf.Deg2Rad;
                        Vector2 pos=new Vector2(Mathf.Sin(angle),Mathf.Cos(angle))*251;
                        Icons[i].rectTransform.anchoredPosition=pos+Vector2.up*9;
                        label.rectTransform.anchoredPosition=pos-Vector2.up*13;
                    }
                }
                bool dim=i>=8 && !tools;
                float alpha=Allowed(i)?(dim ? .40f : 1f):(dim ? .14f : .22f);
                Icons[i].color=new Color(1,1,1,alpha);
                Icons[i].rectTransform.localScale=Vector3.one*(i==id && Allowed(i)?1.095f:1);
            }
            int mark=branch==13 && current==13 ? activeEraser : current;
            selected.gameObject.SetActive(mark>=0 && mark<Icons.Length);
            if(mark>=0 && mark<Icons.Length)
            {
                selected.rectTransform.anchoredPosition=Position(mark,mark<8?128:mark<Correction?202:275);
                selected.color=new Color32(39,156,128,(byte)((current>=8 && brushes)?95:255));
            }
            accent.gameObject.SetActive(id>=0 && id<=Liquid && Allowed(id));
            if(id>=0)
            {
                accent.uvRect=new Rect(brushes ? .5f : .75f,.5f,.25f,.25f);
                accent.rectTransform.localRotation=Quaternion.Euler(0,0,brushes ? -45*id : -40*(id-8));
            }
            bool warn=id>=0 && !Allowed(id);
            title.text=id<0?(ready?"":"笔刷"):Names[id];
            title.fontSize=title.text.Length>3?14:16;
            bool showHint=warn || (id<0 && !ready);
            title.rectTransform.anchoredPosition=new Vector2(0,showHint?8:0);
            hint.text=showHint?(!ready?"未就绪":id==7?"仅佳作簿":"不可用"):"";
        }

        static bool Allowed(int id)
        {
            var mode=board.SpecialMode;
            if(id==Correction) return mode!=GameSpecialMode.Invisible && mode!=GameSpecialMode.Weight;
            if(id==Multi) return mode!=GameSpecialMode.Invisible && mode!=GameSpecialMode.PixelArt;
            if(id==Single || id==13 || id==14) return mode!=GameSpecialMode.Invisible;
            if(id==Liquid) return ready && WheelBridge.CanLiquify;
            if(id==8) return mode!=GameSpecialMode.PixelArt;
            return id==15 || (ready && (id!=7 || board is SketchbookDrawModule)
                && (id<9 || mode==GameSpecialMode.Normal));
        }

        static void Open(DrawModule dm, Vector2 pos)
        {
            WheelBridge.CancelPick();
            PickNotice(null);
            Create();
            board=dm;
            start=pos;
            sticky=moved=closing=false;
            opened=Time.unscaledTime;
            notifyUntil=0;
            ready=WheelBridge.Read(dm,out current);
            branch=-1;
            activeEraser=dm.ActiveDrawTool==DrawModule.DrawTool.TipEx?Correction:
                dm.ActiveDrawTool==DrawModule.DrawTool.MultiEraser?Multi:Single;
            if (dm.ActiveDrawTool!=DrawModule.DrawTool.Brush)
                current=dm.ActiveDrawTool==DrawModule.DrawTool.Shape?8:(activeEraser!=Single || dm.ActiveDrawTool==DrawModule.DrawTool.Eraser)?13:
                    dm.ActiveDrawTool==DrawModule.DrawTool.Fill?14:dm.ActiveDrawTool==DrawModule.DrawTool.Dropper?15:-1;
            float scale=Mathf.Min(Mathf.Clamp(Screen.height/1080f,.78f,1.55f),Mathf.Min(Screen.width/608f,Screen.height/536f));
            scale=Mathf.Round(scale*230f)/230f;
            disk.localScale=Vector3.one*scale;
            float edge=302*scale;
            disk.anchoredPosition=new Vector2(Mathf.Round(Mathf.Clamp(pos.x,edge,Screen.width-edge)),
                                              Mathf.Round(Mathf.Clamp(pos.y,302*scale,Screen.height-230*scale)));
            clicked=penContact=penClick=false;
            lastPen=pos;
            hover=-2;
            host.SetActive(true);
            WheelPlugin.Log.LogInfo($"[wheel] open {dm.GetType().Name} bridge={ready} current={current}");
        }

        internal static int Pick(float x,float y)
        {
            float r=x*x+y*y;
            float angle=(float)(Math.Atan2(x,y)*180/Math.PI);
            if(angle<0) angle+=360;
            if(r<61*61 || (r>136.56f*136.56f && r<144.65f*144.65f) || r>212.03f*212.03f) return -1;
            return r<144.65f*144.65f ? (int)(angle/45)%8 : 8+(int)(angle/40)%9;
        }

        static int PickExpanded(float x,float y,ref int parent)
        {
            int id=Pick(x,y);
            float r=x*x+y*y;
            double angle=(Math.Atan2(x,y)*180/Math.PI+360)%360;
            if(parent>=9 && parent<=13 && r>=193*193 && r<=285*285)
            {
                double delta=angle-((parent-8)*40+20);
                if(Math.Abs(delta)<=(parent==13?25.5:20))
                {
                    if(r<218*218) return id==parent ? parent : -1;
                    if(parent==13) return delta < -8.5 ? 17 : delta < 8.5 ? 18 : 19;
                    return (parent<11?20:22)+(delta<0?0:1);
                }
            }
            parent=id>=9 && id<=13 ? id : -1;
            return id;
        }

        static void Close()
        {
            if(host!=null) host.SetActive(false);
            board=null;
            closing=false;
        }

        static void Choose()
        {
            if(hover<0){Close();return;}
            bool ok=Allowed(hover);
            if(ok)
            {
                switch(hover)
                {
                    case 8: board.ActivateShapeTool(DrawingToolTrigger.Button); break;
                    case 13:
                    case Single:
                        if(board.ActiveDrawTool!=DrawModule.DrawTool.Eraser) board.ActivateLineDeleter(DrawingToolTrigger.Button);
                        ok=board.ActiveDrawTool==DrawModule.DrawTool.Eraser;
                        break;
                    case Correction:
                        if(board.ActiveDrawTool!=DrawModule.DrawTool.TipEx && board.ActivateTool(DrawModule.DrawTool.TipEx))
                            board.SelectBGColor(DrawingToolTrigger.Button);
                        ok=board.ActiveDrawTool==DrawModule.DrawTool.TipEx;
                        break;
                    case Multi:
                        if(board.ActiveDrawTool!=DrawModule.DrawTool.MultiEraser) board.ActivateMultiEraser(DrawingToolTrigger.Button);
                        ok=board.ActiveDrawTool==DrawModule.DrawTool.MultiEraser;
                        break;
                    case 20: case 21: case 22: case 23:
                        ok=WheelBridge.SelectOption(board,branch,hover);
                        break;
                    case Liquid: ok=WheelBridge.Select(board,8); break;
                    case 14: board.ActivateFillTool(DrawingToolTrigger.Button); break;
                    case 15: board.ActivateDropper(DrawingToolTrigger.Button); break;
                    default: ok=WheelBridge.Select(board,hover); break;
                }
            }
            WheelPlugin.Log.LogInfo($"[wheel] {Names[hover]} accepted={ok}");
            if(ok){Close();return;}
            title.rectTransform.anchoredPosition=new Vector2(0,8);
            title.text=Names[hover];
            hint.text=!ready?"未就绪":hover==7 && !(board is SketchbookDrawModule)?"仅佳作簿":"不可用";
            notifyUntil=Time.unscaledTime+.85f;
            closing=true;
        }

        // A recorder may consume the key-up message for its shortcut. Only check
        // physical modifiers/buttons when the foreground game receives a wheel request.
        [DllImport("user32.dll")]
        static extern short GetAsyncKeyState(int virtualKey);
        static bool Held(int virtualKey) => GetAsyncKeyState(virtualKey)<0;

        static string Blocked(DrawModule dm, bool open)
        {
            if(!Application.isFocused) return "focus";
            if(dm==null || dm.DrawSurface==null || !dm.DrawSurface.gameObject.activeInHierarchy) return "surface";
            if(open && dm!=board) return "board changed";
            if(UnityEngine.EventSystems.EventSystem.current!=null && InputFocusManager.AnyInputFieldSelected) return "text input";
            if(WheelPlugin.PanelOpen) return "other panel";
            if(Mouse.current==null && Pen.current==null) return "no pointer";
            if(!open)
            {
                if(Held(0x11) || Held(0x12) || Held(0x10) || Held(0x5B) || Held(0x5C)) return "modifier";
                if(Held(1) || Held(2) || Pen.current?.tip.isPressed==true) return "drawing";
            }
            return null;
        }

        internal static void Tick(KeyCode hotkey)
        {
            try
            {
                if(noticeUntil>0 && Time.unscaledTime>=noticeUntil) PickNotice(null);
                WheelBridge.PumpOption();
                if(hotkey==KeyCode.None){if(board!=null) Close();return;}
                var kb=Keyboard.current;
                bool q=hotkey==KeyCode.Q && kb!=null;
                bool down=q?kb.qKey.wasPressedThisFrame:BepInEx.UnityInput.Current.GetKeyDown(hotkey);
                bool open=host!=null && host.activeSelf;
                if(!open && !down) return;
                var dm=DrawModule.DrawModuleInstance;
                string reason=Blocked(dm,open);
                if(reason!=null)
                {
                    WheelPlugin.Log.LogInfo($"[wheel] {hotkey} blocked: {reason}");
                    if(open) Close();
                    return;
                }
                var mouse=Mouse.current;
                var pen=Pen.current;
                bool tipDown=pen?.tip.wasPressedThisFrame==true;
                bool tipUp=pen?.tip.wasReleasedThisFrame==true;
                bool contact=pen!=null && !tipUp && (pen.tip.isPressed ||
                    pen.pressure.ReadValue()>(open && penContact ? .015f : .05f));
                bool penDown=tipDown || (contact && (!open || !penContact));
                bool penUp=tipUp || (open && penContact && !contact);
                bool usingPen=pen!=null && (penDown || penUp || contact || (open && penClick) ||
                    mouse==null || (pen.inRange.isPressed && pen.lastUpdateTime>=mouse.lastUpdateTime));
                Vector2 pos=usingPen ? pen.position.ReadValue() : mouse.position.ReadValue();
                if(usingPen && pos==Vector2.zero && open) pos=lastPen;
                if(!open)
                {
                    if(kb!=null && (kb.ctrlKey.isPressed || kb.altKey.isPressed || kb.shiftKey.isPressed ||
                        mouse?.leftButton.isPressed==true || mouse?.rightButton.isPressed==true))
                        WheelPlugin.Log.LogInfo("[wheel] ignored stale Unity input");
                    Open(dm,pos);
                }
                if((kb!=null && kb.escapeKey.wasPressedThisFrame) || mouse?.rightButton.wasPressedThisFrame==true)
                { Close(); return; }
                if(closing){ if(Time.unscaledTime>=notifyUntil) Close(); return; }
                penContact=contact;
                if(penDown)
                {
                    clicked=penClick=true;
                    lastPen=pos;
                }
                else if(!penClick && mouse?.leftButton.wasPressedThisFrame==true) clicked=true;
                if(penClick)
                {
                    // On lift some tablets reset the cursor or switch to the emulated mouse.
                    if(contact && pos!=Vector2.zero) lastPen=pos;
                    if(penUp) pos=lastPen;
                }
                if((pos-start).sqrMagnitude>=36 || clicked) moved=true;
                var v=(pos-disk.anchoredPosition)/disk.localScale.x;
                int priorBranch=branch;
                int id=moved?PickExpanded(v.x,v.y,ref branch):-1;
                if(id!=hover || priorBranch!=branch)
                {
                    hover=id;
                    Display(id);
                }
                bool released=penClick ? penUp : mouse?.leftButton.wasReleasedThisFrame==true;
                if((clicked && released) || (sticky && down))
                {
                    if(penClick) WheelPlugin.Log.LogInfo($"[wheel] pen selection {hover}");
                    Choose();
                    return;
                }
                if(clicked) return;
                if(!sticky && !(q?Held(0x51):BepInEx.UnityInput.Current.GetKey(hotkey)))
                {
                    if((!moved || hover<0) && Time.unscaledTime-opened<.28f){ sticky=true; return; }
                    Choose();
                }
            }
            catch(Exception e)
            {
                Close();
                WheelPlugin.Log.LogWarning("[wheel] "+e);
            }
        }

        internal static void Shutdown()
        {
            Close();
            WheelBridge.CancelPick();
            if(notice!=null) Object.Destroy(notice);
            notice=null;
            noticeText=null;
            if(host!=null) Object.Destroy(host);
            if(atlas!=null) Object.Destroy(atlas);
            if(options!=null) Object.Destroy(options);
            options=null;
            Array.Clear(labels,0,labels.Length);
            if(font!=null) Object.Destroy(font);
            host=null;
            atlas=null;
            font=null;
            Array.Clear(Icons,0,Icons.Length);
        }
    }
}
