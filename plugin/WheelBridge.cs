using System;
using System.IO;
using HarmonyLib;
using UnityEngine;
using System.Reflection;
using System.Collections.Generic;

namespace GuguWheel
{
    // Only bind the running Strokora bridge. Never load a second copy of its assembly.
    internal static class WheelBridge
    {
        const BindingFlags Static=BindingFlags.Public|BindingFlags.NonPublic|BindingFlags.Static;
        static FieldInfo board, serial, frame, style, kind;
        static FieldInfo polygonToolField;
        static MethodInfo selectionScope;
        static MethodInfo configure;
        static int session;
        internal static bool CanLiquify { get; private set; }
        static bool hasPush;
        static bool pushReported;

        static void AfterPush(DrawModule __0,bool __result)
        {
            if(!__result || pushReported || wheelKind!=8 || !ReferenceEquals(__0,wheelBoard)) return;
            pushReported=true;
            WheelPlugin.Log.LogInfo("[wheel] Strokora accepted liquify input");
        }
        static Harmony harmony;
        static bool installed;
        static int wheelSession, wheelKind=-1;
        static DrawModule wheelBoard;
        static FieldInfo optionAnchor;
        static int optionId=-1, optionSession;
        static DrawModule optionBoard;

        static int pickStop=-1;
        static int pickFrame;
        static MethodInfo sample, setStop, takeStop, gradientFlags;
        static FieldInfo choice, gradientAdapter;
        static bool pickInstalled;
        static int consumedFrame=-1;
        static DrawModule consumedBoard;

        static void BindGradientPicker(Assembly asm)
        {
            var fill=asm.GetType("Strokora.GameBridge.FillBridge");
            var dropper=asm.GetType("Strokora.GameBridge.DropperBridge");
            const BindingFlags instance=BindingFlags.Instance|BindingFlags.Public|BindingFlags.NonPublic;
            gradientAdapter=fill?.GetField("Adapter",Static);
            var adapter=gradientAdapter?.FieldType;
            var press=adapter?.GetMethod("GradientPress",instance,null,new[]{typeof(DrawModule),typeof(int)},null);
            choice=adapter?.GetField("_choice",instance);
            setStop=choice?.FieldType.GetMethod("SetStop",instance,null,new[]{typeof(int),typeof(Color)},null);
            takeStop=choice?.FieldType.GetMethod("TakeStop",instance,null,Type.EmptyTypes,null);
            sample=dropper?.GetMethod("TryPickDrawableColor",Static,null,new[]{typeof(DrawModule),typeof(int)},null);
            gradientFlags=fill?.GetMethod("GradientFlags",Static,null,new[]{typeof(DrawModule)},null);
            if(press==null || setStop==null || takeStop==null || sample==null || gradientFlags==null || gradientAdapter==null)
            {
                WheelPlugin.Log.LogWarning($"[wheel] gradient binding failed adapter={adapter} press={press!=null} choice={choice!=null} stop={setStop!=null} take={takeStop!=null} sample={sample!=null}");
                return;
            }
            harmony.Patch(press,prefix:new HarmonyMethod(typeof(WheelBridge),nameof(OnGradientPress)));
            pickInstalled=true;
            WheelPlugin.Log.LogInfo("[wheel] gradient canvas picker ready");
        }

        static bool ValidPick(DrawModule dm)
        {
            return pickStop>=0 && dm!=null && ReferenceEquals(dm,optionBoard) &&
                ReferenceEquals(dm,DrawModule.DrawModuleInstance) && ReferenceEquals(dm,board.GetValue(null)) &&
                optionSession==(int)serial.GetValue(null) && (optionId==9 || optionId==10) &&
                dm.ActiveDrawTool==DrawModule.DrawTool.Brush && Application.isFocused &&
                dm.DrawSurface!=null && dm.DrawSurface.gameObject.activeInHierarchy && !dm.HasSubmitted &&
                !GamePause.Paused && !BrushWheel.IsOpen && !WheelPlugin.PanelOpen;
        }

        internal static void CancelPick()
        {
            if(pickStop<0) return;
            pickStop=-1;
            BrushWheel.PickNotice(null);
        }

