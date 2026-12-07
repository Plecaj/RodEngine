#include "rdpch.h"

#include "Rod/Scene/Scene.h"

#include "Rod/Scene/Components.h"
#include "Rod/Scene/Entity.h"

#include <catch2/catch_test_macros.hpp>

#include <stdexcept>

TEST_CASE("Scene creates entities with default components", "[unit][scene]")
{
	Rod::Scene scene;
	auto entity = scene.CreateEntity();

	REQUIRE(entity);
	REQUIRE(entity.HasComponent<Rod::IDComponent>());
	REQUIRE(entity.HasComponent<Rod::TagComponent>());
	REQUIRE(entity.HasComponent<Rod::TransformComponent>());
}

TEST_CASE("Unnamed entities receive a default name", "[unit][scene]")
{
	Rod::Scene scene;
	const auto entity = scene.CreateEntity();

	REQUIRE(entity.GetName() == "Entity");
}

TEST_CASE("New entities have an identity transform", "[unit][scene]")
{
	Rod::Scene scene;
	const auto entity = scene.CreateEntity();

	const auto& transform = entity.GetComponent<Rod::TransformComponent>();
	REQUIRE(transform.Translation == glm::vec3(0.0f));
	REQUIRE(transform.Rotation == glm::vec3(0.0f));
	REQUIRE(transform.Scale == glm::vec3(1.0f));
}

TEST_CASE("Scene creates an entity with the requested UUID", "[unit][scene]")
{
	Rod::Scene scene;
	const auto entity = scene.CreateEntityWithUUID(Rod::UUID{1001});

	REQUIRE(entity.GetUUID() == Rod::UUID{1001});
}

TEST_CASE("Scene finds entities by UUID", "[unit][scene]")
{
	Rod::Scene scene;
	const auto player = scene.CreateEntityWithUUID(Rod::UUID{1001});
	scene.CreateEntityWithUUID(Rod::UUID{1002});

	REQUIRE(scene.FindEntityByUUID(Rod::UUID{1001}) == player);
	REQUIRE_FALSE(scene.FindEntityByUUID(Rod::UUID{9999}));
}

TEST_CASE("Scene finds entities by name", "[unit][scene]")
{
	Rod::Scene scene;
	const auto player = scene.CreateEntity("Player");
	scene.CreateEntity("Enemy");

	REQUIRE(scene.FindEntityByName("Player") == player);
	REQUIRE_FALSE(scene.FindEntityByName("Missing"));
}

TEST_CASE("Scene rejects duplicate entity UUIDs", "[unit][scene]")
{
	Rod::Scene scene;
	scene.CreateEntityWithUUID(Rod::UUID{1001});

	REQUIRE_THROWS_AS(scene.CreateEntityWithUUID(Rod::UUID{1001}), std::invalid_argument);
}

TEST_CASE("Scene ignores destruction requests for foreign entities", "[unit][scene]")
{
	Rod::Scene scene;
	const auto local = scene.CreateEntity();
	Rod::Scene other;
	const auto foreign = other.CreateEntity();

	scene.DestroyEntity(foreign);

	REQUIRE(local);
	REQUIRE(foreign);
}

TEST_CASE("Entity lookup returns the attached optional component", "[unit][scene]")
{
	Rod::Scene scene;
	auto entity = scene.CreateEntity();
	auto& mesh = entity.AddComponent<Rod::MeshComponent>();

	REQUIRE(entity.TryGetComponent<Rod::MeshComponent>() == &mesh);
}

TEST_CASE("Entity lookup returns null for an absent optional component", "[unit][scene]")
{
	Rod::Scene scene;
	auto entity = scene.CreateEntity();

	REQUIRE_FALSE(entity.TryGetComponent<Rod::MeshComponent>());
}

TEST_CASE("Entity removal makes an optional component unavailable", "[unit][scene]")
{
	Rod::Scene scene;
	auto entity = scene.CreateEntity();
	entity.AddComponent<Rod::MeshComponent>();

	entity.RemoveComponent<Rod::MeshComponent>();

	REQUIRE_FALSE(entity.TryGetComponent<Rod::MeshComponent>());
}

