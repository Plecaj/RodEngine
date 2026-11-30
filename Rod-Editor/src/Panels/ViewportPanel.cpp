#include "rdpch.h"

#include "ViewportPanel.h"

#include "Rod/Core/InputState.h"
#include "Rod/Core/KeyCodes.h"
#include "Rod/Core/Profiler.h"
#include "Rod/Math/Math.h"
#include "Rod/Scene/Components.h"

#include "imgui.h"
#include <glm/gtc/type_ptr.hpp>

#include "ImGuizmo.h"

namespace Rod {

	void ViewportPanel::OnImGuiRender(const RenderContext& context)
	{
		static constexpr auto profileLocation = ::Rod::Profiling::Location();
		[[maybe_unused]] const ::Rod::Profiling::CpuZone<profileLocation> profileZone;

		ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2{0, 0});
		ImGui::Begin("Viewport", nullptr, ImGuiWindowFlags_NoTitleBar);
		const auto viewportOffset = ImGui::GetCursorPos();
		context.Focused = ImGui::IsWindowFocused();
		context.Hovered = ImGui::IsWindowHovered();

		const auto panelSize = ImGui::GetContentRegionAvail();
		context.PendingSize = {panelSize.x, panelSize.y};
		ImGui::Image(
		    static_cast<ImTextureID>(context.Framebuffer.GetColorAttachmentRendererID()),
		    {context.Size.x, context.Size.y},
		    {0.0f, 1.0f},
		    {1.0f, 0.0f});
		const auto sceneToOpen = AcceptSceneDrop(context.AssetsPath);
		const ImVec2 windowPosition = ImGui::GetWindowPos();
		auto& [min, max] = context.Bounds;
		min = {windowPosition.x + viewportOffset.x, windowPosition.y + viewportOffset.y};
		max = min + context.Size;
		DrawGizmo(context);

		ImGui::End();
		ImGui::PopStyleVar();
		if (!sceneToOpen.empty() && context.OpenScene)
			context.OpenScene(sceneToOpen);
	}

	auto ViewportPanel::AcceptSceneDrop(const std::filesystem::path& assetsPath) -> std::filesystem::path
	{
		static constexpr auto profileLocation = ::Rod::Profiling::Location();
		[[maybe_unused]] const ::Rod::Profiling::CpuZone<profileLocation> profileZone;

		std::filesystem::path sceneToOpen;
		if (ImGui::BeginDragDropTarget())
		{
			if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("CONTENT_BROWSER_SCENE_ITEM"))
				sceneToOpen = assetsPath / static_cast<const char*>(payload->Data);
			ImGui::EndDragDropTarget();
		}
		return sceneToOpen;
	}

	auto ViewportPanel::GetCameraMatrices(const RenderContext& context) -> std::optional<CameraMatrices>
	{
		static constexpr auto profileLocation = ::Rod::Profiling::Location();
		[[maybe_unused]] const ::Rod::Profiling::CpuZone<profileLocation> profileZone;

		if (context.State == SceneState::Edit)
		{
			return CameraMatrices{
			    .View = context.EditorCamera.GetViewMatrix(),
			    .Projection = context.EditorCamera.GetProjection(),
			};
		}
		const auto cameraEntity = context.ActiveScene.FindPrimaryCamera();
		if (!cameraEntity)
			return std::nullopt;
		return CameraMatrices{
		    .View = glm::inverse(cameraEntity.GetComponent<TransformComponent>().GetTransform()),
		    .Projection = cameraEntity.GetComponent<CameraComponent>().Camera.GetProjection(),
		};
	}

	void ViewportPanel::DrawGizmo(const RenderContext& context)
	{
		static constexpr auto profileLocation = ::Rod::Profiling::Location();
		[[maybe_unused]] const ::Rod::Profiling::CpuZone<profileLocation> profileZone;

		Entity selectedEntity = context.SelectedEntity;
		if (!selectedEntity || context.GizmoType == -1)
			return;
		const auto cameraMatrices = GetCameraMatrices(context);
		if (!cameraMatrices)
			return;

		ImGuizmo::SetOrthographic(false);
		ImGuizmo::SetDrawlist();
		const auto& [min, max] = context.Bounds;
		ImGuizmo::SetRect(min.x, min.y, max.x - min.x, max.y - min.y);
		auto& component = selectedEntity.GetComponent<TransformComponent>();
		glm::mat4 transform = component.GetTransform();
		const bool snap = context.WindowInput.IsKeyDown(Key::LeftControl);
		const float snapValue = context.GizmoType == ImGuizmo::OPERATION::ROTATE ? s_RotationSnap : s_TranslationSnap;
		const std::array<float, s_VectorComponentCount> snapValues{snapValue, snapValue, snapValue};
		ImGuizmo::Manipulate(
		    glm::value_ptr(cameraMatrices->View),
		    glm::value_ptr(cameraMatrices->Projection),
		    static_cast<ImGuizmo::OPERATION>(context.GizmoType),
		    ImGuizmo::MODE::LOCAL,
		    glm::value_ptr(transform),
		    nullptr,
		    snap ? snapValues.data() : nullptr);
		if (ImGuizmo::IsUsing())
		{
			glm::vec3 translation, rotation, scale;
			if (Math::DecomposeTransform(transform, translation, rotation, scale))
			{
				component.Translation = translation;
				component.Rotation = rotation;
				component.Scale = scale;
			}
		}
	}
}
