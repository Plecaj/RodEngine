using Rod.Internal;

namespace Rod;

public static class Input
{
    public static bool IsKeyPressed(int keycode)
    {
        return NativeApi.Current.InputIsKeyPressed(keycode);
    }

    public static bool IsMouseButtonPressed(int button)
    {
        return NativeApi.Current.InputIsMouseButtonPressed(button);
    }

    public static Vector2 MousePosition => NativeApi.Current.InputGetMousePosition();
}
