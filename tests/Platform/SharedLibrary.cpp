#include "rdpch.h"

#include "Rod/Utils/SharedLibrary.h"

#include "Rod/Utils/FunctionPointerCast.h"

#include <catch2/catch_test_macros.hpp>

#include <stdexcept>

TEST_CASE("Shared libraries reject a missing file", "[integration][platform][shared-library]")
{
	REQUIRE_THROWS_AS(Rod::SharedLibrary(std::string(ROD_TEST_LIBRARY_PATH) + ".missing"), std::runtime_error);
}

TEST_CASE("Shared libraries resolve callable symbols", "[integration][platform][shared-library]")
{
	const Rod::SharedLibrary library(ROD_TEST_LIBRARY_PATH);
	auto* const address = library.GetFunction("RodTestValue");

	REQUIRE(address != nullptr);
	REQUIRE(Rod::FunctionPointerCast<int (*)()>(address)() == 42);
}

TEST_CASE("Shared libraries return null for missing symbols", "[integration][platform][shared-library]")
{
	const Rod::SharedLibrary library(ROD_TEST_LIBRARY_PATH);

	REQUIRE(library.GetFunction("MissingFunction") == nullptr);
}

TEST_CASE("Shared library move construction transfers ownership", "[integration][platform][shared-library]")
{
	Rod::SharedLibrary library(ROD_TEST_LIBRARY_PATH);

	const auto moved = std::move(library);

	// NOLINTNEXTLINE(bugprone-use-after-move,clang-analyzer-cplusplus.Move)
	REQUIRE_FALSE(library.IsLoaded());
	REQUIRE(moved.IsLoaded());
}

TEST_CASE("Shared library move assignment transfers ownership", "[integration][platform][shared-library]")
{
	Rod::SharedLibrary library(ROD_TEST_LIBRARY_PATH);
	Rod::SharedLibrary replacement(ROD_TEST_LIBRARY_PATH);

	replacement = std::move(library);

	// NOLINTNEXTLINE(bugprone-use-after-move,clang-analyzer-cplusplus.Move)
	REQUIRE_FALSE(library.IsLoaded());
	REQUIRE(replacement.GetFunction("RodTestValue") != nullptr);
}
