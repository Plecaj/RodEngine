#include "rdpch.h"

#include "Rod/Core/Log.h"
#include "Rod/Scene/Entity.h"
#include "ScriptEngine.h"

namespace Rod {

	struct ScriptEngine::Session
	{};

	ScriptEngine::ScriptEngine(
	    const Project& /*project*/,
	    const InputState& /*input*/,
	    const RenderDevice& /*device*/,
	    Mode /*mode*/,
	    const std::filesystem::path& /*coreAssembly*/)
	{
		if (Log::IsInitialized())
			Log::Core().warn("C# scripting is unavailable in this build");
	}

	ScriptEngine::~ScriptEngine() = default;

	void ScriptEngine::Start(Scene& /*scene*/)
	{}

	void ScriptEngine::Stop() noexcept
	{}

	void ScriptEngine::Update(Timestep /*timestep*/)
	{}

	void ScriptEngine::CheckForReload()
	{}

	void ScriptEngine::SetFieldValue(Entity /*entity*/, const std::string& /*fieldName*/)
	{}

	auto ScriptEngine::GetClasses() const -> const std::unordered_map<std::string, ScriptClass>&
	{
		static const std::unordered_map<std::string, ScriptClass> empty;
		return empty;
	}

	auto ScriptEngine::FindClass(const std::string& /*className*/) const -> std::optional<const ScriptClass&>
	{
		return std::nullopt;
	}

}
