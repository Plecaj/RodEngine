#include "rdpch.h"

#include "ScriptEngine.h"

#include "Rod/Core/Profiler.h"
#include "Rod/Core/UUID.h"
#include "Rod/Project/Project.h"
#include "Rod/Scene/Components.h"
#include "Rod/Scene/Entity.h"
#include "Rod/Utils/FunctionPointerCast.h"
#include "ScriptBuilder.h"
#include "ScriptGlue.h"
#include "ScriptInterop.h"
#include "ScriptRuntime.h"

#include <optional>
#include <stdexcept>
#include <system_error>

namespace Rod {

	namespace {

		[[nodiscard]] auto CopyManagedString(void* value) -> std::string
		{
			static constexpr auto profileLocation = ::Rod::Profiling::Location();
			[[maybe_unused]] const ::Rod::Profiling::CpuZone<profileLocation> profileZone;

			if (!value)
				return {};

			const std::unique_ptr<void, decltype(&ScriptInterop::Free)> text(value, ScriptInterop::Free);
			return {static_cast<const char*>(text.get())};
		}
	}

	struct ScriptEngine::ScriptPaths
	{
		std::filesystem::path CoreAssemblyPath;
		std::filesystem::path RuntimeConfigPath;
		std::filesystem::path ScriptProjectPath;
		std::filesystem::path ScriptAssemblyPath;
		std::filesystem::path ScriptSourceDirectory;
		std::filesystem::path ScriptCacheDirectory;
	};

	struct ScriptEngine::ScriptEngineData
	{
		struct HostFunctions
		{
			static constexpr auto s_TypeName = "Rod.Internal.ScriptHost, Rod.ScriptCore";
			using InitializeFn = int32_t(RD_CDECL*)(NativeCall*, int32_t);
			using ShutdownFn = void(RD_CDECL*)();
			using LoadAssemblyFn = void*(RD_CDECL*)(const char*);
			using CreateScriptFn = int32_t(RD_CDECL*)(uint64_t, const char*);
			using StartScriptFn = void(RD_CDECL*)(uint64_t);
			using DestroyScriptFn = void(RD_CDECL*)(uint64_t);
			using UpdateScriptFn = void(RD_CDECL*)(uint64_t, float);
			using SetFieldValueFn = void(RD_CDECL*)(uint64_t, const char*, int32_t, const char*);

			template <typename Function>
			static auto Require(const ScriptRuntime& runtime, const char* name) -> Function
			{
				static constexpr auto profileLocation = ::Rod::Profiling::Location();
				[[maybe_unused]] const ::Rod::Profiling::CpuZone<profileLocation> profileZone;

				const auto function = FunctionPointerCast<Function>(runtime.GetFunction(s_TypeName, name));
				if (!function)
					throw std::runtime_error("Script host function missing '" + std::string(name) + "'");
				return function;
			}

			explicit HostFunctions(const ScriptRuntime& runtime)
			    : Initialize(Require<InitializeFn>(runtime, "Initialize")),
			      Shutdown(Require<ShutdownFn>(runtime, "Shutdown")),
			      LoadAssembly(Require<LoadAssemblyFn>(runtime, "LoadAssembly")),
			      CreateScript(Require<CreateScriptFn>(runtime, "CreateScript")),
			      StartScript(Require<StartScriptFn>(runtime, "StartScript")),
			      DestroyScript(Require<DestroyScriptFn>(runtime, "DestroyScript")),
			      UpdateScript(Require<UpdateScriptFn>(runtime, "UpdateScript")),
			      SetFieldValue(Require<SetFieldValueFn>(runtime, "SetFieldValue"))
			{}

			InitializeFn Initialize;
			ShutdownFn Shutdown;
			LoadAssemblyFn LoadAssembly;
			CreateScriptFn CreateScript;
			StartScriptFn StartScript;
			DestroyScriptFn DestroyScript;
			UpdateScriptFn UpdateScript;
			SetFieldValueFn SetFieldValue;
		};

