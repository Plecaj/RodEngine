#pragma once

#include <filesystem>
#include <map>

namespace Rod {

	class ScriptHotReloader
	{
	public:
		explicit ScriptHotReloader(std::filesystem::path projectPath);

		[[nodiscard]] auto Build() const -> bool;
		[[nodiscard]] auto BuildIfChanged() -> bool;

	private:
		using SourceTimes = std::map<std::filesystem::path, std::filesystem::file_time_type>;

		[[nodiscard]] auto ReadSources() const -> SourceTimes;

		std::filesystem::path m_ProjectPath;
		SourceTimes m_Sources;
	};

}
