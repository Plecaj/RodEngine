using System.Runtime.InteropServices;

namespace Rod.Internal;

internal sealed class NativeApi
{
    [ThreadStatic] private static NativeApi? s_Current;
    private readonly Dictionary<string, IntPtr> m_Functions = new();
    private readonly IntPtr m_Context;

    public NativeApi(IntPtr context) => m_Context = context;

    public static NativeApi Current => s_Current ?? throw new InvalidOperationException("No script callback is active");

    public readonly struct Scope : IDisposable
    {
        private readonly NativeApi? m_Previous;

        public Scope(NativeApi api)
        {
            m_Previous = s_Current;
            s_Current = api;
        }

        public void Dispose() => s_Current = m_Previous;
    }

    [UnmanagedFunctionPointer(CallingConvention.Cdecl)] private delegate void LogMessageFn(IntPtr context, int level, [MarshalAs(UnmanagedType.LPUTF8Str)] string message);
    [UnmanagedFunctionPointer(CallingConvention.Cdecl)] [return: MarshalAs(UnmanagedType.I1)] private delegate bool InputIsKeyPressedFn(IntPtr context, int keycode);
    [UnmanagedFunctionPointer(CallingConvention.Cdecl)] [return: MarshalAs(UnmanagedType.I1)] private delegate bool InputIsMouseButtonPressedFn(IntPtr context, int button);
    [UnmanagedFunctionPointer(CallingConvention.Cdecl)] private delegate Vector2 InputGetMousePositionFn(IntPtr context);
    [UnmanagedFunctionPointer(CallingConvention.Cdecl)] private delegate ulong EntityCreateFn(IntPtr context, [MarshalAs(UnmanagedType.LPUTF8Str)] string name);
    [UnmanagedFunctionPointer(CallingConvention.Cdecl)] private delegate void EntityDestroyFn(IntPtr context, ulong entityID);
    [UnmanagedFunctionPointer(CallingConvention.Cdecl)] private delegate ulong EntityFindByNameFn(IntPtr context, [MarshalAs(UnmanagedType.LPUTF8Str)] string name);
    [UnmanagedFunctionPointer(CallingConvention.Cdecl)] private delegate IntPtr EntityGetNameFn(IntPtr context, ulong entityID);
    [UnmanagedFunctionPointer(CallingConvention.Cdecl)] private delegate void EntitySetNameFn(IntPtr context, ulong entityID, [MarshalAs(UnmanagedType.LPUTF8Str)] string name);
    [UnmanagedFunctionPointer(CallingConvention.Cdecl)] [return: MarshalAs(UnmanagedType.I1)] private delegate bool EntityHasComponentFn(IntPtr context, ulong entityID, int componentType);
    [UnmanagedFunctionPointer(CallingConvention.Cdecl)] private delegate void EntityAddComponentFn(IntPtr context, ulong entityID, int componentType);
    [UnmanagedFunctionPointer(CallingConvention.Cdecl)] private delegate void EntityRemoveComponentFn(IntPtr context, ulong entityID, int componentType);
    [UnmanagedFunctionPointer(CallingConvention.Cdecl)] [return: MarshalAs(UnmanagedType.I1)] private delegate bool GetBoolFn(IntPtr context, ulong entityID);
    [UnmanagedFunctionPointer(CallingConvention.Cdecl)] private delegate void SetBoolFn(IntPtr context, ulong entityID, [MarshalAs(UnmanagedType.I1)] bool value);
    [UnmanagedFunctionPointer(CallingConvention.Cdecl)] private delegate int GetIntFn(IntPtr context, ulong entityID);
    [UnmanagedFunctionPointer(CallingConvention.Cdecl)] private delegate void SetIntFn(IntPtr context, ulong entityID, int value);
    [UnmanagedFunctionPointer(CallingConvention.Cdecl)] private delegate Vector3 TransformGetVector3Fn(IntPtr context, ulong entityID);
    [UnmanagedFunctionPointer(CallingConvention.Cdecl)] private delegate void TransformSetVector3Fn(IntPtr context, ulong entityID, Vector3 value);
    [UnmanagedFunctionPointer(CallingConvention.Cdecl)] private delegate Vector4 GetVector4Fn(IntPtr context, ulong entityID);
    [UnmanagedFunctionPointer(CallingConvention.Cdecl)] private delegate void SetVector4Fn(IntPtr context, ulong entityID, Vector4 value);
    [UnmanagedFunctionPointer(CallingConvention.Cdecl)] private delegate float GetFloatFn(IntPtr context, ulong entityID);
    [UnmanagedFunctionPointer(CallingConvention.Cdecl)] private delegate void SetFloatFn(IntPtr context, ulong entityID, float value);
    [UnmanagedFunctionPointer(CallingConvention.Cdecl)] private delegate IntPtr GetStringFn(IntPtr context, ulong entityID);
    [UnmanagedFunctionPointer(CallingConvention.Cdecl)] private delegate void SetStringFn(IntPtr context, ulong entityID, [MarshalAs(UnmanagedType.LPUTF8Str)] string value);
    [UnmanagedFunctionPointer(CallingConvention.Cdecl)] private delegate Vector3 GetVector3Fn(IntPtr context, ulong entityID);
    [UnmanagedFunctionPointer(CallingConvention.Cdecl)] private delegate void SetVector3Fn(IntPtr context, ulong entityID, Vector3 value);

