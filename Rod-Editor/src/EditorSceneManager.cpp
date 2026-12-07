#include "rdpch.h"

#include "EditorSceneManager.h"

#include "Rod/Core/Profiler.h"
#include "Rod/Project/Project.h"
#include "Rod/Scene/SceneSerializer.h"
#include "Rod/Scripting/ScriptEngine.h"

namespace Rod {

	EditorSceneManager::EditorSceneManager(
	    const Project& project,
	    const RenderDevice& device,
	    ScriptEngine& scripts,
	    uint32_t viewportWidth,
	    uint32_t viewportHeight)
	    : m_Project(project), m_Device(device), m_Scripts(scripts), m_ViewportWidth(viewportWidth),
	      m_ViewportHeight(viewportHeight)
	{
		static constexpr auto profileLocation = ::Rod::Profiling::Location();
		[[maybe_unused]] const ::Rod::Profiling::CpuZone<profileLocation> profileZone;

		m_EditorScene.ResizeViewport(m_ViewportWidth, m_ViewportHeight);
	}

	EditorSceneManager::~EditorSceneManager()
	{
		static constexpr auto profileLocation = ::Rod::Profiling::Location();
		[[maybe_unused]] const ::Rod::Profiling::CpuZone<profileLocation> profileZone;

		Stop();
	}

	void EditorSceneManager::NewScene()
	{
		static constexpr auto profileLocation = ::Rod::Profiling::Location();
		[[maybe_unused]] const ::Rod::Profiling::CpuZone<profileLocation> profileZone;

		Stop();
		m_EditorScene = {};
		m_EditorScene.ResizeViewport(m_ViewportWidth, m_ViewportHeight);
		m_ScenePath.clear();
	}

	void EditorSceneManager::OpenScene(const std::filesystem::path& path)
	{
		static constexpr auto profileLocation = ::Rod::Profiling::Location();
		[[maybe_unused]] const ::Rod::Profiling::CpuZone<profileLocation> profileZone;

		Scene loadedScene;
		loadedScene.ResizeViewport(m_ViewportWidth, m_ViewportHeight);
		const SceneSerializer serializer(loadedScene, m_Project.GetDirectory());
		serializer.DeserializeText(path.string(), m_Device);

		Stop();
		m_EditorScene = std::move(loadedScene);
		m_ScenePath = path;
	}

	void EditorSceneManager::SaveScene(const std::filesystem::path& path)
	{
		static constexpr auto profileLocation = ::Rod::Profiling::Location();
		[[maybe_unused]] const ::Rod::Profiling::CpuZone<profileLocation> profileZone;

		const SceneSerializer serializer(m_EditorScene, m_Project.GetDirectory());
		serializer.SerializeText(path.string());
		m_ScenePath = path;
	}

	void EditorSceneManager::Play()
	{
		static constexpr auto profileLocation = ::Rod::Profiling::Location();
		[[maybe_unused]] const ::Rod::Profiling::CpuZone<profileLocation> profileZone;

		if (m_RuntimeScene)
			return;

		auto& runtimeScene = m_RuntimeScene.emplace(m_EditorScene);
		m_Scripts.Start(runtimeScene);
	}

	void EditorSceneManager::Stop()
	{
		static constexpr auto profileLocation = ::Rod::Profiling::Location();
		[[maybe_unused]] const ::Rod::Profiling::CpuZone<profileLocation> profileZone;

		if (!m_RuntimeScene)
			return;

		m_Scripts.Stop();
		m_RuntimeScene.reset();
	}

	void EditorSceneManager::ResizeViewport(uint32_t width, uint32_t height)
	{
		static constexpr auto profileLocation = ::Rod::Profiling::Location();
		[[maybe_unused]] const ::Rod::Profiling::CpuZone<profileLocation> profileZone;

		m_ViewportWidth = width;
		m_ViewportHeight = height;
		m_EditorScene.ResizeViewport(width, height);
		if (m_RuntimeScene)
			m_RuntimeScene->ResizeViewport(width, height);
	}

}
