#include "rdpch.h"

#include "ScriptGlue.h"

#include "Rod/Core/InputState.h"
#include "Rod/Core/Profiler.h"
#include "Rod/Renderer/Mesh.h"
#include "Rod/Renderer/RenderDevice.h"
#include "Rod/Scene/Components.h"
#include "Rod/Scene/Entity.h"
#include "Rod/Scene/Scene.h"
#include "Rod/Utils/FunctionPointerCast.h"
#include "ScriptInterop.h"

#include <cstdio>
#include <cstring>
#include <exception>
#include <type_traits>

namespace Rod {

	namespace {

		template <auto Method>
		struct NativeCallback;

		template <typename Result, typename... Args, Result (ScriptGlue::*Method)(Args...)>
		struct NativeCallback<Method>
		{
			static auto RD_CDECL Invoke(void* context, Args... args) noexcept -> Result
			{
				try
				{
					return (static_cast<ScriptGlue*>(context)->*Method)(args...);
				}
				catch (const std::exception& error)
				{
					std::fputs("Script native call failed: ", stderr);
					std::fputs(error.what(), stderr);
					std::fputc('\n', stderr);
				}
				catch (...)
				{
					std::fputs("Script native call failed\n", stderr);
				}
				if constexpr (!std::is_void_v<Result>)
					return {};
			}
		};

		template <auto Method>
		[[nodiscard]] auto MakeNativeCall(const char* name) noexcept -> NativeCall
		{
			return {name, FunctionPointerCast<void*>(NativeCallback<Method>::Invoke)};
		}

		[[nodiscard]] auto AllocateString(const std::string& value) noexcept -> void*
		{
			static constexpr auto profileLocation = ::Rod::Profiling::Location();
			[[maybe_unused]] const ::Rod::Profiling::CpuZone<profileLocation> profileZone;

			auto* buffer = ScriptInterop::Allocate(value.size() + 1);
			if (buffer)
				std::memcpy(buffer, value.c_str(), value.size() + 1);
			return buffer;
		}
	}

	struct ScriptGlue::ScriptVec2
	{
		float X, Y;
	};
	struct ScriptGlue::ScriptVec3
	{
		float X, Y, Z;
	};
	struct ScriptGlue::ScriptVec4
	{
		float X, Y, Z, W;
	};

	// component tags are shared with the managed API as 32 bit integers
	// NOLINTNEXTLINE(performance-enum-size)
	enum class ScriptGlue::ScriptComponentType : int32_t
	{
		ID = 0,
		Tag,
		Transform,
		Camera,
		SpriteRenderer,
		Mesh,
		DirectionalLight,
		Script,
	};

	auto ScriptGlue::GetEntity(uint64_t entityID) const -> Entity
	{
		return m_Scene ? m_Scene->FindEntityByUUID(UUID{entityID}) : Entity{};
	}

	auto ScriptGlue::ToGLM(ScriptVec3 value) -> glm::vec3
	{
		return {value.X, value.Y, value.Z};
	}

	auto ScriptGlue::ToGLM(ScriptVec4 value) -> glm::vec4
	{
		return {value.X, value.Y, value.Z, value.W};
	}

	auto ScriptGlue::ToScript(const glm::vec3& value) noexcept -> ScriptGlue::ScriptVec3
	{
		return {.X = value.x, .Y = value.y, .Z = value.z};
	}

	auto ScriptGlue::ToScript(const glm::vec4& value) noexcept -> ScriptGlue::ScriptVec4
	{
		return {.X = value.x, .Y = value.y, .Z = value.z, .W = value.w};
	}

	// NOLINTNEXTLINE(readability-convert-member-functions-to-static)
	void ScriptGlue::LogMessage(int32_t level, const char* message)
	{
		static constexpr auto profileLocation = ::Rod::Profiling::Location();
		[[maybe_unused]] const ::Rod::Profiling::CpuZone<profileLocation> profileZone;

		switch (level)
		{
			case s_LogLevelTrace:
				Log::Client().trace("{}", message);
				break;
			case s_LogLevelInfo:
				Log::Client().info("{}", message);
				break;
			case s_LogLevelWarning:
				Log::Client().warn("{}", message);
				break;
			case s_LogLevelError:
				Log::Client().error("{}", message);
				break;
			default:
				Log::Core().info("{}", message);
				break;
		}
	}

	auto ScriptGlue::InputIsKeyPressed(int32_t keycode) -> bool
	{
		return m_Input.IsKeyDown(keycode);
	}

	auto ScriptGlue::InputIsMouseButtonPressed(int32_t button) -> bool
	{
		return m_Input.IsMouseDown(button);
	}

	auto ScriptGlue::InputGetMousePosition() -> ScriptGlue::ScriptVec2
	{
		const auto cursor = m_Input.GetCursor();
		return {.X = cursor.x, .Y = cursor.y};
	}

	auto ScriptGlue::EntityCreate(const char* name) -> uint64_t
	{
		static constexpr auto profileLocation = ::Rod::Profiling::Location();
		[[maybe_unused]] const ::Rod::Profiling::CpuZone<profileLocation> profileZone;

		if (!m_Scene)
			return 0;
		const Entity entity = m_Scene->CreateEntity(name ? name : "");
		return static_cast<uint64_t>(entity.GetUUID());
	}

