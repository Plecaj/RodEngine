#pragma once

#include <source_location>

#ifdef TRACY_ENABLE
	#include <tracy/Tracy.hpp>
#endif

namespace Rod::Profiling {

#ifdef TRACY_ENABLE
	[[nodiscard]] consteval auto
	Location(const char* name = nullptr, std::source_location source = std::source_location::current())
	    -> tracy::SourceLocationData
	{
		return {
		    .name = name,
		    .function = source.function_name(),
		    .file = source.file_name(),
		    .line = source.line(),
		    .color = 0,
		};
	}
#else
	struct DisabledLocation
	{};

	[[nodiscard]] consteval auto Location(
	    [[maybe_unused]] const char* name = nullptr,
	    [[maybe_unused]] std::source_location source = std::source_location::current()) -> DisabledLocation
	{
		return {};
	}
#endif

	template <const auto& Source>
	class [[nodiscard]] CpuZone
	{
#ifdef TRACY_ENABLE
		// NOLINTNEXTLINE(readability-redundant-parentheses)
		tracy::ScopedZone m_Zone{&Source, TRACY_CALLSTACK};
#endif
	};

	inline void MarkFrame() noexcept
	{
#ifdef TRACY_ENABLE
		tracy::Profiler::SendFrameMark(nullptr);
#endif
	}

}
