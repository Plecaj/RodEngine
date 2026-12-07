using System.Reflection;
using System.Runtime.CompilerServices;
using System.Runtime.InteropServices;
using System.Runtime.Loader;
using System.Text.Json;

namespace Rod.Internal;

[StructLayout(LayoutKind.Sequential)]
public readonly struct NativeCall
{
    public readonly IntPtr Name;
    public readonly IntPtr Function;
}

public sealed unsafe class ScriptHost
{
    private readonly record struct ScriptInstance(ScriptBehaviour Behaviour, bool Started);

    private readonly NativeApi m_Api;
    private readonly Dictionary<ulong, ScriptInstance> m_Instances = new();
    private AssemblyLoadContext? m_LoadContext;
    private Assembly? m_GameAssembly;

    private ScriptHost(IntPtr context, NativeCall* calls, int count)
    {
        m_Api = new NativeApi(context);
        for (int i = 0; i < count; i++)
        {
            string? name = Marshal.PtrToStringUTF8(calls[i].Name);
            if (!string.IsNullOrEmpty(name))
                m_Api.Register(name, calls[i].Function);
        }
    }
    [UnmanagedCallersOnly(CallConvs = [typeof(CallConvCdecl)])]
    public static IntPtr Open(IntPtr context, NativeCall* calls, int count)
    {
        try
        {
            return GCHandle.ToIntPtr(GCHandle.Alloc(new ScriptHost(context, calls, count)));
        }
        catch (Exception error)
        {
            Console.Error.WriteLine(error.Message);
            return IntPtr.Zero;
        }
    }

    [UnmanagedCallersOnly(CallConvs = [typeof(CallConvCdecl)])]
    public static void Close(IntPtr handle)
    {
        var owner = GCHandle.FromIntPtr(handle);
        try
        {
            var host = (ScriptHost)owner.Target!;
            using var scope = new NativeApi.Scope(host.m_Api);
            host.UnloadAssembly();
        }
        finally
        {
            owner.Free();
        }
    }

    [UnmanagedCallersOnly(CallConvs = [typeof(CallConvCdecl)])]
    public static IntPtr LoadAssembly(IntPtr handle, byte* assemblyPath, int reloadable)
    {
        var host = FromHandle(handle);
        using var scope = new NativeApi.Scope(host.m_Api);
        string path = Marshal.PtrToStringUTF8((IntPtr)assemblyPath) ?? string.Empty;
        return host.LoadGameAssembly(path, reloadable != 0);
    }

    [UnmanagedCallersOnly(CallConvs = [typeof(CallConvCdecl)])]
    public static int CreateScript(IntPtr handle, ulong entityID, byte* classNamePtr)
    {
        var host = FromHandle(handle);
        using var scope = new NativeApi.Scope(host.m_Api);
        string className = Marshal.PtrToStringUTF8((IntPtr)classNamePtr) ?? string.Empty;
        return host.CreateInstance(entityID, className) ? 1 : 0;
    }

    [UnmanagedCallersOnly(CallConvs = [typeof(CallConvCdecl)])]
    public static void StartScript(IntPtr handle, ulong entityID)
    {
        var host = FromHandle(handle);
        using var scope = new NativeApi.Scope(host.m_Api);
        if (host.m_Instances.TryGetValue(entityID, out var instance) && !instance.Started)
        {
            host.m_Instances[entityID] = instance with { Started = true };
            InvokeCallback(instance.Behaviour.InvokeOnCreate);
        }
    }

    [UnmanagedCallersOnly(CallConvs = [typeof(CallConvCdecl)])]
    public static void UpdateScript(IntPtr handle, ulong entityID, float timestep)
    {
        var host = FromHandle(handle);
        using var scope = new NativeApi.Scope(host.m_Api);
        if (host.m_Instances.TryGetValue(entityID, out var instance) && instance.Started)
        {
            try
            {
                instance.Behaviour.InvokeOnUpdate(timestep);
            }
            catch (Exception error)
            {
                Log.Error(error.ToString());
            }
        }
    }

    [UnmanagedCallersOnly(CallConvs = [typeof(CallConvCdecl)])]
    public static void DestroyScript(IntPtr handle, ulong entityID)
    {
        var host = FromHandle(handle);
        using var scope = new NativeApi.Scope(host.m_Api);
        if (host.m_Instances.Remove(entityID, out var instance))
            DestroyInstance(instance);
    }

