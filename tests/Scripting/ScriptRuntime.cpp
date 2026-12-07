#include "rdpch.h"

#include "Rod/Scripting/ScriptRuntime.h"

#include "../TemporaryDirectory.h"
#include "Rod/Core/InputState.h"
#include "Rod/Core/Log.h"
#include "Rod/Project/Project.h"
#include "Rod/Renderer/RenderDevice.h"
#include "Rod/Scene/Components.h"
#include "Rod/Scene/Entity.h"
#include "Rod/Scene/Scene.h"
#include "Rod/Scripting/ScriptBuilder.h"
#include "Rod/Scripting/ScriptEngine.h"
#include "Rod/Scripting/ScriptHost.h"
#include "Rod/Utils/FileUtils.h"

#include <catch2/catch_test_macros.hpp>

#include <stdexcept>

namespace {
	auto LoadFixtureProject() -> Rod::Project
	{
		if (!Rod::Log::IsInitialized())
			Rod::Log::Init();
		const std::filesystem::path scriptProject = ROD_TEST_SCRIPT_PROJECT_PATH;
		return Rod::Project(
		    scriptProject.parent_path() / "Test.rodproj",
		    {.ScriptsProjectPath = scriptProject.filename()});
	}

	struct CallbackTotals
	{
		float Created;
		float Updated;
		float Destroyed;
	};

	auto GetCalls(Rod::Entity tracker) -> CallbackTotals
	{
		const auto& translation = tracker.GetComponent<Rod::TransformComponent>().Translation;
		return {.Created = translation.x, .Updated = translation.y, .Destroyed = translation.z};
	}

	struct ScriptSceneFixture
	{
		auto AttachScript(Rod::Entity entity, const char* className = "TestScripts.TrackedScript") const
		    -> Rod::ScriptComponent&
		{
			auto& script = entity.AddComponent<Rod::ScriptComponent>(className);
			script.Fields = Scripts.GetClasses().at(className).GetFields();
			return script;
		}

		static constexpr Rod::Timestep s_Step{1.0f};
		const Rod::Project Project = LoadFixtureProject();
		const Rod::InputState Input;
		const Rod::RenderDevice Device;
		Rod::Scene Scene;
		const Rod::Entity Tracker = Scene.CreateEntity("Lifecycle");
		Rod::ScriptEngine
		    Scripts{Project, Input, Device, Rod::ScriptEngine::Mode::Runtime, ROD_TEST_CORE_ASSEMBLY_PATH};
	};
}

TEST_CASE(
    "The managed runtime can reopen after its previous instance is destroyed",
    "[integration][scripting][runtime][dotnet]")
{
	const std::filesystem::path corePath = ROD_TEST_CORE_ASSEMBLY_PATH;
	const auto configPath = corePath.parent_path() / "Rod.ScriptCore.runtimeconfig.json";
	const std::string hostType = "Rod.Internal.ScriptHost, Rod.ScriptCore";
	{
		const Rod::ScriptRuntime initial(configPath, corePath);
		REQUIRE(initial.GetFunction(hostType, "Close") != nullptr);
	}

	const Rod::ScriptRuntime reopened(configPath, corePath);

	REQUIRE(reopened.GetFunction(hostType, "Close") != nullptr);
}

TEST_CASE("Failed managed assembly loads preserve the active assembly", "[integration][scripting][runtime][dotnet]")
{
	const Rod::InputState input;
	const Rod::RenderDevice device;
	const Rod::ScriptHost host(ROD_TEST_CORE_ASSEMBLY_PATH, input, device);
	const auto assemblyPath = Rod::ScriptBuilder::GetAssemblyPath(ROD_TEST_SCRIPT_PROJECT_PATH);
	const auto assembly = host.LoadAssembly(assemblyPath, true);
	REQUIRE(assembly.HasClass("TestScripts.TrackedScript"));
	auto missingPath = assemblyPath;
	missingPath += ".missing";
	REQUIRE_THROWS_AS(host.LoadAssembly(missingPath, true), std::runtime_error);
	REQUIRE(host.CreateScript(1, "TestScripts.TrackedScript"));
}

