#include "rdpch.h"

#include "ScriptEngine.h"

#include "Rod/Core/Log.h"
#include "Rod/Core/Profiler.h"
#include "Rod/Project/Project.h"
#include "Rod/Scene/Components.h"
#include "Rod/Scene/Entity.h"
#include "Rod/Scene/Scene.h"
#include "ScriptBuilder.h"
#include "ScriptHost.h"
#include "ScriptHotReloader.h"

#include <stdexcept>
#include <vector>

namespace Rod {

	struct ScriptEngine::Session
	{
		struct Binding
		{
			uint64_t ID;
			std::string ClassName;
			bool HasInstance = false;
			bool Removed = false;
		};

		Session(
		    const std::filesystem::path& project,
		    const InputState& input,
		    const RenderDevice& device,
		    Mode mode,
		    const std::filesystem::path& core)
		    : Host(core, input, device), AssemblyPath(ScriptBuilder::GetAssemblyPath(project))
		{
			if (mode == Mode::Editor)
				Reloader.emplace(project);
		}

		auto LoadAssembly() -> bool
		{
			try
			{
				Assembly = Host.LoadAssembly(AssemblyPath, Reloader.has_value());
				Bindings.clear();
				return true;
			}
			catch (const std::runtime_error& error)
			{
				Log::Core().error("Script assembly load failed: {}", error.what());
				return false;
			}
		}

		void OnScriptRemoved(entt::registry& /*registry*/, entt::entity handle) noexcept
		{
			if (const auto binding = Bindings.find(handle); binding != Bindings.end())
				binding->second.Removed = true;
		}

		[[nodiscard]] auto FindMatchingScript(entt::entity handle, const Binding& binding) const
		    -> const ScriptComponent*
		{
			if (binding.Removed)
				return nullptr;

			const auto entity = ActiveScene->FindEntityByHandle(handle);
			const auto* script = entity.TryGetComponent<ScriptComponent>();
			return script && script->ClassName == binding.ClassName ? script : nullptr;
		}

		void RemoveStaleScripts()
		{
			bool destroyed = false;
			do
			{
				destroyed = false;
				for (auto binding = Bindings.begin(); binding != Bindings.end();)
				{
					if (FindMatchingScript(binding->first, binding->second))
					{
						++binding;
						continue;
					}

					const auto id = binding->second.ID;
					const bool hasInstance = binding->second.HasInstance;
					binding = Bindings.erase(binding);
					if (hasInstance)
					{
						Host.DestroyScript(id);
						destroyed = true;
					}
				}
			} while (destroyed);
		}

		void StartScript(entt::entity handle, const ScriptAssembly& assembly)
		{
			if (Bindings.contains(handle))
				return;

			const auto entity = ActiveScene->FindEntityByHandle(handle);
			const auto* script = entity.TryGetComponent<ScriptComponent>();
			if (!script || !assembly.HasClass(script->ClassName))
				return;

			const auto id = static_cast<uint64_t>(entity.GetUUID());
			auto& binding = Bindings.emplace(handle, Binding{.ID = id, .ClassName = script->ClassName}).first->second;
			binding.HasInstance = Host.CreateScript(id, binding.ClassName);
			if (!binding.HasInstance)
				return;

			script = FindMatchingScript(handle, binding);
			if (!script)
				return;

			for (const auto& [name, field] : script->Fields)
			{
				if (!field.Value.empty())
					Host.SetFieldValue(id, name, field.Value);
			}
			Host.StartScript(id);
		}

		void RunScripts(std::optional<Timestep> timestep = std::nullopt)
		{
			if (!Assembly || !ActiveScene)
				return;

			const auto& assembly = *Assembly;
			RemoveStaleScripts();
			const auto view = ActiveScene->View<IDComponent, ScriptComponent>();
			Entities.assign(view.begin(), view.end());
			for (const auto handle : Entities)
				StartScript(handle, assembly);

			if (timestep)
			{
				for (const auto handle : Entities)
				{
					const auto binding = Bindings.find(handle);
					if (binding != Bindings.end() && binding->second.HasInstance &&
					    FindMatchingScript(handle, binding->second))
						Host.UpdateScript(binding->second.ID, timestep->GetSeconds());
				}
			}
			RemoveStaleScripts();
		}

