using Rod.Internal;

namespace Rod;

public sealed class TransformComponent : Component
{
    public Vector3 Translation
    {
        get => NativeApi.Current.TransformGetTranslation(Entity.ID);
        set => NativeApi.Current.TransformSetTranslation(Entity.ID, value);
    }

    public Vector3 Rotation
    {
        get => NativeApi.Current.TransformGetRotation(Entity.ID);
        set => NativeApi.Current.TransformSetRotation(Entity.ID, value);
    }

    public Vector3 Scale
    {
        get => NativeApi.Current.TransformGetScale(Entity.ID);
        set => NativeApi.Current.TransformSetScale(Entity.ID, value);
    }
}