        static bool OnGradientPress(object __instance,DrawModule __0)
        {
            if(consumedFrame==Time.frameCount && ReferenceEquals(consumedBoard,__0)) return false;
            if(pickStop<0) return true;
            try
            {
                if(!ValidPick(__0) || ActiveOption((int)gradientFlags.Invoke(null,new object[]{__0}))!=optionId)
                {
                    CancelPick();
                    return true;
                }
                // Consume only a new press on the board, never the wheel's release or a toolbar click.
                if(Time.frameCount==pickFrame || !__0.CanDraw() || !DrawModule.IsDirectlyOverDrawSurface() ||
                    !__0.GetWorldCoordsIfOverDrawSurface(out _)) return false;
                consumedFrame=Time.frameCount;
                consumedBoard=__0;
                int rgb=(int)sample.Invoke(null,new object[]{__0,0});
                if(rgb<0)
                {
                    BrushWheel.PickNotice("未取到颜色，点击画布重试  ·  Esc 取消");
                    return false;
                }
                Color color=new Color32((byte)(rgb>>16),(byte)(rgb>>8),(byte)rgb,255);
                int index=pickStop;
                setStop.Invoke(choice.GetValue(__instance),new object[]{index,color});
                pickStop=-1;
                string endpoint=index==0?"起始色":"终点色";
                BrushWheel.PickNotice($"{endpoint}  #{rgb:X6}    已取色",1.15f);
                WheelPlugin.Log.LogInfo($"[wheel] picked stop={index} rgb={rgb:X6}");
                return false;
            }
            catch(Exception e)
            {
                CancelPick();
                WheelPlugin.Log.LogWarning("[wheel] gradient sample failed: "+e);
                return false;
            }
        }

        static void SyncGradientStop(int index)
        {
            if((uint)index>1u || gradientAdapter==null || choice==null || takeStop==null) return;
            var adapter=gradientAdapter.GetValue(null);
            var selected=adapter==null?null:choice.GetValue(adapter);
            if(selected==null) return;
            int current=Convert.ToInt32(takeStop.Invoke(selected,null));
            if(current!=index) takeStop.Invoke(selected,null);
            WheelPlugin.Log.LogInfo($"[wheel] gradient stop highlighted={(index==0?"start":"end")}");
        }

        static int pending=-1, pendingTool, pendingSession;
        static float pendingUntil;
        static int optionFrame;

        internal static bool SelectOption(DrawModule dm,int tool,int index)
        {
            if(tool<9 || tool>12 || index<20 || index>23 || (tool<11)!=(index<22)) return false;
            if(index<22 && !pickInstalled) return false;
            if(!Select(dm,tool)) return false;
            if(index<22)
            {
                pickStop=index-20;
                SyncGradientStop(pickStop);
                pickFrame=Time.frameCount;
                BrushWheel.PickNotice((pickStop==0?"起始色":"终点色")+"    点击画布取色  ·  Esc 取消");
                WheelPlugin.Log.LogInfo($"[wheel] waiting for gradient stop={pickStop}");
                return true;
            }
            pending=index;
            pendingTool=tool;
            pendingSession=session;
            pendingUntil=Time.unscaledTime+1f;
            optionFrame=Time.frameCount;
            return true;
        }

        // A newly selected tool binds its controls on the following Strokora tick.
        // Use the native Button callbacks so picker ownership and scope cleanup stay intact.
        internal static void PumpOption()
        {
            if(pickStop>=0 && (!ValidPick(optionBoard) ||
                UnityEngine.InputSystem.Keyboard.current?.escapeKey.wasPressedThisFrame==true ||
                UnityEngine.InputSystem.Mouse.current?.rightButton.wasPressedThisFrame==true)) CancelPick();
            if(pending<0 || Time.frameCount==optionFrame) return;
            if(optionId!=pendingTool || optionSession!=pendingSession || optionBoard==null ||
                !ReferenceEquals(optionBoard,DrawModule.DrawModuleInstance) || !Application.isFocused ||
                optionBoard.ActiveDrawTool!=DrawModule.DrawTool.Brush || BrushWheel.IsOpen)
            {
                pending=-1;
                return;
            }
            if(Time.unscaledTime>pendingUntil)
            {
                WheelPlugin.Log.LogWarning($"[wheel] option {pending} timed out, use native controls");
                pending=-1;
                return;
            }
            bool every=pending==23;
            if((pendingTool==11 || pendingTool==12) && polygonToolField!=null && selectionScope!=null)
            {
                try
                {
                    var polygon=polygonToolField.GetValue(null);
                    if(polygon!=null)
                    {
                        selectionScope.Invoke(polygon,new object[]{every});
                        int chosen=pending;
                        pending=-1;
                        WheelPlugin.Log.LogInfo($"[wheel] option applied tool={pendingTool} scope={(every?"all":"current")} id={chosen}");
                        return;
                    }
                }
                catch(Exception e)
                {
                    WheelPlugin.Log.LogWarning("[wheel] direct selection scope failed: "+e.Message);
                }
            }
            var anchor=optionAnchor?.GetValue(null) as RectTransform;
            if(anchor==null) return;
            string name=every?"All layers":"Current layer";
            var panel=anchor.Find("Strokora Selection controls");
            if(panel==null || !panel.gameObject.activeInHierarchy) return;
            var child=panel.Find("Strokora "+name);
            var button=child?.GetComponent<UnityEngine.UI.Button>();
            if(button==null || !button.isActiveAndEnabled || !button.IsInteractable()) return;
            pending=-1;
            button.onClick.Invoke();
            WheelPlugin.Log.LogInfo($"[wheel] option invoked tool={pendingTool} control={name}");
        }