TEST_CASE("Component lookup returns null for a destroyed entity", "[unit][scene]")
{
	Rod::Scene scene;
	auto entity = scene.CreateEntity();

	scene.DestroyEntity(entity);

	REQUIRE_FALSE(entity.TryGetComponent<Rod::TransformComponent>());
}

namespace {
	auto CreateSceneForComparison() -> Rod::Scene
	{
		Rod::Scene original;
		original.ResizeViewport(800, 400);
		auto entity = original.CreateEntityWithUUID(Rod::UUID{1001}, "Player");
		entity.AddComponent<Rod::SpriteRendererComponent>();
		entity.AddComponent<Rod::MeshComponent>();
		entity.AddComponent<Rod::DirectionalLightComponent>();
		entity.AddComponent<Rod::CameraComponent>();
		auto& script = entity.AddComponent<Rod::ScriptComponent>("Game.Player");
		script.Fields["Speed"] = {
		    .Field = {.Name = "Speed", .TypeName = "System.Single", .Type = Rod::ScriptFieldType::Float},
		    .Value = "3.0",
		};
		return original;
	}
}

TEST_CASE("A populated scene copy compares equal to its source", "[unit][scene]")
{
	const auto original = CreateSceneForComparison();
	// NOLINTNEXTLINE(performance-unnecessary-copy-initialization)
	const Rod::Scene copy(original);

	REQUIRE(original == copy);
	REQUIRE(copy == original);
}

TEST_CASE("Scenes with different component data compare unequal", "[unit][scene]")
{
	const auto original = CreateSceneForComparison();
	auto other = CreateSceneForComparison();
	auto entity = other.FindEntityByUUID(Rod::UUID{1001});
	SECTION("tag")
	{
		entity.GetComponent<Rod::TagComponent>().Tag = "Changed";
	}
	SECTION("transform")
	{
		entity.GetComponent<Rod::TransformComponent>().Translation.x = 1.0f;
	}
	SECTION("sprite")
	{
		entity.GetComponent<Rod::SpriteRendererComponent>().TilingFactor = 2.0f;
	}
	SECTION("mesh material")
	{
		entity.GetComponent<Rod::MeshComponent>().Material.SetMetallic(0.75f);
	}
	SECTION("light")
	{
		entity.GetComponent<Rod::DirectionalLightComponent>().Intensity = 2.0f;
	}
	SECTION("camera")
	{
		entity.GetComponent<Rod::CameraComponent>().Primary = false;
	}
	SECTION("script field")
	{
		entity.GetComponent<Rod::ScriptComponent>().Fields.at("Speed").Value = "4.0";
	}
	REQUIRE_FALSE(original == other);
	REQUIRE_FALSE(other == original);
}

TEST_CASE("Scenes with different component sets compare unequal", "[unit][scene]")
{
	Rod::Scene original;
	original.CreateEntityWithUUID(Rod::UUID{1001}).AddComponent<Rod::MeshComponent>();
	Rod::Scene other;
	other.CreateEntityWithUUID(Rod::UUID{1001});

	REQUIRE_FALSE(original == other);
	REQUIRE_FALSE(other == original);
}

TEST_CASE("Scenes with different viewport sizes compare unequal", "[unit][scene]")
{
	Rod::Scene original;
	original.ResizeViewport(800, 400);
	Rod::Scene other;
	other.ResizeViewport(400, 400);

	REQUIRE_FALSE(original == other);
	REQUIRE_FALSE(other == original);
}

TEST_CASE("Scene destroys only the requested entity", "[unit][scene]")
{
	Rod::Scene scene;
	const auto player = scene.CreateEntityWithUUID(Rod::UUID{1001}, "Player");
	auto enemy = scene.CreateEntityWithUUID(Rod::UUID{1002}, "Enemy");

	scene.DestroyEntity(player);

	REQUIRE(!player);
	REQUIRE(!scene.FindEntityByUUID(Rod::UUID{1001}));
	REQUIRE(!scene.FindEntityByName("Player"));
	REQUIRE(scene.FindEntityByUUID(Rod::UUID{1002}) == enemy);
}

