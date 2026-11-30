#include "rdpch.h"

#include "../../Rod-Editor/src/EditorSceneManager.h"
#include "../TemporaryDirectory.h"
#include "Rod/Project/Project.h"
#include "Rod/Renderer/RenderDevice.h"
#include "Rod/Scene/Entity.h" // IWYU pragma: keep

#include <catch2/catch_test_macros.hpp>

namespace {
	class EditorSceneFixture
	{
	protected:
		const Rod::Tests::TemporaryDirectory Directory;
		const Rod::Project Project{Directory.GetPath() / "test.rodproj", {}};
		const Rod::RenderDevice Device;
		const std::filesystem::path ScenePath = Directory.GetPath() / "scene.rod";
		Rod::EditorSceneManager Scenes{Project, Device, 1, 1};
	};
}

TEST_CASE_METHOD(
    EditorSceneFixture,
    "Creating an editor scene clears the previous scene and path",
    "[integration][editor][scene-manager]")
{
	Scenes.GetActiveScene().CreateEntity("Saved");
	Scenes.SaveScene(ScenePath);

	Scenes.NewScene();
	REQUIRE(Scenes.GetScenePath().empty());
	REQUIRE_FALSE(Scenes.GetActiveScene().FindEntityByName("Saved"));
}

TEST_CASE_METHOD(
    EditorSceneFixture,
    "Opening a saved editor scene restores its contents and path",
    "[integration][editor][scene-manager]")
{
	Scenes.GetActiveScene().CreateEntity("Saved");
	Scenes.SaveScene(ScenePath);
	Rod::EditorSceneManager restored{Project, Device, 1, 1};

	restored.OpenScene(ScenePath);

	REQUIRE(restored.GetScenePath() == ScenePath);
	REQUIRE(restored.GetActiveScene().FindEntityByName("Saved"));
}

TEST_CASE_METHOD(
    EditorSceneFixture,
    "Saving during Play writes the authored scene",
    "[integration][editor][scene-manager]")
{
	Scenes.GetEditorScene().CreateEntity("Authored");
	Scenes.Play();
	Scenes.GetActiveScene().CreateEntity("Runtime only");
	Scenes.SaveScene(ScenePath);

	Rod::EditorSceneManager restored{Project, Device, 1, 1};
	restored.OpenScene(ScenePath);
	REQUIRE(restored.GetActiveScene().FindEntityByName("Authored"));
	REQUIRE_FALSE(restored.GetActiveScene().FindEntityByName("Runtime only"));
}

TEST_CASE_METHOD(
    EditorSceneFixture,
    "Opening an editor scene during Play returns to Edit",
    "[integration][editor][scene-manager]")
{
	Scenes.SaveScene(ScenePath);
	Scenes.Play();

	Scenes.OpenScene(ScenePath);

	REQUIRE(Scenes.GetState() == Rod::SceneState::Edit);
}