	void ScriptGlue::EntityDestroy(uint64_t entityID)
	{
		static constexpr auto profileLocation = ::Rod::Profiling::Location();
		[[maybe_unused]] const ::Rod::Profiling::CpuZone<profileLocation> profileZone;

		if (!m_Scene)
			return;
		auto& scene = *m_Scene;
		if (const Entity entity = scene.FindEntityByUUID(UUID{entityID}))
			scene.DestroyEntity(entity);
	}

	auto ScriptGlue::EntityFindByName(const char* name) -> uint64_t
	{
		static constexpr auto profileLocation = ::Rod::Profiling::Location();
		[[maybe_unused]] const ::Rod::Profiling::CpuZone<profileLocation> profileZone;

		if (!m_Scene || !name)
			return 0;
		const Entity entity = m_Scene->FindEntityByName(name);
		return entity ? static_cast<uint64_t>(entity.GetUUID()) : 0;
	}

	auto ScriptGlue::EntityGetName(uint64_t entityID) -> void*
	{
		static constexpr auto profileLocation = ::Rod::Profiling::Location();
		[[maybe_unused]] const ::Rod::Profiling::CpuZone<profileLocation> profileZone;

		const Entity entity = GetEntity(entityID);
		return AllocateString(entity ? entity.GetName() : "");
	}

	void ScriptGlue::EntitySetName(uint64_t entityID, const char* name)
	{
		static constexpr auto profileLocation = ::Rod::Profiling::Location();
		[[maybe_unused]] const ::Rod::Profiling::CpuZone<profileLocation> profileZone;

		Entity entity = GetEntity(entityID);
		if (entity && name)
			entity.GetComponent<TagComponent>().Tag = name;
	}

	auto ScriptGlue::EntityHasComponent(uint64_t entityID, int32_t componentType) -> bool
	{
		static constexpr auto profileLocation = ::Rod::Profiling::Location();
		[[maybe_unused]] const ::Rod::Profiling::CpuZone<profileLocation> profileZone;

		const Entity entity = GetEntity(entityID);
		if (!entity)
			return false;

		switch (static_cast<ScriptComponentType>(componentType))
		{
			case ScriptComponentType::ID:
				return entity.HasComponent<IDComponent>();
			case ScriptComponentType::Tag:
				return entity.HasComponent<TagComponent>();
			case ScriptComponentType::Transform:
				return entity.HasComponent<TransformComponent>();
			case ScriptComponentType::Camera:
				return entity.HasComponent<CameraComponent>();
			case ScriptComponentType::SpriteRenderer:
				return entity.HasComponent<SpriteRendererComponent>();
			case ScriptComponentType::Mesh:
				return entity.HasComponent<MeshComponent>();
			case ScriptComponentType::DirectionalLight:
				return entity.HasComponent<DirectionalLightComponent>();
			case ScriptComponentType::Script:
				return entity.HasComponent<ScriptComponent>();
		}
		return false;
	}

	void ScriptGlue::EntityAddComponent(uint64_t entityID, int32_t componentType)
	{
		static constexpr auto profileLocation = ::Rod::Profiling::Location();
		[[maybe_unused]] const ::Rod::Profiling::CpuZone<profileLocation> profileZone;

		Entity entity = GetEntity(entityID);
		if (!entity)
			return;

		switch (static_cast<ScriptComponentType>(componentType))
		{
			case ScriptComponentType::Camera:
				if (!entity.HasComponent<CameraComponent>())
					entity.AddComponent<CameraComponent>();
				break;
			case ScriptComponentType::SpriteRenderer:
				if (!entity.HasComponent<SpriteRendererComponent>())
					entity.AddComponent<SpriteRendererComponent>();
				break;
			case ScriptComponentType::Mesh:
				if (!entity.HasComponent<MeshComponent>())
					entity.AddComponent<MeshComponent>();
				break;
			case ScriptComponentType::DirectionalLight:
				if (!entity.HasComponent<DirectionalLightComponent>())
					entity.AddComponent<DirectionalLightComponent>();
				break;
			case ScriptComponentType::Script:
				if (!entity.HasComponent<ScriptComponent>())
					entity.AddComponent<ScriptComponent>();
				break;
			case ScriptComponentType::ID:
			case ScriptComponentType::Tag:
			case ScriptComponentType::Transform:
			default:
				break;
		}
	}

	void ScriptGlue::EntityRemoveComponent(uint64_t entityID, int32_t componentType)
	{
		static constexpr auto profileLocation = ::Rod::Profiling::Location();
		[[maybe_unused]] const ::Rod::Profiling::CpuZone<profileLocation> profileZone;

		Entity entity = GetEntity(entityID);
		if (!entity)
			return;

		switch (static_cast<ScriptComponentType>(componentType))
		{
			case ScriptComponentType::Camera:
				if (entity.HasComponent<CameraComponent>())
					entity.RemoveComponent<CameraComponent>();
				break;
			case ScriptComponentType::SpriteRenderer:
				if (entity.HasComponent<SpriteRendererComponent>())
					entity.RemoveComponent<SpriteRendererComponent>();
				break;
			case ScriptComponentType::Mesh:
				if (entity.HasComponent<MeshComponent>())
					entity.RemoveComponent<MeshComponent>();
				break;
			case ScriptComponentType::DirectionalLight:
				if (entity.HasComponent<DirectionalLightComponent>())
					entity.RemoveComponent<DirectionalLightComponent>();
				break;
			case ScriptComponentType::Script:
				if (entity.HasComponent<ScriptComponent>())
					entity.RemoveComponent<ScriptComponent>();
				break;
			case ScriptComponentType::ID:
			case ScriptComponentType::Tag:
			case ScriptComponentType::Transform:
			default:
				break;
		}
	}