        // Strokora normally gets its option origin from the expanded brush strip.
        // Supply a fallback only while a wheel-selected tool owns this canvas.
        static void BeforeFrame(ref bool __1,ref int __2,ref int __3,ref int __4)
        {
            if(optionId<0 || (__1 && __2==optionId)) return;
            if(optionBoard==null || !ReferenceEquals(optionBoard,DrawModule.DrawModuleInstance) ||
                !ReferenceEquals(optionBoard,board.GetValue(null)) ||
                (int)serial.GetValue(null)!=optionSession ||
                optionBoard.ActiveDrawTool!=DrawModule.DrawTool.Brush)
            {
                optionId=-1;
                optionBoard=null;
                return;
            }
            var anchor=optionAnchor?.GetValue(null) as RectTransform;
            if(anchor==null || !anchor.gameObject.activeInHierarchy) return;
            var canvas=anchor.GetComponentInParent<Canvas>()?.rootCanvas;
            var camera=canvas==null || canvas.renderMode==RenderMode.ScreenSpaceOverlay ? null : canvas.worldCamera ?? Camera.main;
            var r=anchor.rect;
            var edge=RectTransformUtility.WorldToScreenPoint(camera,anchor.TransformPoint(new Vector3(r.xMax,r.center.y,0)));
            var unit=RectTransformUtility.WorldToScreenPoint(camera,anchor.TransformPoint(new Vector3(r.xMax+1,r.center.y,0)));
            float scale=Mathf.Clamp(Vector2.Distance(edge,unit),.25f,5f);
            if(edge.x<=0 || edge.y<=0 || edge.x>=Screen.width || edge.y>=Screen.height) return;
            // The native color picker expands to the right of the two swatches.
            float x=Mathf.Clamp(edge.x+5*scale,0,Mathf.Max(0,Screen.width-96*scale));
            float y=Mathf.Clamp(Screen.height-edge.y,Screen.height*.3f,Screen.height*.7f);
            __1=true;
            __2=optionId;
            __3=Mathf.RoundToInt(x);
            __4=Mathf.RoundToInt(y);
        }

        static int ActiveOption(int flags) =>
            (flags&64)!=0 ? ((flags&2048)!=0 ? 12 : 11) :
            (flags&512)!=0 ? ((flags&1024)!=0 ? 10 : 9) : -1;

        internal static void Initialize(Harmony owner)
        {
            harmony=owner;
            try { Bind(); }
            catch(Exception e) { WheelPlugin.Log.LogWarning("[wheel] initialization: "+e.Message); }
        }

        // A wheel pick changes the managed style but not the native strip's last row.
        // Don't feed the wheel's width back into that row or let it refresh the old preset.
        static bool OwnsBrush(int serialId)
        {
            return wheelKind>=0 && wheelSession==serialId && wheelBoard!=null &&
                ReferenceEquals(wheelBoard,DrawModule.DrawModuleInstance) &&
                ReferenceEquals(wheelBoard,board.GetValue(null)) &&
                Convert.ToInt32(kind.GetValue(style.GetValue(null)))==wheelKind;
        }