    public void Register(string name, IntPtr function)
    {
        m_Functions[name] = function;
    }

    public void LogMessage(int level, string message)
    {
        Get<LogMessageFn>("Log.Message")(m_Context, level, message);
    }

    public bool InputIsKeyPressed(int keycode) => Get<InputIsKeyPressedFn>("Input.IsKeyPressed")(m_Context, keycode);
    public bool InputIsMouseButtonPressed(int button) => Get<InputIsMouseButtonPressedFn>("Input.IsMouseButtonPressed")(m_Context, button);
    public Vector2 InputGetMousePosition() => Get<InputGetMousePositionFn>("Input.GetMousePosition")(m_Context);

    public ulong EntityCreate(string name) => Get<EntityCreateFn>("Entity.Create")(m_Context, name);
    public void EntityDestroy(ulong entityID) => Get<EntityDestroyFn>("Entity.Destroy")(m_Context, entityID);
    public ulong EntityFindByName(string name) => Get<EntityFindByNameFn>("Entity.FindByName")(m_Context, name);
    public string EntityGetName(ulong entityID) => PtrToStringAndFree(Get<EntityGetNameFn>("Entity.GetName")(m_Context, entityID));
    public void EntitySetName(ulong entityID, string name) => Get<EntitySetNameFn>("Entity.SetName")(m_Context, entityID, name);
    public bool EntityHasComponent(ulong entityID, int componentType) => Get<EntityHasComponentFn>("Entity.HasComponent")(m_Context, entityID, componentType);
    public void EntityAddComponent(ulong entityID, int componentType) => Get<EntityAddComponentFn>("Entity.AddComponent")(m_Context, entityID, componentType);
    public void EntityRemoveComponent(ulong entityID, int componentType) => Get<EntityRemoveComponentFn>("Entity.RemoveComponent")(m_Context, entityID, componentType);

