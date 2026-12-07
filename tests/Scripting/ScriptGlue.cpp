#include "rdpch.h"

#include "Rod/Scripting/ScriptGlue.h"

#include "Rod/Core/InputState.h"
#include "Rod/Renderer/RenderDevice.h"
#include "Rod/Scene/Components.h"
#include "Rod/Scene/Entity.h"
#include "Rod/Scene/Scene.h"
#include "Rod/Utils/FunctionPointerCast.h"

#include <catch2/catch_test_macros.hpp>

#include <stdexcept>
#include <string_view>

namespace {
	constexpr int32_t g_CameraComponentType = 3;

	class NativeSceneContext
	{
	public:
		explicit NativeSceneContext(Rod::Scene& scene) { m_Glue.SetScene(&scene); }

		template <typename Function>
		[[nodiscard]] auto GetFunction(std::string_view name)
		{
			const auto call =
			    std::find_if(m_Calls.begin(), m_Calls.end(), [&](const auto& entry) { return name == entry.Name; });
			if (call == m_Calls.end())
				throw std::runtime_error("Missing native call: " + std::string(name));
			return [this, function = Rod::FunctionPointerCast<Function>(call->Function)](auto... args) {
				return function(&m_Glue, args...);
			};
		}

	private:
		const Rod::InputState m_Input;
		const Rod::RenderDevice m_Device;
		Rod::ScriptGlue m_Glue{m_Input, m_Device};
		const std::vector<Rod::NativeCall> m_Calls = Rod::ScriptGlue::GetNativeCalls();
	};
}

TEST_CASE("Native entity creation adds an entity to the scene", "[integration][scripting][interop]")
{
	using CreateEntityFn = uint64_t(RD_CDECL*)(void*, const char*);
	Rod::Scene scene;
	NativeSceneContext context(scene);
	const auto create = context.GetFunction<CreateEntityFn>("Entity.Create");

	const auto id = create("Scripted");

	REQUIRE(scene.FindEntityByUUID(Rod::UUID{id}));
}

TEST_CASE("Native entity renaming updates the entity name", "[integration][scripting][interop]")
{
	using SetNameFn = void(RD_CDECL*)(void*, uint64_t, const char*);
	Rod::Scene scene;
	const auto entity = scene.CreateEntityWithUUID(Rod::UUID{1001}, "Original");
	NativeSceneContext context(scene);
	const auto setName = context.GetFunction<SetNameFn>("Entity.SetName");

	setName(uint64_t{1001}, "Renamed");

	REQUIRE(entity.GetName() == "Renamed");
}

TEST_CASE("Native component addition attaches a camera to the entity", "[integration][scripting][interop]")
{
	using AddComponentFn = void(RD_CDECL*)(void*, uint64_t, int32_t);
	Rod::Scene scene;
	const auto entity = scene.CreateEntityWithUUID(Rod::UUID{1001});
	NativeSceneContext context(scene);
	const auto addComponent = context.GetFunction<AddComponentFn>("Entity.AddComponent");

	addComponent(uint64_t{1001}, g_CameraComponentType);

	REQUIRE(entity.HasComponent<Rod::CameraComponent>());
}

TEST_CASE("Native component lookup reports whether the entity has a camera", "[integration][scripting][interop]")
{
	using HasComponentFn = bool(RD_CDECL*)(void*, uint64_t, int32_t);
	Rod::Scene scene;
	scene.CreateEntityWithUUID(Rod::UUID{1001});
	scene.CreateEntityWithUUID(Rod::UUID{1002}).AddComponent<Rod::CameraComponent>();
	NativeSceneContext context(scene);
	const auto hasComponent = context.GetFunction<HasComponentFn>("Entity.HasComponent");

	REQUIRE_FALSE(hasComponent(uint64_t{1001}, g_CameraComponentType));
	REQUIRE(hasComponent(uint64_t{1002}, g_CameraComponentType));
}

TEST_CASE("Native primary camera query returns the camera flag", "[integration][scripting][interop]")
{
	using GetPrimaryFn = bool(RD_CDECL*)(void*, uint64_t);
	Rod::Scene scene;
	auto& camera = scene.CreateEntityWithUUID(Rod::UUID{1001}).AddComponent<Rod::CameraComponent>();
	NativeSceneContext context(scene);
	const auto getPrimary = context.GetFunction<GetPrimaryFn>("Camera.GetPrimary");
	SECTION("primary")
	{
		camera.Primary = true;
	}
	SECTION("non-primary")
	{
		camera.Primary = false;
	}

	REQUIRE(getPrimary(uint64_t{1001}) == camera.Primary);
}

TEST_CASE("Native camera calls clear the primary flag", "[integration][scripting][interop]")
{
	using SetPrimaryFn = void(RD_CDECL*)(void*, uint64_t, bool);
	Rod::Scene scene;
	auto& camera = scene.CreateEntityWithUUID(Rod::UUID{1001}).AddComponent<Rod::CameraComponent>();
	camera.Primary = true;
	NativeSceneContext context(scene);
	const auto setPrimary = context.GetFunction<SetPrimaryFn>("Camera.SetPrimary");

	setPrimary(uint64_t{1001}, false);

	REQUIRE_FALSE(camera.Primary);
}