TEST_CASE_METHOD(
    ScriptSceneFixture,
    "Script engines update their own scenes",
    "[integration][scripting][runtime][dotnet]")
{
	Rod::Scene secondScene;
	const auto secondTracker = secondScene.CreateEntity("Lifecycle");
	const Rod::UUID sharedID{1001};
	AttachScript(Scene.CreateEntityWithUUID(sharedID)).Fields.at("Amount").Value = "2";
	AttachScript(secondScene.CreateEntityWithUUID(sharedID)).Fields.at("Amount").Value = "4";
	Rod::ScriptEngine second(Project, Input, Device, Rod::ScriptEngine::Mode::Runtime, ROD_TEST_CORE_ASSEMBLY_PATH);
	Scripts.Start(Scene);
	second.Start(secondScene);
	Scripts.Update(s_Step);
	second.Update(s_Step);
	REQUIRE(GetCalls(Tracker).Updated == 2.0f);
	REQUIRE(GetCalls(secondTracker).Updated == 4.0f);

	Scripts.Stop();
	Scripts.Update(s_Step);
	second.Update(s_Step);
	CHECK(GetCalls(Tracker).Updated == 2.0f);
	CHECK(GetCalls(secondTracker).Updated == 8.0f);
}

TEST_CASE("Hot reload keeps the running script until a build succeeds", "[integration][scripting][runtime][dotnet]")
{
	if (!Rod::Log::IsInitialized())
		Rod::Log::Init();
	const Rod::Tests::TemporaryDirectory directory;
	const auto& root = directory.GetPath();
	const std::filesystem::path coreAssembly = ROD_TEST_CORE_ASSEMBLY_PATH;
	std::filesystem::copy_file(coreAssembly, root / coreAssembly.filename());
	const Rod::Project project(root / "Test.rodproj", {.ScriptsProjectPath = "Game.csproj"});
	Rod::WriteTextFile(project.GetScriptProjectPath(), R"(
<Project Sdk="Microsoft.NET.Sdk">
  <PropertyGroup><TargetFramework>net9.0</TargetFramework></PropertyGroup>
  <ItemGroup><Reference Include="Rod.ScriptCore"><HintPath>Rod.ScriptCore.dll</HintPath></Reference></ItemGroup>
</Project>)");

	Rod::WriteTextFile(root / "Source/Mover.cs", R"(
using Rod;
public sealed class Mover : ScriptBehaviour
{
    protected override void OnUpdate(float timestep)
    {
        Entity.GetComponent<TransformComponent>().Translation += new Vector3(Step.Value, 0, 0);
    }

    protected override void OnDestroy()
    {
        Entity.GetComponent<TransformComponent>().Translation += new Vector3(0, 0, Step.Value);
    }
})");
	const auto source = root / "Source/Step.cs";
	Rod::WriteTextFile(source, "public static class Step { public const float Value = 1; }");

	Rod::Scene scene;
	auto entity = scene.CreateEntity();
	entity.AddComponent<Rod::ScriptComponent>().ClassName = "Mover";
	const Rod::InputState input;
	const Rod::RenderDevice device;
	Rod::ScriptEngine scripts(project, input, device, Rod::ScriptEngine::Mode::Editor, coreAssembly);
	scripts.Start(scene);
	const auto& transform = entity.GetComponent<Rod::TransformComponent>();
	scripts.Update(Rod::Timestep{1.0f});
	REQUIRE(transform.Translation.x == 1.0f);

	Rod::WriteTextFile(source, "invalid C#");
	scripts.CheckForReload();
	scripts.Update(Rod::Timestep{1.0f});
	REQUIRE(transform.Translation.x == 2.0f);
	CHECK(transform.Translation.z == 0.0f);

	Rod::WriteTextFile(source, "public static class Step { public const float Value = 10; }");
	scripts.CheckForReload();
	// should be deleted once after reload -> z++ -> z=1
	CHECK(transform.Translation.z == 1.0f);
	scripts.Update(Rod::Timestep{1.0f});
	CHECK(transform.Translation.x == 12.0f);
}

TEST_CASE_METHOD(
    ScriptSceneFixture,
    "Scripts added during play start with their stored field values",
    "[integration][scripting][runtime][dotnet]")
{
	Scripts.Start(Scene);
	AttachScript(Scene.CreateEntity()).Fields.at("Amount").Value = "2";

	Scripts.Update(s_Step);

	const auto calls = GetCalls(Tracker);
	CHECK(calls.Created == 2.0f);
	CHECK(calls.Updated == 2.0f);
}

TEST_CASE_METHOD(
    ScriptSceneFixture,
    "Field edits are applied to the running script instance",
    "[integration][scripting][runtime][dotnet]")
{
	const auto entity = Scene.CreateEntity();
	auto& script = AttachScript(entity);
	Scripts.Start(Scene);

	script.Fields.at("Amount").Value = "2";
	Scripts.SetFieldValue(entity, "Amount");
	Scripts.Update(s_Step);

	const auto calls = GetCalls(Tracker);
	CHECK(calls.Created == 1.0f);
	CHECK(calls.Updated == 2.0f);
	CHECK(calls.Destroyed == 0.0f);
}

