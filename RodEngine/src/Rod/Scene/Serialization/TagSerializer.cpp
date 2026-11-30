#include "rdpch.h"

#include "ComponentSerializers.h"
#include "Rod/Core/Profiler.h"
#include "Rod/Scene/Components.h"

#include <yaml-cpp/yaml.h> // IWYU pragma: keep

namespace Rod::SceneSerialization {

	void TagSerializer::Write(YAML::Emitter& out, const TagComponent& tag)
	{
		static constexpr auto profileLocation = ::Rod::Profiling::Location();
		[[maybe_unused]] const ::Rod::Profiling::CpuZone<profileLocation> profileZone;

		out << YAML::BeginMap;
		out << YAML::Key << "Tag" << YAML::Value << tag.Tag;
		out << YAML::EndMap;
	}

	void TagSerializer::Read(const YAML::Node& node, TagComponent& tag)
	{
		static constexpr auto profileLocation = ::Rod::Profiling::Location();
		[[maybe_unused]] const ::Rod::Profiling::CpuZone<profileLocation> profileZone;

		tag.Tag = node["Tag"].as<std::string>();
	}
}
