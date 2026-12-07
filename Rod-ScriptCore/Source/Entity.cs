using Rod.Internal;

namespace Rod;

public readonly struct Entity
{
    public readonly ulong ID;

    public Entity(ulong id)
    {
        ID = id;
    }

    public string Name
    {
        get => NativeApi.Current.EntityGetName(ID);
        set => NativeApi.Current.EntitySetName(ID, value);
    }

    public void SetName(string name)
    {
        NativeApi.Current.EntitySetName(ID, name);
    }

    public static Entity Create(string name = "Entity")
    {
        return new Entity(NativeApi.Current.EntityCreate(name));
    }

    public static Entity FindByName(string name)
    {
        return new Entity(NativeApi.Current.EntityFindByName(name));
    }

    public bool HasComponent<T>() where T : Component, new()
    {
        return NativeApi.Current.EntityHasComponent(ID, ComponentRegistry.GetComponentType<T>());
    }

    public T AddComponent<T>() where T : Component, new()
    {
        NativeApi.Current.EntityAddComponent(ID, ComponentRegistry.GetComponentType<T>());
        return GetComponent<T>();
    }

    public T GetComponent<T>() where T : Component, new()
    {
        return new T { Entity = this };
    }

    public void RemoveComponent<T>() where T : Component, new()
    {
        NativeApi.Current.EntityRemoveComponent(ID, ComponentRegistry.GetComponentType<T>());
    }

    public bool IsValid => ID != 0;
}
