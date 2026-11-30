#include "rdpch.h"

#include "Rod/Renderer/ShaderCache.h"

#include "../TemporaryDirectory.h"

#include <catch2/catch_test_macros.hpp>

#include <array>
#include <fstream>
#include <vector>

TEST_CASE("Shader cache reads artifacts across instances", "[integration][renderer][shader-cache]")
{
	const Rod::Tests::TemporaryDirectory directory;
	const auto cacheDirectory = directory.GetPath() / "cache";
	constexpr auto words = std::to_array<uint32_t>({0x07230203, 0x10000, 0, 1, 0, 0});

	{
		const Rod::ShaderCache cache(cacheDirectory);
		REQUIRE(cache.Store(42, words));
	}

	const Rod::ShaderCache cache(cacheDirectory);
	const std::vector<uint32_t> expected(words.begin(), words.end());
	REQUIRE(cache.Load(42) == expected);
}

TEST_CASE("Shader cache misses an absent artifact", "[integration][renderer][shader-cache]")
{
	const Rod::Tests::TemporaryDirectory directory;
	const Rod::ShaderCache cache(directory.GetPath());

	REQUIRE_FALSE(cache.Load(42));
}

TEST_CASE("Shader cache can replace a corrupt artifact", "[integration][renderer][shader-cache]")
{
	const Rod::Tests::TemporaryDirectory directory;
	const auto cacheDirectory = directory.GetPath() / "cache";
	constexpr auto words = std::to_array<uint32_t>({0x07230203, 0x10000, 0, 1, 0, 0});
	const Rod::ShaderCache cache(cacheDirectory);
	REQUIRE(cache.Store(42, words));
	const std::vector<uint32_t> expected(words.begin(), words.end());

	const auto artifact = std::filesystem::directory_iterator(cacheDirectory)->path();
	std::ofstream(artifact, std::ios::binary | std::ios::trunc) << "broken";
	REQUIRE_FALSE(cache.Load(42));
	REQUIRE(cache.Store(42, words));

	REQUIRE(cache.Load(42) == expected);
}