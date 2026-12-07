#pragma once

#include "ScriptAssembly.h"
#include "ScriptGlue.h"
#include "ScriptRuntime.h"

#include <cstdint>
#include <filesystem>
#include <string>

namespace Rod {

	class ScriptHost
	{
	public:
		ScriptHost(const std::filesystem::path& coreAssembly, const InputState& input, const RenderDevice& device);
		~ScriptHost();
		ScriptHost(const ScriptHost&) = delete;
		auto operator=(const ScriptHost&) -> ScriptHost& = delete;
		ScriptHost(ScriptHost&&) = delete;
		auto operator=(ScriptHost&&) -> ScriptHost& = delete;

		[[nodiscard]] auto LoadAssembly(const std::filesystem::path& path, bool reloadable) const -> ScriptAssembly;
		void SetScene(Scene* scene) noexcept { m_Glue.SetScene(scene); }
		[[nodiscard]] auto CreateScript(uint64_t id, const std::string& className) const -> bool;
		void StartScript(uint64_t id) const;
		void UpdateScript(uint64_t id, float seconds) const;
		void DestroyScript(uint64_t id) const;
		void StopScripts() const noexcept;
		void SetFieldValue(uint64_t id, const std::string& name, const std::string& value) const;

	private:
		struct Functions
		{
			using OpenFn = void*(RD_CDECL*)(void*, const NativeCall*, int32_t);
			using CloseFn = void(RD_CDECL*)(void*);
			using LoadAssemblyFn = void*(RD_CDECL*)(void*, const char*, int32_t);
			using CreateScriptFn = int32_t(RD_CDECL*)(void*, uint64_t, const char*);
			using ScriptCallbackFn = void(RD_CDECL*)(void*, uint64_t);
			using UpdateScriptFn = void(RD_CDECL*)(void*, uint64_t, float);
			using SetFieldValueFn = void(RD_CDECL*)(void*, uint64_t, const char*, const char*);

			explicit Functions(const ScriptRuntime& runtime);

			OpenFn Open;
			CloseFn Close;
			LoadAssemblyFn LoadAssembly;
			CreateScriptFn CreateScript;
			ScriptCallbackFn StartScript;
			UpdateScriptFn UpdateScript;
			ScriptCallbackFn DestroyScript;
			CloseFn StopScripts;
			SetFieldValueFn SetFieldValue;
		};

		ScriptGlue m_Glue;
		ScriptRuntime m_Runtime;
		Functions m_Functions;
		void* m_Handle = nullptr;
	};

}
