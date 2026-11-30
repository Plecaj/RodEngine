#include "rdpch.h"

#include "Rod/Core/InputState.h"

#include "Rod/Core/KeyCodes.h"
#include "Rod/Core/MouseButtonCodes.h"
#include "Rod/Events/Event.h"

#include <catch2/catch_test_macros.hpp>

TEST_CASE("Input keeps the final state of ordered key events", "[unit][core][input]")
{
	Rod::InputState input;
	const Rod::KeyChanged press{.Key = Rod::Key::S, .Action = Rod::KeyAction::Press, .Mods = {}};
	const Rod::KeyChanged release{.Key = Rod::Key::S, .Action = Rod::KeyAction::Release, .Mods = {}};
	std::array<Rod::Event, 2> events{press, release};
	bool expectedDown = false;
	SECTION("release follows press")
	{}
	SECTION("press follows release")
	{
		std::swap(events[0], events[1]);
		expectedDown = true;
	}

	input.Update(events, {});

	REQUIRE(input.IsKeyDown(Rod::Key::S) == expectedDown);
}

TEST_CASE("Input retains held buttons across frames", "[unit][core][input]")
{
	Rod::InputState input;
	const std::array<Rod::Event, 2> presses{
	    Rod::KeyChanged{.Key = Rod::Key::W, .Action = Rod::KeyAction::Press, .Mods = {}},
	    Rod::MouseButtonChanged{.Button = Rod::Mouse::ButtonLeft, .Down = true, .Mods = {}, .Position = {}},
	};
	input.Update(presses, {});

	input.Update({}, {});

	REQUIRE(input.IsKeyDown(Rod::Key::W));
	REQUIRE(input.IsMouseDown(Rod::Mouse::ButtonLeft));
}

TEST_CASE("Input clears held buttons on focus loss", "[unit][core][input]")
{
	Rod::InputState input;
	const std::array<Rod::Event, 2> presses{
	    Rod::KeyChanged{.Key = Rod::Key::W, .Action = Rod::KeyAction::Press, .Mods = {}},
	    Rod::MouseButtonChanged{.Button = Rod::Mouse::ButtonLeft, .Down = true, .Mods = {}, .Position = {}},
	};
	input.Update(presses, {});
	const std::array<Rod::Event, 1> focusLost{Rod::FocusChanged{false}};

	input.Update(focusLost, {});

	REQUIRE_FALSE(input.IsKeyDown(Rod::Key::W));
	REQUIRE_FALSE(input.IsMouseDown(Rod::Mouse::ButtonLeft));
}

TEST_CASE("Key repeats do not restore a hold cleared by focus loss", "[unit][core][input]")
{
	Rod::InputState input;
	const std::array<Rod::Event, 1> press{
	    Rod::KeyChanged{.Key = Rod::Key::W, .Action = Rod::KeyAction::Press, .Mods = {}},
	};
	input.Update(press, {});
	const std::array<Rod::Event, 1> focusLost{Rod::FocusChanged{false}};
	input.Update(focusLost, {});
	const std::array<Rod::Event, 2> focusRestored{
	    Rod::FocusChanged{true},
	    Rod::KeyChanged{.Key = Rod::Key::W, .Action = Rod::KeyAction::Repeat, .Mods = {}},
	};

	input.Update(focusRestored, {});

	REQUIRE_FALSE(input.IsKeyDown(Rod::Key::W));
}

TEST_CASE("Input measures cursor delta from the previous position", "[unit][core][input]")
{
	Rod::InputState input({1.0f, 2.0f});

	input.Update({}, {3.0f, 4.0f});

	REQUIRE(input.GetCursorDelta() == glm::vec2(2.0f, 2.0f));
}

TEST_CASE("Input suppresses cursor delta on focus changes", "[unit][core][input]")
{
	Rod::InputState input({3.0f, 4.0f});
	const std::array<Rod::Event, 1> focusLost{Rod::FocusChanged{false}};
	const std::array<Rod::Event, 1> focusRestored{Rod::FocusChanged{true}};
	glm::vec2 position{0.0f, 0.0f};
	SECTION("losing focus")
	{
		input.Update(focusLost, position);
	}
	SECTION("regaining focus")
	{
		input.Update(focusLost, {0.0f, 0.0f});
		position = {2.0f, 1.0f};
		input.Update(focusRestored, position);
		REQUIRE(input.GetCursor() == position);
	}

	REQUIRE(input.GetCursorDelta() == glm::vec2(0.0f));
}
