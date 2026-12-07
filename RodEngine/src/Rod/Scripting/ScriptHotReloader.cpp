#include "rdpch.h"

#include "ScriptHotReloader.h"

#include "Rod/Core/Log.h"
#include "Rod/Core/Profiler.h"
#include "ScriptBuilder.h"

namespace Rod {

	ScriptHotReloader::ScriptHotReloader(std::filesystem::path projectPath)
	    : m_ProjectPath(std::move(projectPath)), m_Sources(ReadSources())
	{}

	auto ScriptHotReloader::ReadSources() const -> SourceTimes
	{
		SourceTimes result;
		if (std::filesystem::is_regular_file(m_ProjectPath))
			result.emplace(m_ProjectPath, std::filesystem::last_write_time(m_ProjectPath));

		const auto sourceDirectory = m_ProjectPath.parent_path() / "Source";
		if (std::filesystem::is_directory(sourceDirectory))
		{
			for (const auto& entry : std::filesystem::recursive_directory_iterator(sourceDirectory))
			{
				if (entry.path().extension() == ".cs" && entry.is_regular_file())
					result.emplace(entry.path(), entry.last_write_time());
			}
		}
		return result;
	}

	auto ScriptHotReloader::Build() const -> bool
	{
		static constexpr auto location = Profiling::Location();
		[[maybe_unused]] const Profiling::CpuZone<location> zone;

		const auto result = ScriptBuilder::BuildProject(m_ProjectPath);
		if (result.Success)
		{
			Log::Core().trace("Script build succeeded:\n{}", result.Output);
		}
		else
		{
			Log::Core().error("Script build failed:\n{}", result.Output);
		}
		return result.Success;
	}

	auto ScriptHotReloader::BuildIfChanged() -> bool
	{
		auto sources = ReadSources();
		if (sources == m_Sources)
			return false;
		m_Sources = std::move(sources);
		return Build();
	}

}
