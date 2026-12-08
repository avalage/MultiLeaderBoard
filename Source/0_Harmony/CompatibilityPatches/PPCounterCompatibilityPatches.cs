using System;
using System.Reflection;
using HarmonyLib;

namespace BeatLeader {
    internal static class PPCounterCompatibilityPatches {
        private static readonly Harmony Harmony = new("MultiLeaderboard.PPCounterCompatibility");
        private static bool _applied;
        private static bool _exceptionLogged;

        public static void ApplyRuntimePatches() {
            if (_applied) return;

            var installerType = AccessTools.TypeByName("PPCounter.Installers.CalculatorsInstaller");
            if (installerType == null) {
                return;
            }

            var installBindings = AccessTools.Method(installerType, "InstallBindings");
            if (installBindings == null) {
                Plugin.Log.Warn("[PPCounterCompat] Found PPCounter.Installers.CalculatorsInstaller, but InstallBindings was not found.");
                return;
            }

            var finalizer = new HarmonyMethod(typeof(PPCounterCompatibilityPatches).GetMethod(
                nameof(SuppressStartupTypeLoadException),
                AccessTools.all));
            Harmony.Patch(installBindings, finalizer: finalizer);

            _applied = true;
            Plugin.Log.Info("[PPCounterCompat] Installed PPCounter startup crash guard.");
        }

        private static Exception? SuppressStartupTypeLoadException(Exception? __exception) {
            if (__exception == null) {
                return null;
            }

            var root = __exception is TargetInvocationException tie && tie.InnerException != null
                ? tie.InnerException
                : __exception;

            if (root is TypeLoadException or MissingMethodException) {
                if (!_exceptionLogged) {
                    Plugin.Log.Warn(
                        $"[PPCounterCompat] Suppressed PPCounter startup crash ({root.GetType().Name}: {root.Message}) so Beat Saber can still launch. " +
                        "Please update or remove PPCounter for BeatLeader 0.10.x compatibility.");
                    _exceptionLogged = true;
                }

                return null;
            }

            return __exception;
        }
    }
}