        static void AfterFrame(ref int[] __result)
        {
            if(optionId>=0 && (__result==null || __result.Length<14 || __result[0]!=optionSession ||
                ActiveOption(__result[13])!=optionId))
            {
                optionId=-1;
                optionBoard=null;
            }
            if(wheelKind<0) return;
            if(__result==null || __result.Length<14 || !OwnsBrush(__result[0]))
            {
                Release();
                return;
            }
            // The native strip sees no row selected. A click on its previous row
            // now makes a real selection instead of opening that row's details.
            if((__result[13]&1)!=0)
            {
                __result[13]&=~1;
                if(wheelKind==8)
                {
                    // Both native region tools and liquify dispatch to BrushPaletteBridge.Push.
                    // The native strip still remembers its own brush row. Request that input
                    // path only in the outgoing snapshot. Push checks the real managed style.
                    // Keep the shared Frame free of selection flags for wheel reads.
                    __result=(int[])__result.Clone();
                    __result[13]|=64;
                }
            }
        }

        static bool BeforeConfigure(int __0,int __1,bool __9,ref bool __result)
        {
            if(__9 || wheelKind<0 || __1==wheelKind || !OwnsBrush(__0)) return true;
            __result=true;
            return false;
        }

        static void AfterConfigure(bool __9,bool __result)
        {
            if(__9 && __result) Release();
        }

        static void Release()
        {
            CancelPick();
            pending=-1;
            optionId=-1;
            optionBoard=null;
            wheelKind=-1;
            wheelBoard=null;
            wheelSession=0;
        }