	auto ScriptGlue::CameraGetPrimary(uint64_t entityID) -> bool
	{
		static constexpr auto profileLocation = ::Rod::Profiling::Location();
		[[maybe_unused]] const ::Rod::Profiling::CpuZone<profileLocation> profileZone;

		Entity entity = GetEntity(entityID);
		return entity && entity.HasComponent<CameraComponent>() ? entity.GetComponent<CameraComponent>().Primary
		                                                        : false;
	}

	void ScriptGlue::CameraSetPrimary(uint64_t entityID, bool value)
	{
		static constexpr auto profileLocation = ::Rod::Profiling::Location();
		[[maybe_unused]] const ::Rod::Profiling::CpuZone<profileLocation> profileZone;

		if (m_Scene)
			m_Scene->SetCameraPrimary(m_Scene->FindEntityByUUID(UUID{entityID}), value);
	}

	auto ScriptGlue::CameraGetFixedAspectRatio(uint64_t entityID) -> bool
	{
		static constexpr auto profileLocation = ::Rod::Profiling::Location();
		[[maybe_unused]] const ::Rod::Profiling::CpuZone<profileLocation> profileZone;

		Entity entity = GetEntity(entityID);
		return entity && entity.HasComponent<CameraComponent>()
		           ? entity.GetComponent<CameraComponent>().FixedAspectRatio
				   : false;
	}

	void ScriptGlue::CameraSetFixedAspectRatio(uint64_t entityID, bool value)
	{
		static constexpr auto profileLocation = ::Rod::Profiling::Location();
		[[maybe_unused]] const ::Rod::Profiling::CpuZone<profileLocation> profileZone;

		Entity entity = GetEntity(entityID);
		if (entity && entity.HasComponent<CameraComponent>())
			entity.GetComponent<CameraComponent>().FixedAspectRatio = value;
	}

	auto ScriptGlue::CameraGetProjectionType(uint64_t entityID) -> int32_t
	{
		static constexpr auto profileLocation = ::Rod::Profiling::Location();
		[[maybe_unused]] const ::Rod::Profiling::CpuZone<profileLocation> profileZone;

		Entity entity = GetEntity(entityID);
		return entity && entity.HasComponent<CameraComponent>()
		           ? static_cast<int32_t>(entity.GetComponent<CameraComponent>().Camera.GetProjectionType())
				   : 0;
	}

	void ScriptGlue::CameraSetProjectionType(uint64_t entityID, int32_t value)
	{
		static constexpr auto profileLocation = ::Rod::Profiling::Location();
		[[maybe_unused]] const ::Rod::Profiling::CpuZone<profileLocation> profileZone;

		Entity entity = GetEntity(entityID);
		if (entity && entity.HasComponent<CameraComponent>())
		{
			entity.GetComponent<CameraComponent>().Camera.SetProjectionType(
			    static_cast<SceneCamera::ProjectionType>(value));
		}
	}

	auto ScriptGlue::CameraGetPerspectiveVerticalFOV(uint64_t entityID) -> float
	{
		static constexpr auto profileLocation = ::Rod::Profiling::Location();
		[[maybe_unused]] const ::Rod::Profiling::CpuZone<profileLocation> profileZone;

		Entity entity = GetEntity(entityID);
		return entity && entity.HasComponent<CameraComponent>()
		           ? entity.GetComponent<CameraComponent>().Camera.GetPerspectiveVerticalFOV()
				   : 0.0f;
	}

	void ScriptGlue::CameraSetPerspectiveVerticalFOV(uint64_t entityID, float value)
	{
		static constexpr auto profileLocation = ::Rod::Profiling::Location();
		[[maybe_unused]] const ::Rod::Profiling::CpuZone<profileLocation> profileZone;

		Entity entity = GetEntity(entityID);
		if (entity && entity.HasComponent<CameraComponent>())
			entity.GetComponent<CameraComponent>().Camera.SetPerspectiveVerticalFOV(value);
	}

	auto ScriptGlue::CameraGetPerspectiveNearClip(uint64_t entityID) -> float
	{
		static constexpr auto profileLocation = ::Rod::Profiling::Location();
		[[maybe_unused]] const ::Rod::Profiling::CpuZone<profileLocation> profileZone;

		Entity entity = GetEntity(entityID);
		return entity && entity.HasComponent<CameraComponent>()
		           ? entity.GetComponent<CameraComponent>().Camera.GetPerspectiveNearClip()
				   : 0.0f;
	}

	void ScriptGlue::CameraSetPerspectiveNearClip(uint64_t entityID, float value)
	{
		static constexpr auto profileLocation = ::Rod::Profiling::Location();
		[[maybe_unused]] const ::Rod::Profiling::CpuZone<profileLocation> profileZone;

		Entity entity = GetEntity(entityID);
		if (entity && entity.HasComponent<CameraComponent>())
			entity.GetComponent<CameraComponent>().Camera.SetPerspectiveNearClip(value);
	}

	auto ScriptGlue::CameraGetPerspectiveFarClip(uint64_t entityID) -> float
	{
		static constexpr auto profileLocation = ::Rod::Profiling::Location();
		[[maybe_unused]] const ::Rod::Profiling::CpuZone<profileLocation> profileZone;

		Entity entity = GetEntity(entityID);
		return entity && entity.HasComponent<CameraComponent>()
		           ? entity.GetComponent<CameraComponent>().Camera.GetPerspectiveFarClip()
				   : 0.0f;
	}

