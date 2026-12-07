using Rod.Internal;

namespace Rod;

public static class Log
{
    public static void Trace(string message) => NativeApi.Current.LogMessage(0, message);
    public static void Info(string message) => NativeApi.Current.LogMessage(1, message);
    public static void Warn(string message) => NativeApi.Current.LogMessage(2, message);
    public static void Error(string message) => NativeApi.Current.LogMessage(3, message);
}