TEST_CASE("Scene finds no primary camera without a marked camera", "[unit][scene][camera]")
{
	Rod::Scene scene;
	SECTION("no cameras")
	{}
	SECTION("only a non-primary camera")
	{
		scene.CreateEntity().AddComponent<Rod::CameraComponent>().Primary = false;
	}

	REQUIRE_FALSE(scene.FindPrimaryCamera());
}

TEST_CASE("Scene finds the camera marked as primary", "[unit][scene][camera]")
{
	Rod::Scene scene;
	scene.CreateEntity().AddComponent<Rod::CameraComponent>().Primary = false;
	auto camera = scene.CreateEntity();
	camera.AddComponent<Rod::CameraComponent>().Primary = true;

	REQUIRE(scene.FindPrimaryCamera() == camera);
}

TEST_CASE("Adding a camera makes it primary when no primary exists", "[unit][scene][camera]")
{
	Rod::Scene scene;
	scene.CreateEntity().AddComponent<Rod::CameraComponent>().Primary = false;
	auto camera = scene.CreateEntity();

	camera.AddComponent<Rod::CameraComponent>();

	REQUIRE(scene.FindPrimaryCamera() == camera);
}

TEST_CASE("Adding a camera preserves an existing primary camera", "[unit][scene][camera]")
{
	Rod::Scene scene;
	scene.CreateEntity().AddComponent<Rod::CameraComponent>().Primary = true;

	const auto& spare = scene.CreateEntity().AddComponent<Rod::CameraComponent>();

	REQUIRE_FALSE(spare.Primary);
}

TEST_CASE("Setting a primary camera clears the previous primary flag", "[unit][scene][camera]")
{
	Rod::Scene scene;
	auto camera = scene.CreateEntity();
	camera.AddComponent<Rod::CameraComponent>().Primary = true;
	auto spare = scene.CreateEntity();
	spare.AddComponent<Rod::CameraComponent>().Primary = false;

	scene.SetCameraPrimary(spare, true);

	REQUIRE(spare.GetComponent<Rod::CameraComponent>().Primary);
	REQUIRE_FALSE(camera.GetComponent<Rod::CameraComponent>().Primary);
}

TEST_CASE("Destroying the primary camera leaves no primary camera", "[unit][scene][camera]")
{
	Rod::Scene scene;
	auto camera = scene.CreateEntity();
	camera.AddComponent<Rod::CameraComponent>().Primary = true;

	scene.DestroyEntity(camera);

	REQUIRE_FALSE(scene.FindPrimaryCamera());
}

namespace {
	class SceneCopyFixture
	{
	public:
		SceneCopyFixture() = default;
		~SceneCopyFixture() = default;
		SceneCopyFixture(const SceneCopyFixture&) = delete;
		auto operator=(const SceneCopyFixture&) -> SceneCopyFixture& = delete;
		SceneCopyFixture(SceneCopyFixture&&) = delete;
		auto operator=(SceneCopyFixture&&) -> SceneCopyFixture& = delete;

		static constexpr glm::vec3 s_Translation{1.0f, 2.0f, 3.0f};
		Rod::Scene Source = CreateSource();
		Rod::Scene Copy{Source};
		Rod::Entity Player = Source.FindEntityByUUID(Rod::UUID{1001});
		Rod::Entity CopiedPlayer = Copy.FindEntityByUUID(Rod::UUID{1001});

	private:
		static auto CreateSource() -> Rod::Scene
		{
			Rod::Scene scene;
			auto player = scene.CreateEntityWithUUID(Rod::UUID{1001}, "Player");
			player.GetComponent<Rod::TransformComponent>().Translation = s_Translation;
			player.AddComponent<Rod::SpriteRendererComponent>().TilingFactor = 2.0f;
			return scene;
		}
	};
}

