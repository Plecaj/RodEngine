#include "rdpch.h"

#include "ScriptAssembly.h"

#include "Rod/Core/Profiler.h"
#include "Rod/Scripting/ScriptClass.h"
#include "Rod/Scripting/ScriptField.h"

#include <json.hpp>
#include <stdexcept>

namespace Rod {

	namespace {

		[[nodiscard]] auto ScriptFieldTypeFromString(const std::string& type) -> ScriptFieldType
		{
			static constexpr auto profileLocation = ::Rod::Profiling::Location();
			[[maybe_unused]] const ::Rod::Profiling::CpuZone<profileLocation> profileZone;

			static const std::unordered_map<std::string, ScriptFieldType> fieldTypes = {
			    {"Single", ScriptFieldType::Float},
			    {"Double", ScriptFieldType::Double},
			    {"Boolean", ScriptFieldType::Bool},
			    {"Char", ScriptFieldType::Char},
			    {"Byte", ScriptFieldType::Byte},
			    {"Int16", ScriptFieldType::Short},
			    {"Int32", ScriptFieldType::Int},
			    {"Int64", ScriptFieldType::Long},
			    {"SByte", ScriptFieldType::UByte},
			    {"UInt16", ScriptFieldType::UShort},
			    {"UInt32", ScriptFieldType::UInt},
			    {"UInt64", ScriptFieldType::ULong},
			    {"Vector2", ScriptFieldType::Vector2},
			    {"Vector3", ScriptFieldType::Vector3},
			    {"Vector4", ScriptFieldType::Vector4},
			    {"Entity", ScriptFieldType::Entity},
			    {"String", ScriptFieldType::String},
			};

			const auto fieldType = fieldTypes.find(type);
			return fieldType != fieldTypes.end() ? fieldType->second : ScriptFieldType::None;
		}
	}

	ScriptAssembly::ScriptAssembly(const std::filesystem::path& assemblyPath, const std::string& metadataJson)
	    : m_AssemblyPath(assemblyPath)
	{
		static constexpr auto profileLocation = ::Rod::Profiling::Location();
		[[maybe_unused]] const ::Rod::Profiling::CpuZone<profileLocation> profileZone;

		try
		{
			const auto metadata = nlohmann::json::parse(metadataJson);
			if (metadata.contains("error"))
			{
				throw std::runtime_error(
				    "Assembly load failed '" + assemblyPath.string() + "': " + metadata.at("error").get<std::string>());
			}
			if (!metadata.is_object() || !metadata.contains("classes") || !metadata.at("classes").is_array())
				throw std::runtime_error("Assembly metadata invalid '" + assemblyPath.string() + "': classes required");
			for (const auto& classJson : metadata.at("classes"))
			{
				const auto fullName = classJson.at("fullName").get<std::string>();
				if (fullName.empty() || !classJson.at("fields").is_array())
				{
					throw std::runtime_error(
					    "Assembly metadata invalid '" + assemblyPath.string() + "': class/fields required");
				}
				const auto namespaceName = classJson.at("namespace").get<std::string>();
				const auto className = classJson.at("name").get<std::string>();

				ScriptClass scriptClass(fullName, namespaceName, className);

				for (const auto& fieldJson : classJson.at("fields"))
				{
					ScriptField field;
					field.Name = fieldJson.at("name").get<std::string>();
					field.TypeName = fieldJson.at("type").get<std::string>();
					field.Type = ScriptFieldTypeFromString(field.TypeName);

					if (field.Type == ScriptFieldType::None)
						continue;

					scriptClass.GetFields()[field.Name] = {
					    .Field = field,
					    .Value = fieldJson.at("defaultValue").get<std::string>(),
					};
				}

				m_Classes[fullName] = std::move(scriptClass);
			}
		}
		catch (const nlohmann::json::exception& exception)
		{
			throw std::runtime_error("Assembly metadata invalid '" + assemblyPath.string() + "': " + exception.what());
		}
	}

	auto ScriptAssembly::HasClass(const std::string& className) const -> bool
	{
		static constexpr auto profileLocation = ::Rod::Profiling::Location();
		[[maybe_unused]] const ::Rod::Profiling::CpuZone<profileLocation> profileZone;

		return m_Classes.contains(className);
	}

	auto ScriptAssembly::GetClass(const std::string& className) -> std::optional<ScriptClass&>
	{
		static constexpr auto profileLocation = ::Rod::Profiling::Location();
		[[maybe_unused]] const ::Rod::Profiling::CpuZone<profileLocation> profileZone;

		const auto scriptClass = m_Classes.find(className);
		if (scriptClass == m_Classes.end())
			return std::nullopt;
		return scriptClass->second;
	}
}