	void ScriptGlue::CameraSetPerspectiveFarClip(uint64_t entityID, float value)
	{
		static constexpr auto profileLocation = ::Rod::Profiling::Location();
		[[maybe_unused]] const ::Rod::Profiling::CpuZone<profileLocation> profileZone;

		Entity entity = GetEntity(entityID);
		if (entity && entity.HasComponent<CameraComponent>())
			entity.GetComponent<CameraComponent>().Camera.SetPerspectiveFarClip(value);
	}

	auto ScriptGlue::CameraGetOrthographicSize(uint64_t entityID) -> float
	{
		static constexpr auto profileLocation = ::Rod::Profiling::Location();
		[[maybe_unused]] const ::Rod::Profiling::CpuZone<profileLocation> profileZone;

		Entity entity = GetEntity(entityID);
		return entity && entity.HasComponent<CameraComponent>()
		           ? entity.GetComponent<CameraComponent>().Camera.GetOrthographicSize()
				   : 0.0f;
	}

	void ScriptGlue::CameraSetOrthographicSize(uint64_t entityID, float value)
	{
		static constexpr auto profileLocation = ::Rod::Profiling::Location();
		[[maybe_unused]] const ::Rod::Profiling::CpuZone<profileLocation> profileZone;

		Entity entity = GetEntity(entityID);
		if (entity && entity.HasComponent<CameraComponent>())
			entity.GetComponent<CameraComponent>().Camera.SetOrthographicSize(value);
	}

	auto ScriptGlue::CameraGetOrthographicNearClip(uint64_t entityID) -> float
	{
		static constexpr auto profileLocation = ::Rod::Profiling::Location();
		[[maybe_unused]] const ::Rod::Profiling::CpuZone<profileLocation> profileZone;

		Entity entity = GetEntity(entityID);
		return entity && entity.HasComponent<CameraComponent>()
		           ? entity.GetComponent<CameraComponent>().Camera.GetOrthographicNearClip()
				   : 0.0f;
	}

	void ScriptGlue::CameraSetOrthographicNearClip(uint64_t entityID, float value)
	{
		static constexpr auto profileLocation = ::Rod::Profiling::Location();
		[[maybe_unused]] const ::Rod::Profiling::CpuZone<profileLocation> profileZone;

		Entity entity = GetEntity(entityID);
		if (entity && entity.HasComponent<CameraComponent>())
			entity.GetComponent<CameraComponent>().Camera.SetOrthographicNearClip(value);
	}

	auto ScriptGlue::CameraGetOrthographicFarClip(uint64_t entityID) -> float
	{
		static constexpr auto profileLocation = ::Rod::Profiling::Location();
		[[maybe_unused]] const ::Rod::Profiling::CpuZone<profileLocation> profileZone;

		Entity entity = GetEntity(entityID);
		return entity && entity.HasComponent<CameraComponent>()
		           ? entity.GetComponent<CameraComponent>().Camera.GetOrthographicFarClip()
				   : 0.0f;
	}

	void ScriptGlue::CameraSetOrthographicFarClip(uint64_t entityID, float value)
	{
		static constexpr auto profileLocation = ::Rod::Profiling::Location();
		[[maybe_unused]] const ::Rod::Profiling::CpuZone<profileLocation> profileZone;

		Entity entity = GetEntity(entityID);
		if (entity && entity.HasComponent<CameraComponent>())
			entity.GetComponent<CameraComponent>().Camera.SetOrthographicFarClip(value);
	}

	auto ScriptGlue::TransformGetTranslation(uint64_t entityID) -> ScriptGlue::ScriptVec3
	{
		static constexpr auto profileLocation = ::Rod::Profiling::Location();
		[[maybe_unused]] const ::Rod::Profiling::CpuZone<profileLocation> profileZone;

		Entity entity = GetEntity(entityID);
		return entity && entity.HasComponent<TransformComponent>()
		           ? ToScript(entity.GetComponent<TransformComponent>().Translation)
				   : ScriptVec3{};
	}

	void ScriptGlue::TransformSetTranslation(uint64_t entityID, ScriptVec3 value)
	{
		static constexpr auto profileLocation = ::Rod::Profiling::Location();
		[[maybe_unused]] const ::Rod::Profiling::CpuZone<profileLocation> profileZone;

		Entity entity = GetEntity(entityID);
		if (entity && entity.HasComponent<TransformComponent>())
			entity.GetComponent<TransformComponent>().Translation = ToGLM(value);
	}

	auto ScriptGlue::TransformGetRotation(uint64_t entityID) -> ScriptGlue::ScriptVec3
	{
		static constexpr auto profileLocation = ::Rod::Profiling::Location();
		[[maybe_unused]] const ::Rod::Profiling::CpuZone<profileLocation> profileZone;

		Entity entity = GetEntity(entityID);
		return entity && entity.HasComponent<TransformComponent>()
		           ? ToScript(entity.GetComponent<TransformComponent>().Rotation)
				   : ScriptVec3{};
	}

	void ScriptGlue::TransformSetRotation(uint64_t entityID, ScriptVec3 value)
	{
		static constexpr auto profileLocation = ::Rod::Profiling::Location();
		[[maybe_unused]] const ::Rod::Profiling::CpuZone<profileLocation> profileZone;

		Entity entity = GetEntity(entityID);
		if (entity && entity.HasComponent<TransformComponent>())
			entity.GetComponent<TransformComponent>().Rotation = ToGLM(value);
	}