TEST_CASE("Scene copy preserves entity identity and components", "[unit][scene]")
{
	SceneCopyFixture fixture;
	REQUIRE(fixture.CopiedPlayer);
	REQUIRE(fixture.CopiedPlayer.GetName() == "Player");
	REQUIRE(
	    fixture.CopiedPlayer.GetComponent<Rod::TransformComponent>().Translation == SceneCopyFixture::s_Translation);
	REQUIRE(fixture.CopiedPlayer.GetComponent<Rod::SpriteRendererComponent>().TilingFactor == 2.0f);
}

TEST_CASE("Scene copies own independent component data", "[unit][scene]")
{
	SceneCopyFixture fixture;
	fixture.CopiedPlayer.GetComponent<Rod::TransformComponent>().Translation.x = 10.0f;
	fixture.CopiedPlayer.GetComponent<Rod::SpriteRendererComponent>().TilingFactor = 5.0f;
	REQUIRE(fixture.Player.GetComponent<Rod::TransformComponent>().Translation.x == SceneCopyFixture::s_Translation.x);
	REQUIRE(fixture.Player.GetComponent<Rod::SpriteRendererComponent>().TilingFactor == 2.0f);
}

TEST_CASE("Destroying a copied entity preserves the original", "[unit][scene]")
{
	SceneCopyFixture fixture;
	fixture.Copy.DestroyEntity(fixture.CopiedPlayer);
	REQUIRE(fixture.Source.FindEntityByUUID(Rod::UUID{1001}) == fixture.Player);
}

TEST_CASE("Copy assignment replaces the destination scene's entities", "[unit][scene]")
{
	Rod::Scene source;
	source.CreateEntityWithUUID(Rod::UUID{1001}, "Player");
	Rod::Scene destination;
	destination.CreateEntity("Old");

	destination = source;

	REQUIRE(destination.FindEntityByUUID(Rod::UUID{1001}));
	REQUIRE_FALSE(destination.FindEntityByName("Old"));
}

TEST_CASE("Copy assignment leaves source components independent", "[unit][scene]")
{
	Rod::Scene source;
	auto player = source.CreateEntityWithUUID(Rod::UUID{1001});
	player.AddComponent<Rod::SpriteRendererComponent>().TilingFactor = 1.0f;
	Rod::Scene destination;
	destination = source;

	auto copy = destination.FindEntityByUUID(Rod::UUID{1001});
	copy.GetComponent<Rod::SpriteRendererComponent>().TilingFactor = 2.0f;

	REQUIRE(player.GetComponent<Rod::SpriteRendererComponent>().TilingFactor == 1.0f);
}

TEST_CASE("Scene self-assignment preserves its entities", "[unit][scene]")
{
	Rod::Scene scene;
	const auto player = scene.CreateEntity("Player");
	const Rod::Scene& alias = scene;

	scene = alias;

	REQUIRE(scene.FindEntityByName("Player") == player);
}

TEST_CASE("Assigning an empty scene clears the destination", "[unit][scene]")
{
	Rod::Scene scene;
	scene.CreateEntity("Player");

	scene = Rod::Scene{};

	REQUIRE_FALSE(scene.FindEntityByName("Player"));
}

TEST_CASE("Scene move construction transfers entities", "[unit][scene]")
{
	Rod::Scene source;
	source.CreateEntityWithUUID(Rod::UUID{1001});

	Rod::Scene moved(std::move(source));

	REQUIRE(moved.FindEntityByUUID(Rod::UUID{1001}));
}

TEST_CASE("Scene move assignment replaces the destination contents", "[unit][scene]")
{
	Rod::Scene source;
	source.CreateEntityWithUUID(Rod::UUID{1001}, "Player").AddComponent<Rod::ScriptComponent>("Game.Player");
	Rod::Scene destination;
	destination.CreateEntity("Old");

	destination = std::move(source);

	REQUIRE_FALSE(destination.FindEntityByName("Old"));
	const auto player = destination.FindEntityByUUID(Rod::UUID{1001});
	REQUIRE(player);
	REQUIRE(player.GetName() == "Player");
	REQUIRE(player.GetComponent<Rod::ScriptComponent>().ClassName == "Game.Player");
}