		class HostLifetime
		{
		public:
			explicit HostLifetime(HostFunctions::ShutdownFn shutdown) noexcept : m_Shutdown(shutdown) {}
			~HostLifetime()
			{
				static constexpr auto profileLocation = ::Rod::Profiling::Location();
				[[maybe_unused]] const ::Rod::Profiling::CpuZone<profileLocation> profileZone;

				if (m_Shutdown)
					m_Shutdown();
			}
			HostLifetime(const HostLifetime&) = delete;
			auto operator=(const HostLifetime&) -> HostLifetime& = delete;
			HostLifetime(HostLifetime&& other) noexcept : m_Shutdown(std::exchange(other.m_Shutdown, nullptr)) {}
			auto operator=(HostLifetime&& other) noexcept -> HostLifetime&
			{
				static constexpr auto profileLocation = ::Rod::Profiling::Location();
				[[maybe_unused]] const ::Rod::Profiling::CpuZone<profileLocation> profileZone;

				if (this != &other)
				{
					if (m_Shutdown)
						m_Shutdown();
					m_Shutdown = std::exchange(other.m_Shutdown, nullptr);
				}
				return *this;
			}

		private:
			HostFunctions::ShutdownFn m_Shutdown;
		};

		explicit ScriptEngineData(ScriptPaths paths)
		    : Paths(std::move(paths)), Runtime(Paths.RuntimeConfigPath, Paths.CoreAssemblyPath), Functions(Runtime),
		      Host(Functions.Shutdown)
		{
			static constexpr auto profileLocation = ::Rod::Profiling::Location();
			[[maybe_unused]] const ::Rod::Profiling::CpuZone<profileLocation> profileZone;

			auto calls = ScriptGlue::GetNativeCalls();
			if (Functions.Initialize(calls.data(), static_cast<int32_t>(calls.size())) != 0)
				throw std::runtime_error("Script host initialization failed");
		}
		~ScriptEngineData() = default;
		ScriptEngineData(const ScriptEngineData&) = delete;
		auto operator=(const ScriptEngineData&) -> ScriptEngineData& = delete;
		ScriptEngineData(ScriptEngineData&&) = delete;
		auto operator=(ScriptEngineData&&) -> ScriptEngineData& = delete;

		ScriptPaths Paths;
		ScriptRuntime Runtime;
		HostFunctions Functions;
		HostLifetime Host;
		std::optional<ScriptAssembly> AppAssembly;
		ObserverPtr<Scene> SceneContext = nullptr;
		bool RuntimeRunning = false;
		std::filesystem::file_time_type LastSourceWriteTime = std::filesystem::file_time_type::min();
	};

	std::optional<ScriptEngine::Configuration> ScriptEngine::s_Configuration;
	std::unique_ptr<ScriptEngine::ScriptEngineData> ScriptEngine::s_Data;

	auto ScriptEngine::CreateAssemblyCachePath(const std::filesystem::path& assemblyPath) -> std::filesystem::path
	{
		static constexpr auto profileLocation = ::Rod::Profiling::Location();
		[[maybe_unused]] const ::Rod::Profiling::CpuZone<profileLocation> profileZone;

		std::filesystem::create_directories(s_Data->Paths.ScriptCacheDirectory);

		std::filesystem::path cachedAssembly =
		    s_Data->Paths.ScriptCacheDirectory /
		    (assemblyPath.stem().string() + "-" + std::to_string(static_cast<uint64_t>(UUID{})) +
			 assemblyPath.extension().string());
		auto cachedPdb = cachedAssembly;
		cachedPdb.replace_extension(".pdb");
		try
		{
			std::filesystem::copy_file(assemblyPath, cachedAssembly);
			auto pdbPath = assemblyPath;
			pdbPath.replace_extension(".pdb");
			if (std::filesystem::exists(pdbPath))
				std::filesystem::copy_file(pdbPath, cachedPdb);
		}
		catch (...)
		{
			std::error_code error;
			std::filesystem::remove(cachedAssembly, error);
			std::filesystem::remove(cachedPdb, error);
			throw;
		}

		return cachedAssembly;
	}

	auto ScriptEngine::ResolveScriptPaths(const Project& project) -> ScriptEngine::ScriptPaths
	{
		static constexpr auto profileLocation = ::Rod::Profiling::Location();
		[[maybe_unused]] const ::Rod::Profiling::CpuZone<profileLocation> profileZone;

		const auto assetsPath = project.GetAssetsPath();

		const auto coreAssembly = std::filesystem::absolute("RodAssets/Scripts/Core/Rod.ScriptCore.dll");
		const auto scriptProject = project.GetScriptProjectPath();
		if (scriptProject.empty())
			throw std::runtime_error("Script project path is empty");
		return {
		    .CoreAssemblyPath = coreAssembly,
		    .RuntimeConfigPath = coreAssembly.parent_path() / "Rod.ScriptCore.runtimeconfig.json",
		    .ScriptProjectPath = scriptProject,
		    .ScriptAssemblyPath = ScriptBuilder::GetAssemblyPath(scriptProject),
		    .ScriptSourceDirectory = scriptProject.parent_path() / "Source",
		    .ScriptCacheDirectory = assetsPath / "Scripts" / "Cache",
		};
	}