	auto ScriptGlue::TransformGetScale(uint64_t entityID) -> ScriptGlue::ScriptVec3
	{
		static constexpr auto profileLocation = ::Rod::Profiling::Location();
		[[maybe_unused]] const ::Rod::Profiling::CpuZone<profileLocation> profileZone;

		Entity entity = GetEntity(entityID);
		return entity && entity.HasComponent<TransformComponent>()
		           ? ToScript(entity.GetComponent<TransformComponent>().Scale)
				   : ScriptVec3{.X = 1.0f, .Y = 1.0f, .Z = 1.0f};
	}

	void ScriptGlue::TransformSetScale(uint64_t entityID, ScriptVec3 value)
	{
		static constexpr auto profileLocation = ::Rod::Profiling::Location();
		[[maybe_unused]] const ::Rod::Profiling::CpuZone<profileLocation> profileZone;

		Entity entity = GetEntity(entityID);
		if (entity && entity.HasComponent<TransformComponent>())
			entity.GetComponent<TransformComponent>().Scale = ToGLM(value);
	}

	auto ScriptGlue::SpriteRendererGetColor(uint64_t entityID) -> ScriptGlue::ScriptVec4
	{
		static constexpr auto profileLocation = ::Rod::Profiling::Location();
		[[maybe_unused]] const ::Rod::Profiling::CpuZone<profileLocation> profileZone;

		Entity entity = GetEntity(entityID);
		return entity && entity.HasComponent<SpriteRendererComponent>()
		           ? ToScript(entity.GetComponent<SpriteRendererComponent>().Color)
				   : ScriptVec4{.X = 1.0f, .Y = 1.0f, .Z = 1.0f, .W = 1.0f};
	}

	void ScriptGlue::SpriteRendererSetColor(uint64_t entityID, ScriptVec4 value)
	{
		static constexpr auto profileLocation = ::Rod::Profiling::Location();
		[[maybe_unused]] const ::Rod::Profiling::CpuZone<profileLocation> profileZone;

		Entity entity = GetEntity(entityID);
		if (entity && entity.HasComponent<SpriteRendererComponent>())
			entity.GetComponent<SpriteRendererComponent>().Color = ToGLM(value);
	}

	auto ScriptGlue::SpriteRendererGetTilingFactor(uint64_t entityID) -> float
	{
		static constexpr auto profileLocation = ::Rod::Profiling::Location();
		[[maybe_unused]] const ::Rod::Profiling::CpuZone<profileLocation> profileZone;

		Entity entity = GetEntity(entityID);
		return entity && entity.HasComponent<SpriteRendererComponent>()
		           ? entity.GetComponent<SpriteRendererComponent>().TilingFactor
				   : 1.0f;
	}

	void ScriptGlue::SpriteRendererSetTilingFactor(uint64_t entityID, float value)
	{
		static constexpr auto profileLocation = ::Rod::Profiling::Location();
		[[maybe_unused]] const ::Rod::Profiling::CpuZone<profileLocation> profileZone;

		Entity entity = GetEntity(entityID);
		if (entity && entity.HasComponent<SpriteRendererComponent>())
			entity.GetComponent<SpriteRendererComponent>().TilingFactor = value;
	}

	auto ScriptGlue::SpriteRendererGetTexturePath(uint64_t entityID) -> void*
	{
		static constexpr auto profileLocation = ::Rod::Profiling::Location();
		[[maybe_unused]] const ::Rod::Profiling::CpuZone<profileLocation> profileZone;

		Entity entity = GetEntity(entityID);
		if (!entity || !entity.HasComponent<SpriteRendererComponent>() ||
		    !entity.GetComponent<SpriteRendererComponent>().Texture)
			return AllocateString("");
		return AllocateString(entity.GetComponent<SpriteRendererComponent>().Texture->GetPath());
	}

	void ScriptGlue::SpriteRendererSetTexturePath(uint64_t entityID, const char* path)
	{
		static constexpr auto profileLocation = ::Rod::Profiling::Location();
		[[maybe_unused]] const ::Rod::Profiling::CpuZone<profileLocation> profileZone;

		Entity entity = GetEntity(entityID);
		if (!entity || !entity.HasComponent<SpriteRendererComponent>())
			return;
		auto& sprite = entity.GetComponent<SpriteRendererComponent>();
		if (!path || *path == '\0')
		{
			sprite.Texture.reset();
			return;
		}

		sprite.Texture = m_Device.LoadTexture2D(path);
	}

	auto ScriptGlue::MeshGetPath(uint64_t entityID) -> void*
	{
		static constexpr auto profileLocation = ::Rod::Profiling::Location();
		[[maybe_unused]] const ::Rod::Profiling::CpuZone<profileLocation> profileZone;

		Entity entity = GetEntity(entityID);
		if (!entity || !entity.HasComponent<MeshComponent>() || !entity.GetComponent<MeshComponent>().Mesh)
			return AllocateString("");
		return AllocateString(entity.GetComponent<MeshComponent>().Mesh->GetPath());
	}

	void ScriptGlue::MeshSetPath(uint64_t entityID, const char* path)
	{
		static constexpr auto profileLocation = ::Rod::Profiling::Location();
		[[maybe_unused]] const ::Rod::Profiling::CpuZone<profileLocation> profileZone;

		Entity entity = GetEntity(entityID);
		if (!entity || !entity.HasComponent<MeshComponent>())
			return;
		auto& mesh = entity.GetComponent<MeshComponent>();
		if (!path || *path == '\0')
		{
			mesh.SetMesh(nullptr);
			return;
		}
		mesh.SetMesh(CreateRef<Mesh>(m_Device, path));
	}