		ScriptHost Host;
		std::filesystem::path AssemblyPath;
		std::optional<ScriptHotReloader> Reloader;
		std::optional<ScriptAssembly> Assembly;
		Scene* ActiveScene = nullptr;
		std::unordered_map<entt::entity, Binding> Bindings;
		std::vector<entt::entity> Entities;
		entt::scoped_connection ScriptRemovalConnection;
	};

	ScriptEngine::ScriptEngine(
	    const Project& project,
	    const InputState& input,
	    const RenderDevice& device,
	    Mode mode,
	    const std::filesystem::path& coreAssembly)
	{
		static constexpr auto location = Profiling::Location();
		[[maybe_unused]] const Profiling::CpuZone<location> zone;

		const auto scriptProject = project.GetScriptProjectPath();
		if (scriptProject.empty())
			return;

		try
		{
			m_Session = std::make_unique<Session>(scriptProject, input, device, mode, coreAssembly);
			if (!m_Session->Reloader || m_Session->Reloader->Build())
				m_Session->LoadAssembly();
		}
		catch (const std::runtime_error& error)
		{
			Log::Core().error("Script startup failed: {}", error.what());
		}
	}

	ScriptEngine::~ScriptEngine()
	{
		Stop();
	}

	void ScriptEngine::Start(Scene& scene)
	{
		if (!m_Session || m_Session->ActiveScene == &scene)
			return;

		Stop();
		m_Session->ScriptRemovalConnection =
		    scene.m_Registry.on_destroy<ScriptComponent>().connect<&Session::OnScriptRemoved>(*m_Session);
		m_Session->ActiveScene = &scene;
		m_Session->Host.SetScene(&scene);
		m_Session->RunScripts();
	}

	void ScriptEngine::Stop() noexcept
	{
		if (!m_Session || !m_Session->ActiveScene)
			return;

		m_Session->ScriptRemovalConnection.release();
		m_Session->Host.StopScripts();
		m_Session->Bindings.clear();
		m_Session->Host.SetScene(nullptr);
		m_Session->ActiveScene = nullptr;
	}

	void ScriptEngine::Update(Timestep timestep)
	{
		static constexpr auto location = Profiling::Location();
		[[maybe_unused]] const Profiling::CpuZone<location> zone;

		if (m_Session)
			m_Session->RunScripts(timestep);
	}

	void ScriptEngine::CheckForReload()
	{
		if (m_Session && m_Session->Reloader && m_Session->Reloader->BuildIfChanged() && m_Session->LoadAssembly())
			m_Session->RunScripts();
	}

	void ScriptEngine::SetFieldValue(Entity entity, const std::string& fieldName)
	{
		if (!m_Session || !m_Session->ActiveScene || !entity)
			return;

		const auto handle = static_cast<entt::entity>(entity);
		if (m_Session->ActiveScene->FindEntityByHandle(handle) != entity)
			return;
		const auto binding = m_Session->Bindings.find(handle);
		if (binding == m_Session->Bindings.end() || !binding->second.HasInstance)
			return;
		const auto* script = m_Session->FindMatchingScript(handle, binding->second);
		if (!script)
			return;
		if (const auto field = script->Fields.find(fieldName); field != script->Fields.end())
			m_Session->Host.SetFieldValue(binding->second.ID, fieldName, field->second.Value);
	}

	auto ScriptEngine::GetClasses() const -> const std::unordered_map<std::string, ScriptClass>&
	{
		static const std::unordered_map<std::string, ScriptClass> empty;
		return m_Session && m_Session->Assembly ? m_Session->Assembly->GetClasses() : empty;
	}

	auto ScriptEngine::FindClass(const std::string& className) const -> std::optional<const ScriptClass&>
	{
		const auto& classes = GetClasses();
		const auto found = classes.find(className);
		if (found == classes.end())
			return std::nullopt;
		return found->second;
	}

}
