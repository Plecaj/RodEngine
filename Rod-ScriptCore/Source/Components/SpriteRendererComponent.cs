using Rod.Internal;

namespace Rod;

public sealed class SpriteRendererComponent : Component
{
    public Vector4 Color
    {
        get => NativeApi.Current.SpriteRendererGetColor(Entity.ID);
        set => NativeApi.Current.SpriteRendererSetColor(Entity.ID, value);
    }

    public float TilingFactor
    {
        get => NativeApi.Current.SpriteRendererGetTilingFactor(Entity.ID);
        set => NativeApi.Current.SpriteRendererSetTilingFactor(Entity.ID, value);
    }

    public string TexturePath
    {
        get => NativeApi.Current.SpriteRendererGetTexturePath(Entity.ID);
        set => NativeApi.Current.SpriteRendererSetTexturePath(Entity.ID, value);
    }
}
