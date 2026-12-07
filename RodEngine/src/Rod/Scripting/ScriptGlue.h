#pragma once

#include "Rod/Core/Core.h"

#include <glm/glm.hpp>

#include <cstdint>
#include <string>
#include <vector>

namespace Rod {
	class Scene;
	class Entity;
	class InputState;
	class RenderDevice;

	struct NativeCall
	{
		const char* Name;
		void* Function;
	};

	class ScriptGlue
	{
	public:
		ScriptGlue(const InputState& input, const RenderDevice& device) noexcept : m_Input(input), m_Device(device) {}
		void SetScene(Scene* scene) noexcept { m_Scene = scene; }
		[[nodiscard]] static auto GetNativeCalls() -> std::vector<NativeCall>;

	private:
		struct ScriptVec2;
		struct ScriptVec3;
		struct ScriptVec4;
		enum class ScriptComponentType : int32_t;
		static constexpr int32_t s_LogLevelTrace = 0;
		static constexpr int32_t s_LogLevelInfo = 1;
		static constexpr int32_t s_LogLevelWarning = 2;
		static constexpr int32_t s_LogLevelError = 3;

		[[nodiscard]] static auto ToGLM(ScriptVec3 value) -> glm::vec3;
		[[nodiscard]] static auto ToGLM(ScriptVec4 value) -> glm::vec4;
		[[nodiscard]] static auto ToScript(const glm::vec3& value) noexcept -> ScriptVec3;
		[[nodiscard]] static auto ToScript(const glm::vec4& value) noexcept -> ScriptVec4;
		void LogMessage(int32_t level, const char* message);
		auto InputIsKeyPressed(int32_t keycode) -> bool;
		auto InputIsMouseButtonPressed(int32_t button) -> bool;
		auto InputGetMousePosition() -> ScriptVec2;
		auto EntityCreate(const char* name) -> uint64_t;
		void EntityDestroy(uint64_t entityID);
		auto EntityFindByName(const char* name) -> uint64_t;
		auto EntityGetName(uint64_t entityID) -> void*;
		void EntitySetName(uint64_t entityID, const char* name);
		auto EntityHasComponent(uint64_t entityID, int32_t componentType) -> bool;
		void EntityAddComponent(uint64_t entityID, int32_t componentType);
		void EntityRemoveComponent(uint64_t entityID, int32_t componentType);
		auto CameraGetPrimary(uint64_t entityID) -> bool;
		void CameraSetPrimary(uint64_t entityID, bool value);
		auto CameraGetFixedAspectRatio(uint64_t entityID) -> bool;
		void CameraSetFixedAspectRatio(uint64_t entityID, bool value);
		auto CameraGetProjectionType(uint64_t entityID) -> int32_t;
		void CameraSetProjectionType(uint64_t entityID, int32_t value);
		auto CameraGetPerspectiveVerticalFOV(uint64_t entityID) -> float;
		void CameraSetPerspectiveVerticalFOV(uint64_t entityID, float value);
		auto CameraGetPerspectiveNearClip(uint64_t entityID) -> float;
		void CameraSetPerspectiveNearClip(uint64_t entityID, float value);
		auto CameraGetPerspectiveFarClip(uint64_t entityID) -> float;
		void CameraSetPerspectiveFarClip(uint64_t entityID, float value);
		auto CameraGetOrthographicSize(uint64_t entityID) -> float;
		void CameraSetOrthographicSize(uint64_t entityID, float value);
		auto CameraGetOrthographicNearClip(uint64_t entityID) -> float;
		void CameraSetOrthographicNearClip(uint64_t entityID, float value);
		auto CameraGetOrthographicFarClip(uint64_t entityID) -> float;
		void CameraSetOrthographicFarClip(uint64_t entityID, float value);
		auto TransformGetTranslation(uint64_t entityID) -> ScriptVec3;
		void TransformSetTranslation(uint64_t entityID, ScriptVec3 value);
		auto TransformGetRotation(uint64_t entityID) -> ScriptVec3;
		void TransformSetRotation(uint64_t entityID, ScriptVec3 value);
		auto TransformGetScale(uint64_t entityID) -> ScriptVec3;
		void TransformSetScale(uint64_t entityID, ScriptVec3 value);
		auto SpriteRendererGetColor(uint64_t entityID) -> ScriptVec4;
		void SpriteRendererSetColor(uint64_t entityID, ScriptVec4 value);
		auto SpriteRendererGetTilingFactor(uint64_t entityID) -> float;
		void SpriteRendererSetTilingFactor(uint64_t entityID, float value);
		auto SpriteRendererGetTexturePath(uint64_t entityID) -> void*;
		void SpriteRendererSetTexturePath(uint64_t entityID, const char* path);
		auto MeshGetPath(uint64_t entityID) -> void*;
		void MeshSetPath(uint64_t entityID, const char* path);
		auto MeshGetAlbedo(uint64_t entityID) -> ScriptVec4;
		void MeshSetAlbedo(uint64_t entityID, ScriptVec4 value);
		auto MeshGetEmissive(uint64_t entityID) -> ScriptVec3;
		void MeshSetEmissive(uint64_t entityID, ScriptVec3 value);
		auto MeshGetRoughness(uint64_t entityID) -> float;
		void MeshSetRoughness(uint64_t entityID, float value);
		auto MeshGetMetallic(uint64_t entityID) -> float;
		void MeshSetMetallic(uint64_t entityID, float value);
		auto DirectionalLightGetDirection(uint64_t entityID) -> ScriptVec3;
		void DirectionalLightSetDirection(uint64_t entityID, ScriptVec3 value);
		auto DirectionalLightGetColor(uint64_t entityID) -> ScriptVec3;
		void DirectionalLightSetColor(uint64_t entityID, ScriptVec3 value);
		auto DirectionalLightGetIntensity(uint64_t entityID) -> float;
		void DirectionalLightSetIntensity(uint64_t entityID, float value);
		auto ScriptGetClassName(uint64_t entityID) -> void*;
		void ScriptSetClassName(uint64_t entityID, const char* className);

		[[nodiscard]] auto GetEntity(uint64_t entityID) const -> Entity;

		const InputState& m_Input;
		const RenderDevice& m_Device;
		Scene* m_Scene = nullptr;
	};
}