	auto ScriptGlue::MeshGetAlbedo(uint64_t entityID) -> ScriptGlue::ScriptVec4
	{
		static constexpr auto profileLocation = ::Rod::Profiling::Location();
		[[maybe_unused]] const ::Rod::Profiling::CpuZone<profileLocation> profileZone;

		Entity entity = GetEntity(entityID);
		if (!entity || !entity.HasComponent<MeshComponent>() || !entity.GetComponent<MeshComponent>().Mesh)
			return {.X = 1.0f, .Y = 1.0f, .Z = 1.0f, .W = 1.0f};
		return ToScript(entity.GetComponent<MeshComponent>().Material.GetAlbedo());
	}

	void ScriptGlue::MeshSetAlbedo(uint64_t entityID, ScriptVec4 value)
	{
		static constexpr auto profileLocation = ::Rod::Profiling::Location();
		[[maybe_unused]] const ::Rod::Profiling::CpuZone<profileLocation> profileZone;

		Entity entity = GetEntity(entityID);
		if (entity && entity.HasComponent<MeshComponent>() && entity.GetComponent<MeshComponent>().Mesh)
			entity.GetComponent<MeshComponent>().Material.SetAlbedo(ToGLM(value));
	}

	auto ScriptGlue::MeshGetEmissive(uint64_t entityID) -> ScriptGlue::ScriptVec3
	{
		static constexpr auto profileLocation = ::Rod::Profiling::Location();
		[[maybe_unused]] const ::Rod::Profiling::CpuZone<profileLocation> profileZone;

		Entity entity = GetEntity(entityID);
		if (!entity || !entity.HasComponent<MeshComponent>() || !entity.GetComponent<MeshComponent>().Mesh)
			return {};
		return ToScript(entity.GetComponent<MeshComponent>().Material.GetEmissive());
	}

	void ScriptGlue::MeshSetEmissive(uint64_t entityID, ScriptVec3 value)
	{
		static constexpr auto profileLocation = ::Rod::Profiling::Location();
		[[maybe_unused]] const ::Rod::Profiling::CpuZone<profileLocation> profileZone;

		Entity entity = GetEntity(entityID);
		if (entity && entity.HasComponent<MeshComponent>() && entity.GetComponent<MeshComponent>().Mesh)
			entity.GetComponent<MeshComponent>().Material.SetEmissive(ToGLM(value));
	}

	auto ScriptGlue::MeshGetRoughness(uint64_t entityID) -> float
	{
		static constexpr auto profileLocation = ::Rod::Profiling::Location();
		[[maybe_unused]] const ::Rod::Profiling::CpuZone<profileLocation> profileZone;

		Entity entity = GetEntity(entityID);
		return entity && entity.HasComponent<MeshComponent>() && entity.GetComponent<MeshComponent>().Mesh
		           ? entity.GetComponent<MeshComponent>().Material.GetRoughness()
				   : 1.0f;
	}

	void ScriptGlue::MeshSetRoughness(uint64_t entityID, float value)
	{
		static constexpr auto profileLocation = ::Rod::Profiling::Location();
		[[maybe_unused]] const ::Rod::Profiling::CpuZone<profileLocation> profileZone;

		Entity entity = GetEntity(entityID);
		if (entity && entity.HasComponent<MeshComponent>() && entity.GetComponent<MeshComponent>().Mesh)
			entity.GetComponent<MeshComponent>().Material.SetRoughness(value);
	}

	auto ScriptGlue::MeshGetMetallic(uint64_t entityID) -> float
	{
		static constexpr auto profileLocation = ::Rod::Profiling::Location();
		[[maybe_unused]] const ::Rod::Profiling::CpuZone<profileLocation> profileZone;

		Entity entity = GetEntity(entityID);
		return entity && entity.HasComponent<MeshComponent>() && entity.GetComponent<MeshComponent>().Mesh
		           ? entity.GetComponent<MeshComponent>().Material.GetMetallic()
				   : 0.0f;
	}

	void ScriptGlue::MeshSetMetallic(uint64_t entityID, float value)
	{
		static constexpr auto profileLocation = ::Rod::Profiling::Location();
		[[maybe_unused]] const ::Rod::Profiling::CpuZone<profileLocation> profileZone;

		Entity entity = GetEntity(entityID);
		if (entity && entity.HasComponent<MeshComponent>() && entity.GetComponent<MeshComponent>().Mesh)
			entity.GetComponent<MeshComponent>().Material.SetMetallic(value);
	}

	auto ScriptGlue::DirectionalLightGetDirection(uint64_t entityID) -> ScriptGlue::ScriptVec3
	{
		static constexpr auto profileLocation = ::Rod::Profiling::Location();
		[[maybe_unused]] const ::Rod::Profiling::CpuZone<profileLocation> profileZone;

		Entity entity = GetEntity(entityID);
		return entity && entity.HasComponent<DirectionalLightComponent>()
		           ? ToScript(entity.GetComponent<DirectionalLightComponent>().Direction)
				   : ScriptVec3{};
	}