	void ScriptEngine::Init(const Project& project, const InputState& input, const RenderDevice& device, Mode mode)
	{
		static constexpr auto profileLocation = ::Rod::Profiling::Location();
		[[maybe_unused]] const ::Rod::Profiling::CpuZone<profileLocation> profileZone;

		if (!s_Configuration)
		{
			s_Configuration.emplace(
			    Configuration{.ProjectData = project, .Input = input, .Device = device, .StartupMode = mode});
		}
		EnsureInitialized();
	}

	auto ScriptEngine::GetRenderDevice() noexcept -> std::optional<const RenderDevice&>
	{
		if (s_Configuration)
			return s_Configuration->Device;
		return std::nullopt;
	}

	auto ScriptEngine::EnsureInitialized() -> bool
	{
		static constexpr auto profileLocation = ::Rod::Profiling::Location();
		[[maybe_unused]] const ::Rod::Profiling::CpuZone<profileLocation> profileZone;

		if (s_Data)
			return true;
		if (!s_Configuration)
			return false;

		try
		{
			s_Data = std::make_unique<ScriptEngineData>(ResolveScriptPaths(s_Configuration->ProjectData));
		}
		catch (const std::runtime_error& exception)
		{
			Log::Core().error("Script startup failed: {}", exception.what());
			return false;
		}

		// Managed input callbacks have no user-data parameter.
		ScriptGlue::SetInputContext(s_Configuration->Input);
		if (s_Configuration->StartupMode != Mode::Editor || BuildScripts())
			ReloadAssembly();
		RefreshSourceWriteTime();
		return true;
	}

	void ScriptEngine::Shutdown()
	{
		static constexpr auto profileLocation = ::Rod::Profiling::Location();
		[[maybe_unused]] const ::Rod::Profiling::CpuZone<profileLocation> profileZone;

		OnRuntimeStop();
		s_Data.reset();
		ScriptGlue::SetInputContext(std::nullopt);
		s_Configuration.reset();
	}

	void ScriptEngine::SetScriptProject(const std::filesystem::path& projectPath)
	{
		static constexpr auto profileLocation = ::Rod::Profiling::Location();
		[[maybe_unused]] const ::Rod::Profiling::CpuZone<profileLocation> profileZone;

		if (!EnsureInitialized())
			return;

		s_Data->Paths.ScriptProjectPath = projectPath;
		s_Data->Paths.ScriptAssemblyPath = ScriptBuilder::GetAssemblyPath(projectPath);
		s_Data->Paths.ScriptSourceDirectory = projectPath.parent_path() / "Source";
	}

	auto ScriptEngine::BuildScripts() -> bool
	{
		static constexpr auto profileLocation = ::Rod::Profiling::Location();
		[[maybe_unused]] const ::Rod::Profiling::CpuZone<profileLocation> profileZone;

		if (!s_Data)
			return false;

		ScriptBuildResult result = ScriptBuilder::BuildProject(s_Data->Paths.ScriptProjectPath);
		if (!result.Success)
		{
			Log::Core().error("Script build failed:\n{}", result.Output);
			return false;
		}

		Log::Core().trace("Script build succeeded:\n{}", result.Output);
		s_Data->Paths.ScriptAssemblyPath = ScriptBuilder::GetAssemblyPath(s_Data->Paths.ScriptProjectPath);
		return true;
	}

	auto ScriptEngine::ReloadAssembly() -> bool
	{
		static constexpr auto profileLocation = ::Rod::Profiling::Location();
		[[maybe_unused]] const ::Rod::Profiling::CpuZone<profileLocation> profileZone;

		if (!s_Data || !s_Configuration)
			return false;
		const auto startupMode = s_Configuration->StartupMode;
		try
		{
			if (!std::filesystem::exists(s_Data->Paths.ScriptAssemblyPath))
			{
				Log::Core().error("Assembly missing '{}'", s_Data->Paths.ScriptAssemblyPath.string());
				return false;
			}
			const auto cachedAssembly = startupMode == Mode::Editor
			                                ? CreateAssemblyCachePath(s_Data->Paths.ScriptAssemblyPath)
			                                : s_Data->Paths.ScriptAssemblyPath;
			const auto metadataJson =
			    CopyManagedString(s_Data->Functions.LoadAssembly(cachedAssembly.string().c_str()));
			if (metadataJson.empty())
			{
				Log::Core().error("Assembly load failed '{}'", cachedAssembly.string());
				return false;
			}
			ScriptAssembly assembly(cachedAssembly, metadataJson);
			s_Data->AppAssembly = std::move(assembly);
			return true;
		}
		catch (const std::runtime_error& exception)
		{
			Log::Core().error("Assembly reload failed: {}", exception.what());
			return false;
		}
	}

