#include "rdpch.h"

#include "../../Rod-Launcher/src/RecentProjects.h"

#include "../TemporaryDirectory.h"

#include <catch2/catch_test_macros.hpp>
#include <yaml-cpp/emitter.h>

#include <fstream>

namespace {
	class RecentProjectsFixture
	{
	protected:
		[[nodiscard]] auto HistoryPath() const -> std::filesystem::path
		{
			return m_Directory.GetPath() / "RecentProjects.yaml";
		}
		[[nodiscard]] auto MakeProject(const std::string& name) const -> Rod::Project
		{
			const auto path = m_Directory.GetPath() / (name + ".rodproj");
			const std::ofstream file(path);
			REQUIRE(file.is_open());
			return {path, {.Name = name}};
		}
		static void EmitEntry(YAML::Emitter& out, const Rod::Project& project)
		{
			out << YAML::BeginMap;
			out << YAML::Key << "Name" << YAML::Value << project.GetProperties().Name;
			out << YAML::Key << "Path" << YAML::Value << project.GetManifestPath().generic_string();
			out << YAML::Key << "LastOpened" << YAML::Value << "2026-11-16";
			out << YAML::EndMap;
		}

		void WriteHistory(const std::string& text) const
		{
			std::ofstream file(HistoryPath());
			REQUIRE(file.is_open());
			file << text;
			REQUIRE(file.good());
		}

	private:
		Rod::Tests::TemporaryDirectory m_Directory;
	};
}

TEST_CASE_METHOD(
    RecentProjectsFixture,
    "Recording recent projects retains the newest ten",
    "[integration][launcher][recent-projects]")
{
	Rod::RecentProjects history;
	for (int index = 0; index < 12; ++index)
		history.Record(MakeProject("Project " + std::to_string(index)));
	REQUIRE(history.GetEntries().size() == 10);
	REQUIRE(history.GetEntries().front().Name == "Project 11");
	REQUIRE(history.GetEntries().back().Name == "Project 2");
}

TEST_CASE_METHOD(
    RecentProjectsFixture,
    "Recent projects round-trip through the history file",
    "[integration][launcher][recent-projects]")
{
	Rod::RecentProjects history;
	history.Record(MakeProject("First"));
	history.Save(HistoryPath());
	history.Record(MakeProject("Second"));
	history.Save(HistoryPath());

	Rod::RecentProjects restored;
	restored.Load(HistoryPath());
	REQUIRE(
	    std::ranges::equal(restored.GetEntries(), history.GetEntries(), [](const auto& loaded, const auto& original) {
		    return loaded.Name == original.Name && loaded.Path == original.Path &&
			       loaded.LastOpened == original.LastOpened && loaded.LastOpened.size() == 10;
	    }));
}

TEST_CASE_METHOD(
    RecentProjectsFixture,
    "Reopening a recent project moves and updates its entry",
    "[integration][launcher][recent-projects]")
{
	auto first = MakeProject("First");
	Rod::RecentProjects history;
	history.Record(first);
	history.Record(MakeProject("Second"));
	first.SetProperties({.Name = "Renamed: # project"});
	history.Record(first);
	REQUIRE(history.GetEntries().size() == 2);
	REQUIRE(history.GetEntries().front().Name == first.GetProperties().Name);
	REQUIRE(history.GetEntries().front().Path == std::filesystem::canonical(first.GetManifestPath()));
	REQUIRE(history.GetEntries().back().Name == "Second");
}

TEST_CASE_METHOD(
    RecentProjectsFixture,
    "A missing history file clears recent projects",
    "[integration][launcher][recent-projects]")
{
	Rod::RecentProjects history;
	history.Record(MakeProject("Existing"));

	history.Load(HistoryPath());

	REQUIRE(history.GetEntries().empty());
}

TEST_CASE_METHOD(
    RecentProjectsFixture,
    "Invalid history preserves recent projects",
    "[integration][launcher][recent-projects]")
{
	Rod::RecentProjects history;
	history.Record(MakeProject("Existing"));
	SECTION("malformed YAML")
	{
		WriteHistory("RecentProjects: [unterminated\n");
	}
	SECTION("wrong root type")
	{
		WriteHistory("RecentProjects: wrong\n");
	}

	REQUIRE_THROWS(history.Load(HistoryPath()));
	REQUIRE(history.GetEntries().size() == 1);
	REQUIRE(history.GetEntries().front().Name == "Existing");
}

TEST_CASE_METHOD(
    RecentProjectsFixture,
    "History loading skips invalid entries",
    "[integration][launcher][recent-projects]")
{
	YAML::Emitter out;
	out << YAML::BeginMap << YAML::Key << "RecentProjects" << YAML::Value << YAML::BeginSeq;
	out << "invalid entry";
	out << YAML::BeginMap << YAML::Key << "Name" << YAML::Value << "Missing fields" << YAML::EndMap;
	EmitEntry(out, MakeProject("Valid"));
	out << YAML::EndSeq << YAML::EndMap;
	WriteHistory(out.c_str());
	Rod::RecentProjects history;

	history.Load(HistoryPath());

	REQUIRE(history.GetEntries().size() == 1);
	REQUIRE(history.GetEntries().front().Name == "Valid");
}

TEST_CASE_METHOD(
    RecentProjectsFixture,
    "History loading skips duplicate entries",
    "[integration][launcher][recent-projects]")
{
	YAML::Emitter out;
	out << YAML::BeginMap << YAML::Key << "RecentProjects" << YAML::Value << YAML::BeginSeq;
	const auto first = MakeProject("First");
	EmitEntry(out, first);
	EmitEntry(out, first);
	EmitEntry(out, MakeProject("Second"));
	out << YAML::EndSeq << YAML::EndMap;
	WriteHistory(out.c_str());
	Rod::RecentProjects history;

	history.Load(HistoryPath());

	REQUIRE(history.GetEntries().size() == 2);
	REQUIRE(history.GetEntries().front().Name == "First");
	REQUIRE(history.GetEntries().back().Name == "Second");
}

TEST_CASE_METHOD(
    RecentProjectsFixture,
    "History loading applies the limit after filtering entries",
    "[integration][launcher][recent-projects]")
{
	YAML::Emitter out;
	out << YAML::BeginMap << YAML::Key << "RecentProjects" << YAML::Value << YAML::BeginSeq;
	out << "invalid entry";
	const auto first = MakeProject("Project 0");
	EmitEntry(out, first);
	EmitEntry(out, first);
	for (int index = 1; index < 11; ++index)
		EmitEntry(out, MakeProject("Project " + std::to_string(index)));
	out << YAML::EndSeq << YAML::EndMap;
	WriteHistory(out.c_str());
	Rod::RecentProjects history;

	history.Load(HistoryPath());

	REQUIRE(history.GetEntries().size() == 10);
	REQUIRE(history.GetEntries().front().Name == "Project 0");
	REQUIRE(history.GetEntries().back().Name == "Project 9");
}
