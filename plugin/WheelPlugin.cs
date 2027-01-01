using System;
using BepInEx;
using BepInEx.Configuration;
using BepInEx.Logging;
using BepInEx.Unity.Mono;
using HarmonyLib;
using UnityEngine;

namespace GuguWheel
{
    [BepInPlugin(Id, "GuguWheel", "1.0.2")]
    public sealed class WheelPlugin : BaseUnityPlugin
    {
        public const string Id = "com.dsh.guguwheel";
        internal static ManualLogSource Log;
        private ConfigEntry<KeyCode> _key;
        private Harmony _owner;
        private bool _active;

        // Optional callback from the companion gallery. No reference to its assembly.
        internal static bool PanelOpen
        {
            get
            {
                var blocked = AppDomain.CurrentDomain.GetData("com.dsh.dg.modal.v1") as Func<bool>;
                return blocked != null && blocked();
            }
        }

        private void Awake()
        {
            Log = Logger;
            _key = Config.Bind("Wheel", "Hotkey", KeyCode.Q,
                "轻按后点击，或按住后松开选择。None 关闭快捷键。");
            if (!Config.Bind("Wheel", "Enabled", true, "是否启用轮盘。重启游戏后生效。").Value)
            {
                Log.LogInfo("Wheel disabled by configuration.");
                return;
            }
            _owner = new Harmony(Id);
            // The bridge may arrive after BepInEx. Read() retries when the wheel opens.
            WheelBridge.Initialize(_owner);
            _active = true;
            Log.LogInfo($"Standalone wheel ready, hotkey={_key.Value}");
        }

        private void Update()
        {
            if (_active) BrushWheel.Tick(_key.Value);
        }

        private void OnDestroy()
        {
            if (!_active) return;
            _active = false;
            try { BrushWheel.Shutdown(); }
            finally { _owner?.UnpatchSelf(); }
        }
    }
}
