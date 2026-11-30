#include "rdpch.h"

#include "SceneCamera.h"

#include "Rod/Core/Profiler.h"

#include <glm/ext/matrix_clip_space.hpp>

namespace Rod {

	SceneCamera::SceneCamera() noexcept
	{
		static constexpr auto profileLocation = ::Rod::Profiling::Location();
		[[maybe_unused]] const ::Rod::Profiling::CpuZone<profileLocation> profileZone;

		RecalculateProjection();
	}

	void SceneCamera::SetViewportSize(uint32_t width, uint32_t height) noexcept
	{
		static constexpr auto profileLocation = ::Rod::Profiling::Location();
		[[maybe_unused]] const ::Rod::Profiling::CpuZone<profileLocation> profileZone;

		if (width == 0 || height == 0)
			return;

		m_AspectRatio = static_cast<float>(width) / static_cast<float>(height);
		RecalculateProjection();
	}

	// NOLINTBEGIN(bugprone-easily-swappable-parameters): Both methods follow GLM's projection argument order.
	void SceneCamera::SetPerspective(float verticalFOV, float nearClip, float farClip) noexcept
	{
		static constexpr auto profileLocation = ::Rod::Profiling::Location();
		[[maybe_unused]] const ::Rod::Profiling::CpuZone<profileLocation> profileZone;

		m_ProjectionType = ProjectionType::Perspective;
		m_PerspectiveFOV = verticalFOV;
		m_PerspectiveNear = nearClip;
		m_PerspectiveFar = farClip;
		RecalculateProjection();
	}

	void SceneCamera::SetOrthographic(float size, float nearClip, float farClip) noexcept
	{
		static constexpr auto profileLocation = ::Rod::Profiling::Location();
		[[maybe_unused]] const ::Rod::Profiling::CpuZone<profileLocation> profileZone;

		m_ProjectionType = ProjectionType::Orthographic;
		m_OrthographicSize = size;
		m_OrthographicNear = nearClip;
		m_OrthographicFar = farClip;
		RecalculateProjection();
	}
	// NOLINTEND(bugprone-easily-swappable-parameters)

	void SceneCamera::RecalculateProjection() noexcept
	{
		static constexpr auto profileLocation = ::Rod::Profiling::Location();
		[[maybe_unused]] const ::Rod::Profiling::CpuZone<profileLocation> profileZone;

		if (m_ProjectionType == ProjectionType::Perspective)
		{
			SetProjection(glm::perspective(m_PerspectiveFOV, m_AspectRatio, m_PerspectiveNear, m_PerspectiveFar));
		}
		else
		{
			const float halfWidth = m_OrthographicSize * m_AspectRatio * 0.5f;
			const float halfHeight = m_OrthographicSize * 0.5f;

			SetProjection(
			    glm::ortho(-halfWidth, halfWidth, -halfHeight, halfHeight, m_OrthographicNear, m_OrthographicFar));
		}
	}

}
