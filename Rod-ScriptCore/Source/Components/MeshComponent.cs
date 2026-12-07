using Rod.Internal;

namespace Rod;

public sealed class MeshComponent : Component
{
    public string Path
    {
        get => NativeApi.Current.MeshGetPath(Entity.ID);
        set => NativeApi.Current.MeshSetPath(Entity.ID, value);
    }

    public Vector4 Albedo
    {
        get => NativeApi.Current.MeshGetAlbedo(Entity.ID);
        set => NativeApi.Current.MeshSetAlbedo(Entity.ID, value);
    }

    public Vector3 Emissive
    {
        get => NativeApi.Current.MeshGetEmissive(Entity.ID);
        set => NativeApi.Current.MeshSetEmissive(Entity.ID, value);
    }

    public float Roughness
    {
        get => NativeApi.Current.MeshGetRoughness(Entity.ID);
        set => NativeApi.Current.MeshSetRoughness(Entity.ID, value);
    }

    public float Metallic
    {
        get => NativeApi.Current.MeshGetMetallic(Entity.ID);
        set => NativeApi.Current.MeshSetMetallic(Entity.ID, value);
    }
}