	void ScriptEngine::OnUpdate()
	{
		static constexpr auto profileLocation = ::Rod::Profiling::Location();
		[[maybe_unused]] const ::Rod::Profiling::CpuZone<profileLocation> profileZone;

		if (!s_Data)
			return;

		const std::filesystem::file_time_type latestWriteTime = GetLatestSourceWriteTime();
		if (latestWriteTime == std::filesystem::file_time_type::min() || latestWriteTime <= s_Data->LastSourceWriteTime)
			return;

		RefreshSourceWriteTime();
		if (!BuildScripts())
			return;

		const bool wasRunning = s_Data->RuntimeRunning;
		ObserverPtr<Scene> scene = s_Data->SceneContext;
		if (wasRunning)
			OnRuntimeStop();

		ReloadAssembly();
		if (wasRunning)
			OnRuntimeStart(*scene);
	}

	void ScriptEngine::OnRuntimeStart(Scene& scene)
	{
		static constexpr auto profileLocation = ::Rod::Profiling::Location();
		[[maybe_unused]] const ::Rod::Profiling::CpuZone<profileLocation> profileZone;

		if (!EnsureInitialized())
			return;

		s_Data->SceneContext = &scene;
		s_Data->RuntimeRunning = true;
		ScriptGlue::SetSceneContext(scene);

		const auto view = scene.View<IDComponent, ScriptComponent>();
		for (const auto entityID : view)
			OnCreateEntity(scene.FindEntityByHandle(entityID));
	}

	void ScriptEngine::OnRuntimeStop()
	{
		static constexpr auto profileLocation = ::Rod::Profiling::Location();
		[[maybe_unused]] const ::Rod::Profiling::CpuZone<profileLocation> profileZone;

		if (!s_Data || !s_Data->RuntimeRunning)
			return;

		if (s_Data->SceneContext)
		{
			const auto view = s_Data->SceneContext->View<IDComponent, ScriptComponent>();
			for (const auto entityID : view)
				OnDestroyEntity(s_Data->SceneContext->FindEntityByHandle(entityID));
		}

		s_Data->RuntimeRunning = false;
		s_Data->SceneContext = nullptr;
		ScriptGlue::SetSceneContext(std::nullopt);
	}

	void ScriptEngine::OnRuntimeUpdate(Timestep timestep)
	{
		static constexpr auto profileLocation = ::Rod::Profiling::Location();
		[[maybe_unused]] const ::Rod::Profiling::CpuZone<profileLocation> profileZone;

		if (!s_Data || !s_Data->RuntimeRunning || !s_Data->SceneContext)
			return;

		const auto view = s_Data->SceneContext->View<IDComponent, ScriptComponent>();
		for (const auto entityID : view)
			OnUpdateEntity(s_Data->SceneContext->FindEntityByHandle(entityID), timestep);
	}

	void ScriptEngine::OnCreateEntity(Entity entity)
	{
		static constexpr auto profileLocation = ::Rod::Profiling::Location();
		[[maybe_unused]] const ::Rod::Profiling::CpuZone<profileLocation> profileZone;

		if (!s_Data || !s_Data->AppAssembly || !entity.HasComponent<ScriptComponent>())
			return;

		const auto& script = entity.GetComponent<ScriptComponent>();
		if (script.ClassName.empty() || !s_Data->AppAssembly->HasClass(script.ClassName))
			return;

		const auto entityID = static_cast<uint64_t>(entity.GetUUID());
		if (s_Data->Functions.CreateScript(entityID, script.ClassName.c_str()) != 0)
		{
			ApplyScriptFields(entity);
			s_Data->Functions.StartScript(entityID);
		}
	}

	void ScriptEngine::OnDestroyEntity(Entity entity)
	{
		static constexpr auto profileLocation = ::Rod::Profiling::Location();
		[[maybe_unused]] const ::Rod::Profiling::CpuZone<profileLocation> profileZone;

		if (!s_Data)
			return;
		s_Data->Functions.DestroyScript(static_cast<uint64_t>(entity.GetUUID()));
	}

