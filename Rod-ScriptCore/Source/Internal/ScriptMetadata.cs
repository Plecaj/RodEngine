using System.Globalization;
using System.Reflection;
using System.Text.Json;

namespace Rod.Internal;

internal static class ScriptMetadata
{
    private static readonly Dictionary<Type, string> s_FieldTypeNames = new()
    {
        [typeof(float)] = "Single",
        [typeof(double)] = "Double",
        [typeof(bool)] = "Boolean",
        [typeof(char)] = "Char",
        [typeof(byte)] = "Byte",
        [typeof(short)] = "Int16",
        [typeof(int)] = "Int32",
        [typeof(long)] = "Int64",
        [typeof(sbyte)] = "SByte",
        [typeof(ushort)] = "UInt16",
        [typeof(uint)] = "UInt32",
        [typeof(ulong)] = "UInt64",
        [typeof(Vector2)] = "Vector2",
        [typeof(Vector3)] = "Vector3",
        [typeof(Vector4)] = "Vector4",
        [typeof(Entity)] = "Entity",
        [typeof(string)] = "String"
    };
    private static readonly Dictionary<Type, Func<string, object>> s_FieldParsers = new()
    {
        [typeof(float)] = value => float.Parse(value, CultureInfo.InvariantCulture),
        [typeof(double)] = value => double.Parse(value, CultureInfo.InvariantCulture),
        [typeof(bool)] = value => bool.Parse(value),
        [typeof(byte)] = value => byte.Parse(value, CultureInfo.InvariantCulture),
        [typeof(short)] = value => short.Parse(value, CultureInfo.InvariantCulture),
        [typeof(int)] = value => int.Parse(value, CultureInfo.InvariantCulture),
        [typeof(long)] = value => long.Parse(value, CultureInfo.InvariantCulture),
        [typeof(sbyte)] = value => sbyte.Parse(value, CultureInfo.InvariantCulture),
        [typeof(ushort)] = value => ushort.Parse(value, CultureInfo.InvariantCulture),
        [typeof(uint)] = value => uint.Parse(value, CultureInfo.InvariantCulture),
        [typeof(ulong)] = value => ulong.Parse(value, CultureInfo.InvariantCulture),
        [typeof(string)] = value => value,
        [typeof(Entity)] = value => new Entity(ulong.Parse(value, CultureInfo.InvariantCulture)),
        [typeof(Vector2)] = value => ParseVector2(value),
        [typeof(Vector3)] = value => ParseVector3(value),
        [typeof(Vector4)] = value => ParseVector4(value)
    };

    public static void SetFieldValue(ScriptBehaviour instance, string fieldName, string value)
    {
        FieldInfo? field = instance.GetType().GetField(fieldName, BindingFlags.Instance | BindingFlags.Public | BindingFlags.NonPublic);
        if (field == null || !IsSerializableField(field))
            return;

        object? convertedValue = ConvertStringToFieldValue(field.FieldType, value);
        if (convertedValue != null)
            field.SetValue(instance, convertedValue);
    }

    public static string Describe(Assembly assembly)
    {
        var classes = GetLoadableTypes(assembly)
            .Where(type => type.IsClass && !type.IsAbstract && typeof(ScriptBehaviour).IsAssignableFrom(type))
            .Select(BuildClassMetadata);

        return JsonSerializer.Serialize(new { classes });
    }

    private static object BuildClassMetadata(Type type)
    {
        object? defaultInstance = CreateDefaultInstance(type);

        return new
        {
            fullName = type.FullName ?? type.Name,
            @namespace = type.Namespace ?? string.Empty,
            name = type.Name,
            fields = type.GetFields(BindingFlags.Instance | BindingFlags.Public | BindingFlags.NonPublic)
                .Where(IsSerializableField)
                .Select(field => new
                {
                    name = field.Name,
                    type = GetFieldTypeName(field.FieldType),
                    defaultValue = GetFieldDefaultValue(defaultInstance, field)
                })
        };
    }

    private static object? CreateDefaultInstance(Type type)
    {
        try
        {
            return Activator.CreateInstance(type, nonPublic: true);
        }
        catch
        {
            return null;
        }
    }

    private static string GetFieldDefaultValue(object? instance, FieldInfo field)
    {
        if (instance == null)
            return string.Empty;

        try
        {
            return FieldValueToString(field.GetValue(instance));
        }
        catch
        {
            return string.Empty;
        }
    }

    private static string FieldValueToString(object? value)
    {
        if (value == null)
            return string.Empty;
        if (value is bool boolValue)
            return boolValue ? "true" : "false";
        if (value is string stringValue)
            return stringValue;
        if (value is Vector2 vector2)
            return string.Join(',', vector2.X.ToString(CultureInfo.InvariantCulture), vector2.Y.ToString(CultureInfo.InvariantCulture));
        if (value is Vector3 vector3)
            return string.Join(',', vector3.X.ToString(CultureInfo.InvariantCulture), vector3.Y.ToString(CultureInfo.InvariantCulture), vector3.Z.ToString(CultureInfo.InvariantCulture));
        if (value is Vector4 vector4)
            return string.Join(',', vector4.X.ToString(CultureInfo.InvariantCulture), vector4.Y.ToString(CultureInfo.InvariantCulture), vector4.Z.ToString(CultureInfo.InvariantCulture), vector4.W.ToString(CultureInfo.InvariantCulture));
        if (value is Entity entity)
            return entity.ID.ToString(CultureInfo.InvariantCulture);
        if (value is IFormattable formattable)
            return formattable.ToString(null, CultureInfo.InvariantCulture);
        return value.ToString() ?? string.Empty;
    }

    private static IEnumerable<Type> GetLoadableTypes(Assembly assembly)
    {
        try
        {
            return assembly.GetTypes();
        }
        catch (ReflectionTypeLoadException e)
        {
            return e.Types.Where(type => type != null)!;
        }
    }

    private static bool IsSerializableField(FieldInfo field)
    {
        if (field.IsStatic || field.IsInitOnly)
            return false;
        if (field.GetCustomAttribute<HideInInspectorAttribute>() != null)
            return false;
        return field.IsPublic || field.GetCustomAttribute<SerializeFieldAttribute>() != null;
    }

    private static string GetFieldTypeName(Type type)
    {
        return s_FieldTypeNames.TryGetValue(type, out string? name) ? name : type.Name;
    }

    private static object? ConvertStringToFieldValue(Type type, string value)
    {
        try
        {
            if (type == typeof(char)) return string.IsNullOrEmpty(value) ? '\0' : value[0];
            if (s_FieldParsers.TryGetValue(type, out Func<string, object>? parser))
                return parser(value);
        }
        catch
        {
            return null;
        }

        return null;
    }

    private static Vector2 ParseVector2(string value)
    {
        string[] parts = value.Split(',');
        return new Vector2(float.Parse(parts[0], CultureInfo.InvariantCulture), float.Parse(parts[1], CultureInfo.InvariantCulture));
    }

    private static Vector3 ParseVector3(string value)
    {
        string[] parts = value.Split(',');
        return new Vector3(float.Parse(parts[0], CultureInfo.InvariantCulture), float.Parse(parts[1], CultureInfo.InvariantCulture), float.Parse(parts[2], CultureInfo.InvariantCulture));
    }

    private static Vector4 ParseVector4(string value)
    {
        string[] parts = value.Split(',');
        return new Vector4(float.Parse(parts[0], CultureInfo.InvariantCulture), float.Parse(parts[1], CultureInfo.InvariantCulture), float.Parse(parts[2], CultureInfo.InvariantCulture), float.Parse(parts[3], CultureInfo.InvariantCulture));
    }
}