    public bool CameraGetPrimary(ulong entityID) => Get<GetBoolFn>("Camera.GetPrimary")(m_Context, entityID);
    public void CameraSetPrimary(ulong entityID, bool value) => Get<SetBoolFn>("Camera.SetPrimary")(m_Context, entityID, value);
    public bool CameraGetFixedAspectRatio(ulong entityID) => Get<GetBoolFn>("Camera.GetFixedAspectRatio")(m_Context, entityID);
    public void CameraSetFixedAspectRatio(ulong entityID, bool value) => Get<SetBoolFn>("Camera.SetFixedAspectRatio")(m_Context, entityID, value);
    public int CameraGetProjectionType(ulong entityID) => Get<GetIntFn>("Camera.GetProjectionType")(m_Context, entityID);
    public void CameraSetProjectionType(ulong entityID, int value) => Get<SetIntFn>("Camera.SetProjectionType")(m_Context, entityID, value);
    public float CameraGetPerspectiveVerticalFOV(ulong entityID) => Get<GetFloatFn>("Camera.GetPerspectiveVerticalFOV")(m_Context, entityID);
    public void CameraSetPerspectiveVerticalFOV(ulong entityID, float value) => Get<SetFloatFn>("Camera.SetPerspectiveVerticalFOV")(m_Context, entityID, value);
    public float CameraGetPerspectiveNearClip(ulong entityID) => Get<GetFloatFn>("Camera.GetPerspectiveNearClip")(m_Context, entityID);
    public void CameraSetPerspectiveNearClip(ulong entityID, float value) => Get<SetFloatFn>("Camera.SetPerspectiveNearClip")(m_Context, entityID, value);
    public float CameraGetPerspectiveFarClip(ulong entityID) => Get<GetFloatFn>("Camera.GetPerspectiveFarClip")(m_Context, entityID);
    public void CameraSetPerspectiveFarClip(ulong entityID, float value) => Get<SetFloatFn>("Camera.SetPerspectiveFarClip")(m_Context, entityID, value);
    public float CameraGetOrthographicSize(ulong entityID) => Get<GetFloatFn>("Camera.GetOrthographicSize")(m_Context, entityID);
    public void CameraSetOrthographicSize(ulong entityID, float value) => Get<SetFloatFn>("Camera.SetOrthographicSize")(m_Context, entityID, value);
    public float CameraGetOrthographicNearClip(ulong entityID) => Get<GetFloatFn>("Camera.GetOrthographicNearClip")(m_Context, entityID);
    public void CameraSetOrthographicNearClip(ulong entityID, float value) => Get<SetFloatFn>("Camera.SetOrthographicNearClip")(m_Context, entityID, value);
    public float CameraGetOrthographicFarClip(ulong entityID) => Get<GetFloatFn>("Camera.GetOrthographicFarClip")(m_Context, entityID);
    public void CameraSetOrthographicFarClip(ulong entityID, float value) => Get<SetFloatFn>("Camera.SetOrthographicFarClip")(m_Context, entityID, value);

    public Vector3 TransformGetTranslation(ulong entityID) => Get<TransformGetVector3Fn>("Transform.GetTranslation")(m_Context, entityID);
    public void TransformSetTranslation(ulong entityID, Vector3 value) => Get<TransformSetVector3Fn>("Transform.SetTranslation")(m_Context, entityID, value);
    public Vector3 TransformGetRotation(ulong entityID) => Get<TransformGetVector3Fn>("Transform.GetRotation")(m_Context, entityID);
    public void TransformSetRotation(ulong entityID, Vector3 value) => Get<TransformSetVector3Fn>("Transform.SetRotation")(m_Context, entityID, value);
    public Vector3 TransformGetScale(ulong entityID) => Get<TransformGetVector3Fn>("Transform.GetScale")(m_Context, entityID);
    public void TransformSetScale(ulong entityID, Vector3 value) => Get<TransformSetVector3Fn>("Transform.SetScale")(m_Context, entityID, value);

