using Rod.Internal;

namespace Rod;

public sealed class DirectionalLightComponent : Component
{
    public Vector3 Direction
    {
        get => NativeApi.Current.DirectionalLightGetDirection(Entity.ID);
        set => NativeApi.Current.DirectionalLightSetDirection(Entity.ID, value);
    }

    public Vector3 Color
    {
        get => NativeApi.Current.DirectionalLightGetColor(Entity.ID);
        set => NativeApi.Current.DirectionalLightSetColor(Entity.ID, value);
    }

    public float Intensity
    {
        get => NativeApi.Current.DirectionalLightGetIntensity(Entity.ID);
        set => NativeApi.Current.DirectionalLightSetIntensity(Entity.ID, value);
    }
}
