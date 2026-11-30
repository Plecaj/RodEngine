#include "rdpch.h"

#include "PerformancePanel.h"

#include "Rod/Core/Profiler.h"

// #include "Rod/Renderer/Renderer2D.h"

#include "imgui.h"

namespace Rod {

	void PerformancePanel::OnImGuiRender(float deltaTime)
	{
		static constexpr auto profileLocation = ::Rod::Profiling::Location();
		[[maybe_unused]] const ::Rod::Profiling::CpuZone<profileLocation> profileZone;

		ImGui::Begin("Performance");

		constexpr float millisecondsPerSecond = 1000.0f;
		const float fps = deltaTime > 0.0f ? 1.0f / deltaTime : 0.0f;
		ImGui::TextDisabled("Frame");
		ImGui::Text("FPS: %.1f", fps);
		ImGui::Text("Frame Time: %.3f ms", deltaTime * millisecondsPerSecond);

		// ImGui::Separator();
		// ImGui::TextDisabled("Renderer 2D");
		// ImGui::Text("Draw Calls: %u", stats.DrawCalls);
		// ImGui::Text("Quad Count: %u", stats.QuadCount);

		ImGui::End();
	}

}
