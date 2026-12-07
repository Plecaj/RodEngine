using Rod;

namespace TestScripts;

public class TrackedScript : ScriptBehaviour
{
    public float Amount = 1;

    protected override void OnCreate() => Record(new Vector3(Amount, 0, 0));
    protected override void OnUpdate(float timestep) => Record(new Vector3(0, Amount, 0));
    protected override void OnDestroy() => Record(new Vector3(0, 0, Amount));

    private static void Record(Vector3 change)
    {
        var transform = Rod.Entity.FindByName("Lifecycle").GetComponent<TransformComponent>();
        transform.Translation += change;
    }
}

public sealed class ReplacementScript : TrackedScript { }

public sealed class SelfRemovingScript : TrackedScript
{
    protected override void OnUpdate(float timestep)
    {
        base.OnUpdate(timestep);
        Entity.RemoveComponent<ScriptComponent>();
    }
}

public sealed class CascadeScript : TrackedScript
{
    public bool RemoveOnUpdate;
    public string Target = "";

    protected override void OnUpdate(float timestep)
    {
        if (RemoveOnUpdate)
            Entity.RemoveComponent<ScriptComponent>();
    }

    protected override void OnDestroy()
    {
        base.OnDestroy();
        Rod.Entity.FindByName(Target).RemoveComponent<ScriptComponent>();
    }
}
