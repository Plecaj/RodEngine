#include "rdpch.h"

#include "../OpenGLFixture.h"
#include "Rod/Renderer/Mesh.h"
#include "Rod/Renderer/RenderDevice.h"
#include "Rod/Renderer/VertexArray.h"

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
#include <glad/glad.h>

// catch2 REQUIRE check cover empty optional
// NOLINTBEGIN(bugprone-unchecked-optional-access)
TEST_CASE_METHOD(
    Rod::Tests::OpenGLFixture,
    "Meshes upload vertex positions and normals",
    "[integration][renderer][mesh][opengl]")
{
	const auto [filename, normalZ] =
	    GENERATE(table<const char*, float>({{"triangle.glb", 1.0f}, {"triangle-bare.glb", 0.0f}}));
	CAPTURE(filename);
	const Rod::RenderDevice device;
	const Rod::Mesh mesh(device, AssetPath(filename).string());
	const auto vao = mesh.GetVAO();
	REQUIRE(vao);
	REQUIRE(vao->GetVertexBuffers().size() == 1);

	const auto expectedVertices =
	    std::to_array<float>({0, 0, 0, 0, 0, normalZ, 1, 0, 0, 0, 0, normalZ, 0, 1, 0, 0, 0, normalZ});
	std::array<float, expectedVertices.size()> vertices{};
	vao->GetVertexBuffers().front()->Bind();
	glGetBufferSubData(GL_ARRAY_BUFFER, 0, sizeof(vertices), vertices.data());

	REQUIRE(vertices == expectedVertices);
	REQUIRE(glGetError() == GL_NO_ERROR);
}

TEST_CASE_METHOD(Rod::Tests::OpenGLFixture, "Meshes upload triangle indices", "[integration][renderer][mesh][opengl]")
{
	const auto* filename = GENERATE("triangle.glb", "triangle-bare.glb");
	CAPTURE(filename);
	const Rod::RenderDevice device;
	const Rod::Mesh mesh(device, AssetPath(filename).string());
	const auto vao = mesh.GetVAO();
	REQUIRE(vao);
	vao->Bind();
	const auto indexBuffer = vao->GetIndexBuffer();
	REQUIRE(indexBuffer);

	constexpr auto expectedIndices = std::to_array<uint32_t>({0, 1, 2});
	std::array<uint32_t, expectedIndices.size()> indices{};
	REQUIRE(indexBuffer->GetCount() == expectedIndices.size());
	indexBuffer->Bind();
	glGetBufferSubData(GL_ELEMENT_ARRAY_BUFFER, 0, sizeof(indices), indices.data());

	REQUIRE(indices == expectedIndices);
	vao->Unbind();
	REQUIRE(glGetError() == GL_NO_ERROR);
}
// NOLINTEND(bugprone-unchecked-optional-access)

TEST_CASE_METHOD(Rod::Tests::OpenGLFixture, "Meshes load a glTF material", "[integration][renderer][mesh][opengl]")
{
	const Rod::RenderDevice device;
	const Rod::Mesh mesh(device, AssetPath("triangle.glb").string());
	const auto& material = mesh.GetMaterial();

	REQUIRE(material.GetAlbedo() == glm::vec4(0.25f, 0.5f, 0.75f, 1.0f));
	REQUIRE(material.GetEmissive() == glm::vec3(0.125f, 0.25f, 0.5f));
	REQUIRE(material.GetRoughness() == 0.5f);
	REQUIRE(material.GetMetallic() == 0.25f);
}

TEST_CASE_METHOD(
    Rod::Tests::OpenGLFixture,
    "Meshes without materials use defaults",
    "[integration][renderer][mesh][opengl]")
{
	const Rod::RenderDevice device;
	const Rod::Mesh mesh(device, AssetPath("triangle-bare.glb").string());
	const auto& material = mesh.GetMaterial();
	const Rod::Material defaults;

	REQUIRE(material.GetAlbedo() == defaults.GetAlbedo());
	REQUIRE(material.GetEmissive() == defaults.GetEmissive());
	REQUIRE(material.GetRoughness() == defaults.GetRoughness());
	REQUIRE(material.GetMetallic() == defaults.GetMetallic());
}

TEST_CASE_METHOD(
    Rod::Tests::OpenGLFixture,
    "Vertex arrays can have no index buffer",
    "[integration][renderer][vertex-array][opengl]")
{
	const auto vertexArray = Rod::RenderDevice{}.CreateVertexArray();
	REQUIRE_FALSE(vertexArray->GetIndexBuffer().has_value());
}