TEST_CASE_METHOD(
    ScriptSceneFixture,
    "Changing a script class destroys the old instance with its original fields",
    "[integration][scripting][runtime][dotnet]")
{
	const auto entity = Scene.CreateEntity();
	auto& script = AttachScript(entity);
	Scripts.Start(Scene);

	script.ClassName = "TestScripts.ReplacementScript";
	script.Fields.at("Amount").Value = "2";
	Scripts.SetFieldValue(entity, "Amount");
	Scripts.Update(s_Step);

	const auto calls = GetCalls(Tracker);
	CHECK(calls.Created == 3.0f);
	CHECK(calls.Updated == 2.0f);
	CHECK(calls.Destroyed == 1.0f);
}

TEST_CASE_METHOD(
    ScriptSceneFixture,
    "Removing a script component destroys its instance before the next update callback",
    "[integration][scripting][runtime][dotnet]")
{
	auto entity = Scene.CreateEntity();
	AttachScript(entity);
	Scripts.Start(Scene);

	entity.RemoveComponent<Rod::ScriptComponent>();
	Scripts.Update(s_Step);

	const auto calls = GetCalls(Tracker);
	CHECK(calls.Updated == 0.0f);
	CHECK(calls.Destroyed == 1.0f);
}

TEST_CASE_METHOD(
    ScriptSceneFixture,
    "Re-adding the same script component starts a new instance",
    "[integration][scripting][runtime][dotnet]")
{
	auto entity = Scene.CreateEntity();
	AttachScript(entity);
	Scripts.Start(Scene);

	entity.RemoveComponent<Rod::ScriptComponent>();
	AttachScript(entity).Fields.at("Amount").Value = "2";
	Scripts.Update(s_Step);

	const auto calls = GetCalls(Tracker);
	CHECK(calls.Created == 3.0f);
	CHECK(calls.Updated == 2.0f);
	CHECK(calls.Destroyed == 1.0f);
}

TEST_CASE_METHOD(
    ScriptSceneFixture,
    "A script can remove itself during its update callback",
    "[integration][scripting][runtime][dotnet]")
{
	const auto entity = Scene.CreateEntity();
	AttachScript(entity, "TestScripts.SelfRemovingScript");
	Scripts.Start(Scene);

	Scripts.Update(s_Step);

	CHECK_FALSE(entity.HasComponent<Rod::ScriptComponent>());
	const auto calls = GetCalls(Tracker);
	CHECK(calls.Updated == 1.0f);
	CHECK(calls.Destroyed == 1.0f);
}

TEST_CASE_METHOD(
    ScriptSceneFixture,
    "Destruction callbacks can remove another running script in the same frame",
    "[integration][scripting][runtime][dotnet]")
{
	const auto first = Scene.CreateEntity("First");
	const auto second = Scene.CreateEntity("Second");
	auto& firstScript = AttachScript(first, "TestScripts.CascadeScript");
	auto& secondScript = AttachScript(second, "TestScripts.CascadeScript");
	firstScript.Fields.at("Target").Value = "Second";
	secondScript.Fields.at("Target").Value = "First";

	SECTION("first script initiates the cascade")
	{
		firstScript.Fields.at("RemoveOnUpdate").Value = "true";
	}
	SECTION("second script initiates the cascade")
	{
		secondScript.Fields.at("RemoveOnUpdate").Value = "true";
	}
	Scripts.Start(Scene);

	Scripts.Update(s_Step);

	CHECK_FALSE(first.HasComponent<Rod::ScriptComponent>());
	CHECK_FALSE(second.HasComponent<Rod::ScriptComponent>());
	CHECK(GetCalls(Tracker).Destroyed == 2.0f);
}

TEST_CASE_METHOD(
    ScriptSceneFixture,
    "Stopping twice destroys the running script only once",
    "[integration][scripting][runtime][dotnet]")
{
	AttachScript(Scene.CreateEntity());
	Scripts.Start(Scene);

	CHECK(GetCalls(Tracker).Destroyed == 0.0f);
	Scripts.Stop();
	REQUIRE(GetCalls(Tracker).Destroyed == 1.0f);
	Scripts.Stop();
	CHECK(GetCalls(Tracker).Destroyed == 1.0f);
}
