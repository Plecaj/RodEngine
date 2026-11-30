#include "rdpch.h"

#include "SharedLibrary.h"

#include "Rod/Core/Profiler.h"

#include <utility>

namespace Rod {

	SharedLibrary::~SharedLibrary()
	{
		static constexpr auto profileLocation = ::Rod::Profiling::Location();
		[[maybe_unused]] const ::Rod::Profiling::CpuZone<profileLocation> profileZone;

		Close();
	}

	SharedLibrary::SharedLibrary(SharedLibrary&& other) noexcept : m_Handle(std::exchange(other.m_Handle, nullptr))
	{}

	auto SharedLibrary::operator=(SharedLibrary&& other) noexcept -> SharedLibrary&
	{
		static constexpr auto profileLocation = ::Rod::Profiling::Location();
		[[maybe_unused]] const ::Rod::Profiling::CpuZone<profileLocation> profileZone;

		if (this != &other)
		{
			Close();
			m_Handle = std::exchange(other.m_Handle, nullptr);
		}
		return *this;
	}

}
