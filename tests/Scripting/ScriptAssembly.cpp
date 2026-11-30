#include "rdpch.h"

#include "Rod/Scripting/ScriptAssembly.h"

#include <catch2/catch_test_macros.hpp>

#include <stdexcept>

TEST_CASE("Script metadata resolves a class by its full name", "[unit][scripting][assembly]")
{
	Rod::ScriptAssembly assembly("Game.dll", R"({"classes":[{
"fullName":"Game.Player","namespace":"Game","name":"Player","fields":[]}]})");

	REQUIRE(assembly.GetClass("Game.Player").has_value());
	REQUIRE_FALSE(assembly.GetClass("Game.Missing").has_value());
}

TEST_CASE("Script metadata loads a field's type and default value", "[unit][scripting][assembly]")
{
	Rod::ScriptAssembly assembly("Game.dll", R"({"classes":[{
"fullName":"Game.Player","namespace":"Game","name":"Player",
"fields":[{"name":"Speed","type":"Single","defaultValue":"3.5"}]}]})");
	const auto scriptClass = assembly.GetClass("Game.Player");
	REQUIRE(scriptClass.has_value());

	const auto& speed = scriptClass->GetFields().at("Speed");

	REQUIRE(speed.Field.Type == Rod::ScriptFieldType::Float);
	REQUIRE(speed.Value == "3.5");
}

TEST_CASE("Invalid script metadata is rejected", "[unit][scripting][assembly]")
{
	std::string metadata;
	SECTION("malformed JSON")
	{
		metadata = "{";
	}
	SECTION("assembly error")
	{
		metadata = R"({"error":"Assembly missing"})";
	}

	REQUIRE_THROWS_AS(Rod::ScriptAssembly("Game.dll", metadata), std::runtime_error);
}