	void ScriptGlue::DirectionalLightSetDirection(uint64_t entityID, ScriptVec3 value)
	{
		static constexpr auto profileLocation = ::Rod::Profiling::Location();
		[[maybe_unused]] const ::Rod::Profiling::CpuZone<profileLocation> profileZone;

		Entity entity = GetEntity(entityID);
		if (entity && entity.HasComponent<DirectionalLightComponent>())
			entity.GetComponent<DirectionalLightComponent>().Direction = glm::normalize(ToGLM(value));
	}

	auto ScriptGlue::DirectionalLightGetColor(uint64_t entityID) -> ScriptGlue::ScriptVec3
	{
		static constexpr auto profileLocation = ::Rod::Profiling::Location();
		[[maybe_unused]] const ::Rod::Profiling::CpuZone<profileLocation> profileZone;

		Entity entity = GetEntity(entityID);
		return entity && entity.HasComponent<DirectionalLightComponent>()
		           ? ToScript(entity.GetComponent<DirectionalLightComponent>().Color)
				   : ScriptVec3{.X = 1.0f, .Y = 1.0f, .Z = 1.0f};
	}

	void ScriptGlue::DirectionalLightSetColor(uint64_t entityID, ScriptVec3 value)
	{
		static constexpr auto profileLocation = ::Rod::Profiling::Location();
		[[maybe_unused]] const ::Rod::Profiling::CpuZone<profileLocation> profileZone;

		Entity entity = GetEntity(entityID);
		if (entity && entity.HasComponent<DirectionalLightComponent>())
			entity.GetComponent<DirectionalLightComponent>().Color = ToGLM(value);
	}

	auto ScriptGlue::DirectionalLightGetIntensity(uint64_t entityID) -> float
	{
		static constexpr auto profileLocation = ::Rod::Profiling::Location();
		[[maybe_unused]] const ::Rod::Profiling::CpuZone<profileLocation> profileZone;

		Entity entity = GetEntity(entityID);
		return entity && entity.HasComponent<DirectionalLightComponent>()
		           ? entity.GetComponent<DirectionalLightComponent>().Intensity
				   : 1.0f;
	}

	void ScriptGlue::DirectionalLightSetIntensity(uint64_t entityID, float value)
	{
		static constexpr auto profileLocation = ::Rod::Profiling::Location();
		[[maybe_unused]] const ::Rod::Profiling::CpuZone<profileLocation> profileZone;

		Entity entity = GetEntity(entityID);
		if (entity && entity.HasComponent<DirectionalLightComponent>())
			entity.GetComponent<DirectionalLightComponent>().Intensity = value;
	}

	auto ScriptGlue::ScriptGetClassName(uint64_t entityID) -> void*
	{
		static constexpr auto profileLocation = ::Rod::Profiling::Location();
		[[maybe_unused]] const ::Rod::Profiling::CpuZone<profileLocation> profileZone;

		Entity entity = GetEntity(entityID);
		if (!entity || !entity.HasComponent<ScriptComponent>())
			return AllocateString("");
		return AllocateString(entity.GetComponent<ScriptComponent>().ClassName);
	}

	void ScriptGlue::ScriptSetClassName(uint64_t entityID, const char* className)
	{
		static constexpr auto profileLocation = ::Rod::Profiling::Location();
		[[maybe_unused]] const ::Rod::Profiling::CpuZone<profileLocation> profileZone;

		Entity entity = GetEntity(entityID);
		if (entity && entity.HasComponent<ScriptComponent>())
			entity.GetComponent<ScriptComponent>().ClassName = className ? className : "";
	}