	void ScriptEngine::OnUpdateEntity(Entity entity, Timestep timestep)
	{
		static constexpr auto profileLocation = ::Rod::Profiling::Location();
		[[maybe_unused]] const ::Rod::Profiling::CpuZone<profileLocation> profileZone;

		if (!s_Data)
			return;
		s_Data->Functions.UpdateScript(static_cast<uint64_t>(entity.GetUUID()), timestep.GetSeconds());
	}

	void ScriptEngine::SetRuntimeFieldValue(Entity entity, const std::string& fieldName)
	{
		static constexpr auto profileLocation = ::Rod::Profiling::Location();
		[[maybe_unused]] const ::Rod::Profiling::CpuZone<profileLocation> profileZone;

		if (!s_Data || !s_Data->RuntimeRunning || !entity || !entity.HasComponent<ScriptComponent>())
			return;

		auto& script = entity.GetComponent<ScriptComponent>();
		const auto fieldIt = script.Fields.find(fieldName);
		if (fieldIt == script.Fields.end())
			return;

		const auto& field = fieldIt->second;
		s_Data->Functions.SetFieldValue(
		    static_cast<uint64_t>(entity.GetUUID()),
		    fieldName.c_str(),
		    static_cast<int32_t>(field.Field.Type),
		    field.Value.c_str());
	}

	auto ScriptEngine::IsInitialized() noexcept -> bool
	{
		return s_Data != nullptr;
	}

	auto ScriptEngine::IsRuntimeRunning() noexcept -> bool
	{
		return s_Data && s_Data->RuntimeRunning;
	}

	auto ScriptEngine::GetScriptClasses() -> const std::unordered_map<std::string, ScriptClass>&
	{
		static constexpr auto profileLocation = ::Rod::Profiling::Location();
		[[maybe_unused]] const ::Rod::Profiling::CpuZone<profileLocation> profileZone;

		static const std::unordered_map<std::string, ScriptClass> emptyClasses;
		return s_Data && s_Data->AppAssembly ? s_Data->AppAssembly->GetClasses() : emptyClasses;
	}

	auto ScriptEngine::GetScriptClass(const std::string& className) -> std::optional<ScriptClass&>
	{
		static constexpr auto profileLocation = ::Rod::Profiling::Location();
		[[maybe_unused]] const ::Rod::Profiling::CpuZone<profileLocation> profileZone;

		return s_Data && s_Data->AppAssembly ? s_Data->AppAssembly->GetClass(className) : std::nullopt;
	}

	void ScriptEngine::RefreshSourceWriteTime()
	{
		static constexpr auto profileLocation = ::Rod::Profiling::Location();
		[[maybe_unused]] const ::Rod::Profiling::CpuZone<profileLocation> profileZone;

		if (s_Data)
			s_Data->LastSourceWriteTime = GetLatestSourceWriteTime();
	}

	auto ScriptEngine::GetLatestSourceWriteTime() -> std::filesystem::file_time_type
	{
		static constexpr auto profileLocation = ::Rod::Profiling::Location();
		[[maybe_unused]] const ::Rod::Profiling::CpuZone<profileLocation> profileZone;

		if (!s_Data || !std::filesystem::exists(s_Data->Paths.ScriptSourceDirectory))
			return std::filesystem::file_time_type::min();

		std::filesystem::file_time_type latestWriteTime = std::filesystem::file_time_type::min();
		for (const auto& entry : std::filesystem::recursive_directory_iterator(s_Data->Paths.ScriptSourceDirectory))
		{
			if (!entry.is_regular_file() || entry.path().extension() != ".cs")
				continue;

			const auto writeTime = std::filesystem::last_write_time(entry.path());
			if (writeTime > latestWriteTime)
				latestWriteTime = writeTime;
		}
		return latestWriteTime;
	}

	void ScriptEngine::ApplyScriptFields(Entity entity)
	{
		static constexpr auto profileLocation = ::Rod::Profiling::Location();
		[[maybe_unused]] const ::Rod::Profiling::CpuZone<profileLocation> profileZone;

		if (!s_Data || !entity.HasComponent<ScriptComponent>())
			return;

		const auto& script = entity.GetComponent<ScriptComponent>();
		for (const auto& [name, field] : script.Fields)
		{
			if (!field.Value.empty())
			{
				s_Data->Functions.SetFieldValue(
				    static_cast<uint64_t>(entity.GetUUID()),
				    name.c_str(),
				    static_cast<int32_t>(field.Field.Type),
				    field.Value.c_str());
			}
		}
	}
}
