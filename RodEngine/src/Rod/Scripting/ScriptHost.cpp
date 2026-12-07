#include "rdpch.h"

#include "ScriptHost.h"

#include "Rod/Utils/FunctionPointerCast.h"
#include "ScriptInterop.h"

#include <memory>
#include <stdexcept>

namespace Rod {

	namespace {
		template <typename Function>
		[[nodiscard]] auto RequireFunction(const ScriptRuntime& runtime, const char* name) -> Function
		{
			const auto function =
			    FunctionPointerCast<Function>(runtime.GetFunction("Rod.Internal.ScriptHost, Rod.ScriptCore", name));
			if (!function)
				throw std::runtime_error("Script host function missing: " + std::string(name));
			return function;
		}

		[[nodiscard]] auto RuntimeConfig(std::filesystem::path coreAssembly) -> std::filesystem::path
		{
			return coreAssembly.replace_extension(".runtimeconfig.json");
		}
	}

	ScriptHost::Functions::Functions(const ScriptRuntime& runtime)
	    : Open(RequireFunction<OpenFn>(runtime, "Open")), Close(RequireFunction<CloseFn>(runtime, "Close")),
	      LoadAssembly(RequireFunction<LoadAssemblyFn>(runtime, "LoadAssembly")),
	      CreateScript(RequireFunction<CreateScriptFn>(runtime, "CreateScript")),
	      StartScript(RequireFunction<ScriptCallbackFn>(runtime, "StartScript")),
	      UpdateScript(RequireFunction<UpdateScriptFn>(runtime, "UpdateScript")),
	      DestroyScript(RequireFunction<ScriptCallbackFn>(runtime, "DestroyScript")),
	      StopScripts(RequireFunction<CloseFn>(runtime, "StopScripts")),
	      SetFieldValue(RequireFunction<SetFieldValueFn>(runtime, "SetFieldValue"))
	{}

	ScriptHost::ScriptHost(
	    const std::filesystem::path& coreAssembly,
	    const InputState& input,
	    const RenderDevice& device)
	    : m_Glue(input, device), m_Runtime(RuntimeConfig(coreAssembly), coreAssembly), m_Functions(m_Runtime)
	{
		const auto calls = ScriptGlue::GetNativeCalls();
		m_Handle = m_Functions.Open(&m_Glue, calls.data(), static_cast<int32_t>(calls.size()));
		if (!m_Handle)
			throw std::runtime_error("Could not open a managed script session");
	}

	ScriptHost::~ScriptHost()
	{
		m_Functions.Close(m_Handle);
	}

	auto ScriptHost::LoadAssembly(const std::filesystem::path& path, bool reloadable) const -> ScriptAssembly
	{
		const auto utf8Path = std::filesystem::absolute(path).u8string();
		const std::string hostPath(utf8Path.begin(), utf8Path.end());
		const std::unique_ptr<void, decltype(&ScriptInterop::Free)> metadata(
		    m_Functions.LoadAssembly(m_Handle, hostPath.c_str(), static_cast<int32_t>(reloadable)),
		    ScriptInterop::Free);
		if (!metadata)
			throw std::runtime_error("Script host returned no metadata for '" + path.string() + "'");
		return {path, static_cast<const char*>(metadata.get())};
	}

	auto ScriptHost::CreateScript(uint64_t id, const std::string& className) const -> bool
	{
		return m_Functions.CreateScript(m_Handle, id, className.c_str()) != 0;
	}

	void ScriptHost::StartScript(uint64_t id) const
	{
		m_Functions.StartScript(m_Handle, id);
	}

	void ScriptHost::UpdateScript(uint64_t id, float seconds) const
	{
		m_Functions.UpdateScript(m_Handle, id, seconds);
	}

	void ScriptHost::DestroyScript(uint64_t id) const
	{
		m_Functions.DestroyScript(m_Handle, id);
	}

	void ScriptHost::StopScripts() const noexcept
	{
		m_Functions.StopScripts(m_Handle);
	}

	void ScriptHost::SetFieldValue(uint64_t id, const std::string& name, const std::string& value) const
	{
		m_Functions.SetFieldValue(m_Handle, id, name.c_str(), value.c_str());
	}

}