    [UnmanagedCallersOnly(CallConvs = [typeof(CallConvCdecl)])]
    public static void StopScripts(IntPtr handle)
    {
        var host = FromHandle(handle);
        using var scope = new NativeApi.Scope(host.m_Api);
        host.ClearInstances();
    }

    [UnmanagedCallersOnly(CallConvs = [typeof(CallConvCdecl)])]
    public static void SetFieldValue(IntPtr handle, ulong entityID, byte* fieldNamePtr, byte* valuePtr)
    {
        var host = FromHandle(handle);
        if (!host.m_Instances.TryGetValue(entityID, out var instance))
            return;

        string fieldName = Marshal.PtrToStringUTF8((IntPtr)fieldNamePtr) ?? string.Empty;
        string value = Marshal.PtrToStringUTF8((IntPtr)valuePtr) ?? string.Empty;
        ScriptMetadata.SetFieldValue(instance.Behaviour, fieldName, value);
    }

    private static ScriptHost FromHandle(IntPtr handle) => (ScriptHost)GCHandle.FromIntPtr(handle).Target!;

    private IntPtr LoadGameAssembly(string path, bool reloadable)
    {
        var loadContext = new AssemblyLoadContext("RodGameScripts", isCollectible: true);
        Assembly assembly;
        string metadata;
        try
        {
            var resolver = new AssemblyDependencyResolver(path);
            loadContext.Resolving += (context, name) => ResolveScriptAssembly(context, name, resolver, reloadable);
            assembly = LoadAssemblyFile(loadContext, path, reloadable);
            metadata = ScriptMetadata.Describe(assembly);
        }
        catch (Exception error)
        {
            loadContext.Unload();
            return Marshal.StringToCoTaskMemUTF8(JsonSerializer.Serialize(new { error = error.Message }));
        }

        var result = Marshal.StringToCoTaskMemUTF8(metadata);
        UnloadAssembly();
        m_LoadContext = loadContext;
        m_GameAssembly = assembly;
        return result;
    }

    private void UnloadAssembly()
    {
        ClearInstances();
        m_GameAssembly = null;
        m_LoadContext?.Unload();
        m_LoadContext = null;
    }

    private void ClearInstances()
    {
        foreach (var instance in m_Instances.Values)
            DestroyInstance(instance);
        m_Instances.Clear();
    }

    private static void DestroyInstance(ScriptInstance instance)
    {
        if (instance.Started)
            InvokeCallback(instance.Behaviour.InvokeOnDestroy);
    }

    private static Assembly? ResolveScriptAssembly(
        AssemblyLoadContext context, AssemblyName assemblyName, AssemblyDependencyResolver resolver, bool reloadable)
    {
        Assembly scriptCoreAssembly = typeof(ScriptBehaviour).Assembly;
        if (AssemblyName.ReferenceMatchesDefinition(scriptCoreAssembly.GetName(), assemblyName))
            return scriptCoreAssembly;
        string? path = resolver.ResolveAssemblyToPath(assemblyName);
        return path == null ? null : LoadAssemblyFile(context, path, reloadable);
    }

    private static Assembly LoadAssemblyFile(AssemblyLoadContext context, string path, bool reloadable)
    {
        if (!reloadable)
            return context.LoadFromAssemblyPath(path);

        using var assembly = File.OpenRead(path);
        string symbolsPath = Path.ChangeExtension(path, ".pdb");
        using var symbols = File.Exists(symbolsPath) ? File.OpenRead(symbolsPath) : null;
        return context.LoadFromStream(assembly, symbols);
    }

    private bool CreateInstance(ulong entityID, string className)
    {
        Type? type = m_GameAssembly?.GetType(className);
        if (type == null || type.IsAbstract || !typeof(ScriptBehaviour).IsAssignableFrom(type) ||
            m_Instances.ContainsKey(entityID))
            return false;

        try
        {
            if (Activator.CreateInstance(type) is not ScriptBehaviour instance)
                return false;
            instance.Entity = new Entity(entityID);
            m_Instances.Add(entityID, new ScriptInstance(instance, Started: false));
            return true;
        }
        catch (Exception error)
        {
            Log.Error(error.ToString());
            return false;
        }
    }

    private static void InvokeCallback(Action callback)
    {
        try
        {
            callback();
        }
        catch (Exception error)
        {
            Log.Error(error.ToString());
        }
    }
}
