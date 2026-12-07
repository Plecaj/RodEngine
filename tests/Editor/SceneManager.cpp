#include "rdpch.h"

#include "../../Rod-Editor/src/EditorSceneManager.h"
#include "../TemporaryDirectory.h"
#include "Rod/Core/InputState.h"
#include "Rod/Project/Project.h"
#include "Rod/Renderer/RenderDevice.h"
#include "Rod/Scene/Entity.h" // IWYU pragma: keep
#include "Rod/Scripting/ScriptEngine.h"

#include <catch2/catch_test_macros.hpp>

namespace {
	class EditorSceneFixture
	{
	protected:
		const Rod::Tests::TemporaryDirectory m_Directory;
		const Rod::Project m_Project{m_Directory.GetPath() / "test.rodproj", {.ScriptsProjectPath = {}}};
		const Rod::RenderDevice m_Device;
		const std::filesystem::path m_ScenePath = m_Directory.GetPath() / "scene.rod";
		const Rod::InputState m_Input;
		Rod::ScriptEngine m_Scripts{m_Project, m_Input, m_Device, Rod::ScriptEngine::Mode::Runtime};
		Rod::EditorSceneManager m_Scenes{m_Project, m_Device, m_Scripts, 1, 1};
	};
}

TEST_CASE_METHOD(
    EditorSceneFixture,
    "Creating an editor scene clears the previous scene and path",
    "[integration][editor][scene-manager]")
{
	m_Scenes.GetActiveScene().CreateEntity("Saved");
	m_Scenes.SaveScene(m_ScenePath);

	m_Scenes.NewScene();
	REQUIRE(m_Scenes.GetScenePath().empty());
	REQUIRE_FALSE(m_Scenes.GetActiveScene().FindEntityByName("Saved"));
}

TEST_CASE_METHOD(
    EditorSceneFixture,
    "Opening a saved editor scene restores its contents and path",
    "[integration][editor][scene-manager]")
{
	m_Scenes.GetActiveScene().CreateEntity("Saved");
	m_Scenes.SaveScene(m_ScenePath);
	Rod::EditorSceneManager restored{m_Project, m_Device, m_Scripts, 1, 1};

	restored.OpenScene(m_ScenePath);

	REQUIRE(restored.GetScenePath() == m_ScenePath);
	REQUIRE(restored.GetActiveScene().FindEntityByName("Saved"));
}

TEST_CASE_METHOD(
    EditorSceneFixture,
    "Saving during Play writes the authored scene",
    "[integration][editor][scene-manager]")
{
	m_Scenes.GetEditorScene().CreateEntity("Authored");
	m_Scenes.Play();
	m_Scenes.GetActiveScene().CreateEntity("Runtime only");
	m_Scenes.SaveScene(m_ScenePath);

	Rod::EditorSceneManager restored{m_Project, m_Device, m_Scripts, 1, 1};
	restored.OpenScene(m_ScenePath);
	REQUIRE(restored.GetActiveScene().FindEntityByName("Authored"));
	REQUIRE_FALSE(restored.GetActiveScene().FindEntityByName("Runtime only"));
}

TEST_CASE_METHOD(
    EditorSceneFixture,
    "Opening an editor scene during Play returns to Edit",
    "[integration][editor][scene-manager]")
{
	m_Scenes.SaveScene(m_ScenePath);
	m_Scenes.Play();

	m_Scenes.OpenScene(m_ScenePath);

	REQUIRE(m_Scenes.GetState() == Rod::SceneState::Edit);
}
