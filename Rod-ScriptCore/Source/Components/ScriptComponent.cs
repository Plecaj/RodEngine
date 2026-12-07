using Rod.Internal;

namespace Rod;

public sealed class ScriptComponent : Component
{
    public string ClassName
    {
        get => NativeApi.Current.ScriptGetClassName(Entity.ID);
        set => NativeApi.Current.ScriptSetClassName(Entity.ID, value);
    }
}