    public Vector4 SpriteRendererGetColor(ulong entityID) => Get<GetVector4Fn>("SpriteRenderer.GetColor")(m_Context, entityID);
    public void SpriteRendererSetColor(ulong entityID, Vector4 value) => Get<SetVector4Fn>("SpriteRenderer.SetColor")(m_Context, entityID, value);
    public float SpriteRendererGetTilingFactor(ulong entityID) => Get<GetFloatFn>("SpriteRenderer.GetTilingFactor")(m_Context, entityID);
    public void SpriteRendererSetTilingFactor(ulong entityID, float value) => Get<SetFloatFn>("SpriteRenderer.SetTilingFactor")(m_Context, entityID, value);
    public string SpriteRendererGetTexturePath(ulong entityID) => PtrToStringAndFree(Get<GetStringFn>("SpriteRenderer.GetTexturePath")(m_Context, entityID));
    public void SpriteRendererSetTexturePath(ulong entityID, string value) => Get<SetStringFn>("SpriteRenderer.SetTexturePath")(m_Context, entityID, value);

    public string MeshGetPath(ulong entityID) => PtrToStringAndFree(Get<GetStringFn>("Mesh.GetPath")(m_Context, entityID));
    public void MeshSetPath(ulong entityID, string value) => Get<SetStringFn>("Mesh.SetPath")(m_Context, entityID, value);
    public Vector4 MeshGetAlbedo(ulong entityID) => Get<GetVector4Fn>("Mesh.GetAlbedo")(m_Context, entityID);
    public void MeshSetAlbedo(ulong entityID, Vector4 value) => Get<SetVector4Fn>("Mesh.SetAlbedo")(m_Context, entityID, value);
    public Vector3 MeshGetEmissive(ulong entityID) => Get<GetVector3Fn>("Mesh.GetEmissive")(m_Context, entityID);
    public void MeshSetEmissive(ulong entityID, Vector3 value) => Get<SetVector3Fn>("Mesh.SetEmissive")(m_Context, entityID, value);
    public float MeshGetRoughness(ulong entityID) => Get<GetFloatFn>("Mesh.GetRoughness")(m_Context, entityID);
    public void MeshSetRoughness(ulong entityID, float value) => Get<SetFloatFn>("Mesh.SetRoughness")(m_Context, entityID, value);
    public float MeshGetMetallic(ulong entityID) => Get<GetFloatFn>("Mesh.GetMetallic")(m_Context, entityID);
    public void MeshSetMetallic(ulong entityID, float value) => Get<SetFloatFn>("Mesh.SetMetallic")(m_Context, entityID, value);

    public Vector3 DirectionalLightGetDirection(ulong entityID) => Get<GetVector3Fn>("DirectionalLight.GetDirection")(m_Context, entityID);
    public void DirectionalLightSetDirection(ulong entityID, Vector3 value) => Get<SetVector3Fn>("DirectionalLight.SetDirection")(m_Context, entityID, value);
    public Vector3 DirectionalLightGetColor(ulong entityID) => Get<GetVector3Fn>("DirectionalLight.GetColor")(m_Context, entityID);
    public void DirectionalLightSetColor(ulong entityID, Vector3 value) => Get<SetVector3Fn>("DirectionalLight.SetColor")(m_Context, entityID, value);
    public float DirectionalLightGetIntensity(ulong entityID) => Get<GetFloatFn>("DirectionalLight.GetIntensity")(m_Context, entityID);
    public void DirectionalLightSetIntensity(ulong entityID, float value) => Get<SetFloatFn>("DirectionalLight.SetIntensity")(m_Context, entityID, value);

    public string ScriptGetClassName(ulong entityID) => PtrToStringAndFree(Get<GetStringFn>("Script.GetClassName")(m_Context, entityID));
    public void ScriptSetClassName(ulong entityID, string value) => Get<SetStringFn>("Script.SetClassName")(m_Context, entityID, value);

    private T Get<T>(string name) where T : Delegate
    {
        return Marshal.GetDelegateForFunctionPointer<T>(m_Functions[name]);
    }

    private static string PtrToStringAndFree(IntPtr value)
    {
        if (value == IntPtr.Zero)
            return string.Empty;

        string result = Marshal.PtrToStringUTF8(value) ?? string.Empty;
        Marshal.FreeCoTaskMem(value);
        return result;
    }
}
