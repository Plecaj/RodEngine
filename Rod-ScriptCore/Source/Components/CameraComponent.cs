using Rod.Internal;

namespace Rod;

public enum CameraProjectionType
{
    Perspective = 0,
    Orthographic = 1
}

public sealed class CameraComponent : Component
{
    public bool Primary
    {
        get => NativeApi.Current.CameraGetPrimary(Entity.ID);
        set => NativeApi.Current.CameraSetPrimary(Entity.ID, value);
    }

    public bool FixedAspectRatio
    {
        get => NativeApi.Current.CameraGetFixedAspectRatio(Entity.ID);
        set => NativeApi.Current.CameraSetFixedAspectRatio(Entity.ID, value);
    }

    public CameraProjectionType ProjectionType
    {
        get => (CameraProjectionType)NativeApi.Current.CameraGetProjectionType(Entity.ID);
        set => NativeApi.Current.CameraSetProjectionType(Entity.ID, (int)value);
    }

    public float PerspectiveVerticalFOV
    {
        get => NativeApi.Current.CameraGetPerspectiveVerticalFOV(Entity.ID);
        set => NativeApi.Current.CameraSetPerspectiveVerticalFOV(Entity.ID, value);
    }

    public float PerspectiveNearClip
    {
        get => NativeApi.Current.CameraGetPerspectiveNearClip(Entity.ID);
        set => NativeApi.Current.CameraSetPerspectiveNearClip(Entity.ID, value);
    }

    public float PerspectiveFarClip
    {
        get => NativeApi.Current.CameraGetPerspectiveFarClip(Entity.ID);
        set => NativeApi.Current.CameraSetPerspectiveFarClip(Entity.ID, value);
    }

    public float OrthographicSize
    {
        get => NativeApi.Current.CameraGetOrthographicSize(Entity.ID);
        set => NativeApi.Current.CameraSetOrthographicSize(Entity.ID, value);
    }

    public float OrthographicNearClip
    {
        get => NativeApi.Current.CameraGetOrthographicNearClip(Entity.ID);
        set => NativeApi.Current.CameraSetOrthographicNearClip(Entity.ID, value);
    }

    public float OrthographicFarClip
    {
        get => NativeApi.Current.CameraGetOrthographicFarClip(Entity.ID);
        set => NativeApi.Current.CameraSetOrthographicFarClip(Entity.ID, value);
    }
}
