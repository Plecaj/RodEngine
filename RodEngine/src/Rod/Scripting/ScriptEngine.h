#pragma once

#include "Rod/Core/Timestep.h"
#include "ScriptClass.h"

#include <filesystem>
#include <memory>
#include <optional>
#include <string>
#include <unordered_map>

namespace Rod {

	class Entity;
	class InputState;
	class Project;
	class RenderDevice;
	class Scene;

	class ScriptEngine
	{
	public:
		enum class Mode
		{
			Editor,
			Runtime,
		};

		ScriptEngine(
		    const Project& project,
		    const InputState& input,
		    const RenderDevice& device,
		    Mode mode,
		    const std::filesystem::path& coreAssembly = "RodAssets/Scripts/Core/Rod.ScriptCore.dll");
		~ScriptEngine();
		ScriptEngine(const ScriptEngine&) = delete;
		auto operator=(const ScriptEngine&) -> ScriptEngine& = delete;
		ScriptEngine(ScriptEngine&&) = delete;
		auto operator=(ScriptEngine&&) -> ScriptEngine& = delete;

		void Start(Scene& scene);
		void Stop() noexcept;
		void Update(Timestep timestep);
		void CheckForReload();
		void SetFieldValue(Entity entity, const std::string& fieldName);

		[[nodiscard]] auto GetClasses() const -> const std::unordered_map<std::string, ScriptClass>&;
		[[nodiscard]] auto FindClass(const std::string& className) const -> std::optional<const ScriptClass&>;

	private:
		struct Session;
		std::unique_ptr<Session> m_Session;
	};

}