        static void Install(MethodInfo method)
        {
            if(installed || harmony==null) return;
            var tick=method.DeclaringType.GetMethod("Tick",Static,null,
                new[]{typeof(bool),typeof(bool),typeof(int),typeof(int),typeof(int)},null);
            if(tick==null || tick.ReturnType!=typeof(int[])) return;
            harmony.Patch(method,
                prefix:new HarmonyMethod(typeof(WheelBridge),nameof(BeforeConfigure)),
                postfix:new HarmonyMethod(typeof(WheelBridge),nameof(AfterConfigure)));
            optionAnchor=method.DeclaringType.GetField("_rect",Static);
            var bridge=method.DeclaringType.Assembly.GetType("Strokora.GameBridge.BrushPaletteBridge",false);
            var polygonTool=bridge?.GetNestedType("PolygonTool",BindingFlags.Public|BindingFlags.NonPublic);
            polygonToolField=bridge?.GetField("_polygon",Static);
            selectionScope=polygonTool?.GetMethod("Scope",BindingFlags.Instance|BindingFlags.Public|BindingFlags.NonPublic,
                null,new[]{typeof(bool)},null);
            harmony.Patch(tick,prefix:new HarmonyMethod(typeof(WheelBridge),nameof(BeforeFrame)),postfix:new HarmonyMethod(typeof(WheelBridge),nameof(AfterFrame)));
            installed=true;
            try { BindGradientPicker(method.DeclaringType.Assembly); }
            catch(Exception e) { WheelPlugin.Log.LogWarning("[wheel] gradient picker: "+e); }
            var push=method.DeclaringType.GetMethod("Push",Static,null,new[]{typeof(DrawModule),typeof(bool)},null)
                ?? method.DeclaringType.GetMethod("Push",Static,null,new[]{typeof(DrawModule),typeof(bool),typeof(int)},null);
            if(push!=null && push.ReturnType==typeof(bool))
            {
                harmony.Patch(push,postfix:new HarmonyMethod(typeof(WheelBridge),nameof(AfterPush)));
                hasPush=true;
            }
            WheelPlugin.Log.LogInfo($"[wheel] Strokora brush refresh guard installed, liquify={hasPush}");
        }
        static readonly string[] Keys={"ordinary","nib","pencil","liner","marker","ink","flat","spray","push"};
        static readonly string[] Options={"start end - -","start end minimum threshold","tip taper - -",
            "roundness minimum - -","angle flatness - -","elasticity speed start end",
            "flatness corners - -","flow density grain -","strength falloff - -"};
        static readonly int[][] Defaults={
            new[]{0,100,-1,-1,-1,0,100},new[]{18,100,38,0,0,0,15},new[]{4,70,18,76,28,0,0},
            new[]{8,0,68,100,70,0,0},new[]{28,20,32,45,68,0,0},new[]{32,100,48,55,78,36,72},
            new[]{24,0,35,50,0,0,0},new[]{60,65,20,55,80,15,0},new[]{65,70,12,55,58,0,0}};
        static readonly Dictionary<string,int> Config=new Dictionary<string,int>();
        static DateTime updated;
        static void ReadConfig()
        {
            try
            {
                const string prefix="STROKORA_PluginConfig_brush_palette.";
                var path=Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData),
                    "Strokora","config","plugin_config.ini");
                var stamp=File.GetLastWriteTimeUtc(path);
                if(updated==stamp) return;
                Config.Clear();
                if(File.Exists(path))
                foreach(var line in File.ReadLines(path))
                {
                    if(!line.StartsWith(prefix,StringComparison.Ordinal)) continue;
                    int eq=line.IndexOf('=');
                    if(eq>prefix.Length && int.TryParse(line.Substring(eq+1),out var n))
                        Config[line.Substring(prefix.Length,eq-prefix.Length)]=n;
                }
                updated=stamp;
            }
            catch(IOException){} catch(UnauthorizedAccessException){}
        }

        static bool Bind()
        {
            if(configure!=null) return true;
            foreach(var asm in AppDomain.CurrentDomain.GetAssemblies())
            {
                if(asm.GetName().Name!="Strokora.GameBridge") continue;
                var t=asm.GetType("Strokora.GameBridge.BrushPaletteBridge");
                var s=asm.GetType("Strokora.GameBridge.BrushStyle");
                if(t==null || s==null) continue;
                board=t.GetField("_board",Static);
                serial=t.GetField("_serial",Static);
                frame=t.GetField("Frame",Static);
                style=s.GetField("Selected",Static);
                kind=s.GetField("Kind",BindingFlags.Public|BindingFlags.NonPublic|BindingFlags.Instance);
                Type i=typeof(int);
                var m=t.GetMethod("Configure",Static,null,new[]{i,i,i,i,i,i,i,i,i,typeof(bool)},null);
                if(board==null || serial==null || frame==null || style==null || kind==null ||
                    m==null || m.ReturnType!=typeof(bool)) continue;

                configure=m;
                try { Install(m); }
                catch(Exception e) { WheelPlugin.Log.LogWarning("[wheel] guard: "+e.Message); }
                return true;
            }
            return false;
        }

        internal static bool Read(DrawModule dm,out int current)
        {
            current=-1;
            CanLiquify=false;
            try
            {
                if(!Bind() || !ReferenceEquals(board.GetValue(null),dm)) return false;
                session=(int)serial.GetValue(null);
                var data=frame.GetValue(null) as int[];
                if(session<=0 || data==null || data.Length<14 || data[0]!=session) return false;
                int flags=data[13];
                CanLiquify=installed && hasPush && (flags&16)!=0;
                current=ActiveOption(flags);
                if(current<0) current=Convert.ToInt32(kind.GetValue(style.GetValue(null)));
                if(current==8) current=16;
                ReadConfig();
                return true;
            }
            catch(Exception e){ WheelPlugin.Log.LogWarning("[wheel] bridge: "+e.Message);return false; }
        }

        internal static bool Select(DrawModule dm,int id)
        {
            if(id<0 || (id==8 && !CanLiquify) || id>12 || !ReferenceEquals(dm,DrawModule.DrawModuleInstance)) return false;
            if(configure==null || !ReferenceEquals(board.GetValue(null),dm) || (int)serial.GetValue(null)!=session)
                return false;
            var values=new int[7];
            if(id<Keys.Length)
            {
                var fields=("size pressure smoothing "+Options[id]).Split(' ');
                for(int j=0;j<7;j++)
                {
                    values[j]=Defaults[id][j];
                    if(fields[j]=="-" || !Config.TryGetValue(Keys[id]+"."+fields[j],out int n)) continue;
                    int max=j==0?99:id==4 && j==3?179:id==1 && j==6?90:100;
                    int min=id==0 && j>=2?-1:j==0 && id!=0?1:0;
                    if(n>=min && n<=max) values[j]=n;
                }
            }
            bool accepted=(bool)configure.Invoke(null,new object[]{session,id,values[0],values[1],values[2],
                values[3],values[4],values[5],values[6],true});
            if(!accepted) return false;
            if(id>=Keys.Length)
            {
                Release();
                optionId=id;
                optionBoard=dm;
                optionSession=session;
                WheelPlugin.Log.LogInfo($"[wheel] options tool={id} anchor={optionAnchor!=null}");
                return true;
            }
            if(Convert.ToInt32(kind.GetValue(style.GetValue(null)))!=id) return false;
            wheelSession=session;
            wheelBoard=dm;
            wheelKind=id;
            if(id==8)
            {
                pushReported=false;
                WheelPlugin.Log.LogInfo("[wheel] liquify selected, native drag enabled");
            }
            return true;
        }
    }
}
