#include "rdpch.h"

#include "Rod/Core/Profiler.h"
#include "Rod/Utils/PlatformUtils.h"
#include "Rod/Utils/Process.h"

#include <algorithm>
#include <filesystem>

namespace Rod {

	auto Platform::GetExecutablePath() -> std::filesystem::path
	{
		static constexpr auto profileLocation = ::Rod::Profiling::Location();
		[[maybe_unused]] const ::Rod::Profiling::CpuZone<profileLocation> profileZone;

		return std::filesystem::read_symlink("/proc/self/exe");
	}

	namespace {
		auto
		ShowFileDialog(const char* filter, bool save, const std::string& initialDirectory = {}, bool directory = false)
		    -> std::string
		{
			static constexpr auto profileLocation = ::Rod::Profiling::Location();
			[[maybe_unused]] const ::Rod::Profiling::CpuZone<profileLocation> profileZone;

			std::vector<std::string> arguments = {"zenity", "--file-selection"};
			if (directory)
				arguments.emplace_back("--directory");
			if (!initialDirectory.empty())
				arguments.push_back("--filename=" + (std::filesystem::path(initialDirectory) / "").string());
			if (save)
			{
				arguments.emplace_back("--save");
				arguments.emplace_back("--confirm-overwrite");
			}

			if (filter && *filter)
			{
				const std::string description = filter;
				// Win32 stores the pattern after null terminator for some kind of reason.
				// NOLINTNEXTLINE(cppcoreguidelines-pro-bounds-pointer-arithmetic)
				const char* patterns = filter + description.size() + 1;
				if (*patterns)
				{
					std::string pattern = patterns;
					std::ranges::replace(pattern, ';', ' ');
					arguments.push_back("--file-filter=" + description + " | " + pattern);
				}
			}

			auto result = Process::Run(arguments, false);
			if (result.ExitCode != 0)
			{
				if (result.ExitCode != 1)
					Log::Core().error("File dialog failed. Install zenity: {}", result.Output);
				return {};
			}

			if (!result.Output.empty() && result.Output.back() == '\n')
				result.Output.pop_back();
			return result.Output;
		}
	}

	// NOLINTBEGIN(readability-convert-member-functions-to-static)
	auto FileDialogs::OpenFile(const char* filter, const std::string& initialDirectory) const -> std::string
	{
		static constexpr auto profileLocation = ::Rod::Profiling::Location();
		[[maybe_unused]] const ::Rod::Profiling::CpuZone<profileLocation> profileZone;

		return ShowFileDialog(filter, false, initialDirectory);
	}

	auto FileDialogs::SelectFolder(const std::string& initialDirectory) const -> std::string
	{
		static constexpr auto profileLocation = ::Rod::Profiling::Location();
		[[maybe_unused]] const ::Rod::Profiling::CpuZone<profileLocation> profileZone;

		return ShowFileDialog(nullptr, false, initialDirectory, true);
	}

	auto FileDialogs::SaveFile(const char* filter) const -> std::string
	{
		static constexpr auto profileLocation = ::Rod::Profiling::Location();
		[[maybe_unused]] const ::Rod::Profiling::CpuZone<profileLocation> profileZone;

		return ShowFileDialog(filter, true);
	}
	// NOLINTEND(readability-convert-member-functions-to-static)

}