	auto ScriptGlue::GetNativeCalls() -> std::vector<NativeCall>
	{
		static constexpr auto profileLocation = ::Rod::Profiling::Location();
		[[maybe_unused]] const ::Rod::Profiling::CpuZone<profileLocation> profileZone;

		return {
		    MakeNativeCall<&ScriptGlue::LogMessage>("Log.Message"),
		    MakeNativeCall<&ScriptGlue::InputIsKeyPressed>("Input.IsKeyPressed"),
		    MakeNativeCall<&ScriptGlue::InputIsMouseButtonPressed>("Input.IsMouseButtonPressed"),
		    MakeNativeCall<&ScriptGlue::InputGetMousePosition>("Input.GetMousePosition"),
		    MakeNativeCall<&ScriptGlue::EntityCreate>("Entity.Create"),
		    MakeNativeCall<&ScriptGlue::EntityDestroy>("Entity.Destroy"),
		    MakeNativeCall<&ScriptGlue::EntityFindByName>("Entity.FindByName"),
		    MakeNativeCall<&ScriptGlue::EntityGetName>("Entity.GetName"),
		    MakeNativeCall<&ScriptGlue::EntitySetName>("Entity.SetName"),
		    MakeNativeCall<&ScriptGlue::EntityHasComponent>("Entity.HasComponent"),
		    MakeNativeCall<&ScriptGlue::EntityAddComponent>("Entity.AddComponent"),
		    MakeNativeCall<&ScriptGlue::EntityRemoveComponent>("Entity.RemoveComponent"),
		    MakeNativeCall<&ScriptGlue::CameraGetPrimary>("Camera.GetPrimary"),
		    MakeNativeCall<&ScriptGlue::CameraSetPrimary>("Camera.SetPrimary"),
		    MakeNativeCall<&ScriptGlue::CameraGetFixedAspectRatio>("Camera.GetFixedAspectRatio"),
		    MakeNativeCall<&ScriptGlue::CameraSetFixedAspectRatio>("Camera.SetFixedAspectRatio"),
		    MakeNativeCall<&ScriptGlue::CameraGetProjectionType>("Camera.GetProjectionType"),
		    MakeNativeCall<&ScriptGlue::CameraSetProjectionType>("Camera.SetProjectionType"),
		    MakeNativeCall<&ScriptGlue::CameraGetPerspectiveVerticalFOV>("Camera.GetPerspectiveVerticalFOV"),
		    MakeNativeCall<&ScriptGlue::CameraSetPerspectiveVerticalFOV>("Camera.SetPerspectiveVerticalFOV"),
		    MakeNativeCall<&ScriptGlue::CameraGetPerspectiveNearClip>("Camera.GetPerspectiveNearClip"),
		    MakeNativeCall<&ScriptGlue::CameraSetPerspectiveNearClip>("Camera.SetPerspectiveNearClip"),
		    MakeNativeCall<&ScriptGlue::CameraGetPerspectiveFarClip>("Camera.GetPerspectiveFarClip"),
		    MakeNativeCall<&ScriptGlue::CameraSetPerspectiveFarClip>("Camera.SetPerspectiveFarClip"),
		    MakeNativeCall<&ScriptGlue::CameraGetOrthographicSize>("Camera.GetOrthographicSize"),
		    MakeNativeCall<&ScriptGlue::CameraSetOrthographicSize>("Camera.SetOrthographicSize"),
		    MakeNativeCall<&ScriptGlue::CameraGetOrthographicNearClip>("Camera.GetOrthographicNearClip"),
		    MakeNativeCall<&ScriptGlue::CameraSetOrthographicNearClip>("Camera.SetOrthographicNearClip"),
		    MakeNativeCall<&ScriptGlue::CameraGetOrthographicFarClip>("Camera.GetOrthographicFarClip"),
		    MakeNativeCall<&ScriptGlue::CameraSetOrthographicFarClip>("Camera.SetOrthographicFarClip"),
		    MakeNativeCall<&ScriptGlue::TransformGetTranslation>("Transform.GetTranslation"),
		    MakeNativeCall<&ScriptGlue::TransformSetTranslation>("Transform.SetTranslation"),
		    MakeNativeCall<&ScriptGlue::TransformGetRotation>("Transform.GetRotation"),
		    MakeNativeCall<&ScriptGlue::TransformSetRotation>("Transform.SetRotation"),
		    MakeNativeCall<&ScriptGlue::TransformGetScale>("Transform.GetScale"),
		    MakeNativeCall<&ScriptGlue::TransformSetScale>("Transform.SetScale"),
		    MakeNativeCall<&ScriptGlue::SpriteRendererGetColor>("SpriteRenderer.GetColor"),
		    MakeNativeCall<&ScriptGlue::SpriteRendererSetColor>("SpriteRenderer.SetColor"),
		    MakeNativeCall<&ScriptGlue::SpriteRendererGetTilingFactor>("SpriteRenderer.GetTilingFactor"),
		    MakeNativeCall<&ScriptGlue::SpriteRendererSetTilingFactor>("SpriteRenderer.SetTilingFactor"),
		    MakeNativeCall<&ScriptGlue::SpriteRendererGetTexturePath>("SpriteRenderer.GetTexturePath"),
		    MakeNativeCall<&ScriptGlue::SpriteRendererSetTexturePath>("SpriteRenderer.SetTexturePath"),
		    MakeNativeCall<&ScriptGlue::MeshGetPath>("Mesh.GetPath"),
		    MakeNativeCall<&ScriptGlue::MeshSetPath>("Mesh.SetPath"),
		    MakeNativeCall<&ScriptGlue::MeshGetAlbedo>("Mesh.GetAlbedo"),
		    MakeNativeCall<&ScriptGlue::MeshSetAlbedo>("Mesh.SetAlbedo"),
		    MakeNativeCall<&ScriptGlue::MeshGetEmissive>("Mesh.GetEmissive"),
		    MakeNativeCall<&ScriptGlue::MeshSetEmissive>("Mesh.SetEmissive"),
		    MakeNativeCall<&ScriptGlue::MeshGetRoughness>("Mesh.GetRoughness"),
		    MakeNativeCall<&ScriptGlue::MeshSetRoughness>("Mesh.SetRoughness"),
		    MakeNativeCall<&ScriptGlue::MeshGetMetallic>("Mesh.GetMetallic"),
		    MakeNativeCall<&ScriptGlue::MeshSetMetallic>("Mesh.SetMetallic"),
		    MakeNativeCall<&ScriptGlue::DirectionalLightGetDirection>("DirectionalLight.GetDirection"),
		    MakeNativeCall<&ScriptGlue::DirectionalLightSetDirection>("DirectionalLight.SetDirection"),
		    MakeNativeCall<&ScriptGlue::DirectionalLightGetColor>("DirectionalLight.GetColor"),
		    MakeNativeCall<&ScriptGlue::DirectionalLightSetColor>("DirectionalLight.SetColor"),
		    MakeNativeCall<&ScriptGlue::DirectionalLightGetIntensity>("DirectionalLight.GetIntensity"),
		    MakeNativeCall<&ScriptGlue::DirectionalLightSetIntensity>("DirectionalLight.SetIntensity"),
		    MakeNativeCall<&ScriptGlue::ScriptGetClassName>("Script.GetClassName"),
		    MakeNativeCall<&ScriptGlue::ScriptSetClassName>("Script.SetClassName"),
		};
	}
}
