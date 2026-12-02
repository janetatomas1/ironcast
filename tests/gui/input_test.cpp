// Tests of the input helpers themselves: a Probe draws a plain ImGui item and records what ImGui saw, so these
// don't depend on any ironcast widget behaving correctly.
#include <string>
#include <vector>

#include <imgui_internal.h>

#include <ironcast/testing/input.hpp>
#include <ironcast/testing/testing.hpp>

using namespace ironcast;
using namespace ironcast::testing;

namespace {
    constexpr float slack = 1.0f;

    // An invisible ImGui button at its box that records the input it receives.
    struct Probe : Widget {
        bool hovered = false;
        int clicks[ImGuiMouseButton_COUNT] = {};
        int doubleClicks = 0;
        // Mouse positions on the frames it was held, in order.
        std::vector<ImVec2> held;
        bool active = false;
        // Hovered while the mouse button is down: what a drop target sees during a drag.
        bool hoveredWhileDown = false;
        float wheel = 0.0f;
        float wheelH = 0.0f;
        std::string text;
        int enters = 0;
        int ctrlAs = 0;
        bool ctrl = false;

        Probe(const std::string& title, Widget* parent) : Widget(title, parent) {
            width(200).height(100);
        }

        bool show() override {
            ImGui::InvisibleButton(title_id().c_str(), size());
            const ImGuiIO& io = ImGui::GetIO();

            hovered = ImGui::IsItemHovered();
            for (int button = 0; button < ImGuiMouseButton_COUNT; ++button) {
                clicks[button] += ImGui::IsItemClicked(button) ? 1 : 0;
            }
            doubleClicks += hovered && ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left) ? 1 : 0;
            active = ImGui::IsItemActive();
            if (active) {
                held.push_back(io.MousePos);
            }
            if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenBlockedByActiveItem) && io.MouseDown[0]) {
                hoveredWhileDown = true;
            }
            if (hovered) {
                wheel += io.MouseWheel;
                wheelH += io.MouseWheelH;
            }
            for (const ImWchar c : io.InputQueueCharacters) {
                char utf8[5];
                text.append(utf8, ImTextCharToUtf8(utf8, c));
            }
            enters += ImGui::IsKeyPressed(ImGuiKey_Enter, false) ? 1 : 0;
            ctrlAs += ImGui::IsKeyPressed(ImGuiKey_A, false) && io.KeyCtrl ? 1 : 0;
            ctrl = io.KeyCtrl;
            return false;
        }

        [[nodiscard]] ImVec2 centre() const {
            return {(drawn_min().x + drawn_max().x) / 2, (drawn_min().y + drawn_max().y) / 2};
        }
    };

    // Two probes side by side, for drags between them.
    struct Probes : Widget {
        Probe first = {"first", this};
        Probe second = {"second", this};

        Probes() {
            row(50).align_items(YGAlignFlexStart);
        }
    };
}

IRONCAST_TEST_CO(Probes, "input", "hover") {
    auto& s = scene();
    CHECK(!s.first.hovered);
    co_await hover(s.first);
    CHECK(s.first.hovered);
    CHECK(!s.second.hovered);

    co_await hover(s.second);
    CHECK(!s.first.hovered);
    CHECK(s.second.hovered);

    co_await move_away(s.second);
    CHECK(!s.second.hovered);
}

// One press of the given button, released by the time the helper's frames are over.
IRONCAST_TEST_CO(Probes, "input", "click") {
    auto& s = scene();
    co_await click(s.first);
    CHECK_EQ(s.first.clicks[ImGuiMouseButton_Left], 1);
    CHECK(!s.first.active);

    co_await click(s.first, ImGuiMouseButton_Right);
    co_await click(s.first, ImGuiMouseButton_Middle);
    CHECK_EQ(s.first.clicks[ImGuiMouseButton_Left], 1);
    CHECK_EQ(s.first.clicks[ImGuiMouseButton_Right], 1);
    CHECK_EQ(s.first.clicks[ImGuiMouseButton_Middle], 1);
    CHECK_EQ(s.second.clicks[ImGuiMouseButton_Left], 0);
}

IRONCAST_TEST_CO(Probes, "input", "double_click") {
    auto& s = scene();
    co_await double_click(s.first);
    CHECK_EQ(s.first.doubleClicks, 1);
    CHECK_EQ(s.first.clicks[ImGuiMouseButton_Left], 2);
    CHECK(!s.first.active);
}

// Clicks right after each other stay single clicks; only double_click() makes a double one.
IRONCAST_TEST_CO(Probes, "input", "clicks_stay_single") {
    auto& s = scene();
    co_await click(s.first);
    co_await click(s.first);
    co_await drag(s.first, {10.0f, 0.0f});
    CHECK_EQ(s.first.clicks[ImGuiMouseButton_Left], 3);
    CHECK_EQ(s.first.doubleClicks, 0);
}

// Held from the centre to centre + delta, seen frame by frame, released at the end.
IRONCAST_TEST_CO(Probes, "input", "drag_delta") {
    auto& s = scene();
    const ImVec2 from = s.first.centre();
    co_await drag(s.first, {40.0f, 20.0f});
    CHECK(!s.first.active);
    REQUIRE(s.first.held.size() >= 3);
    CHECK_NEAR(s.first.held.front().x, from.x, slack);
    CHECK_NEAR(s.first.held.front().y, from.y, slack);
    // The halfway point is a frame of its own.
    CHECK_NEAR(s.first.held[1].x, from.x + 20.0f, slack);
    CHECK_NEAR(s.first.held[1].y, from.y + 10.0f, slack);
    CHECK_NEAR(s.first.held.back().x, from.x + 40.0f, slack);
    CHECK_NEAR(s.first.held.back().y, from.y + 20.0f, slack);
}

// Pressed on one probe, held over the other, released there.
IRONCAST_TEST_CO(Probes, "input", "drag_between") {
    auto& s = scene();
    co_await drag(s.first, s.second);
    CHECK(!s.first.active);
    REQUIRE(!s.first.held.empty());
    CHECK_NEAR(s.first.held.back().x, s.second.centre().x, slack);
    CHECK_NEAR(s.first.held.back().y, s.second.centre().y, slack);
    CHECK(s.second.hoveredWhileDown);
    CHECK_EQ(s.second.clicks[ImGuiMouseButton_Left], 0);
}

IRONCAST_TEST_CO(Probes, "input", "scroll") {
    auto& s = scene();
    co_await scroll(s.first, 2.0f);
    CHECK_NEAR(s.first.wheel, 2.0f, 0.01f);
    co_await scroll(s.first, -1.0f, 3.0f);
    CHECK_NEAR(s.first.wheel, 1.0f, 0.01f);
    CHECK_NEAR(s.first.wheelH, 3.0f, 0.01f);
    CHECK_NEAR(s.second.wheel, 0.0f, 0.01f);
}

// Typed text arrives as characters, UTF-8 included, in order.
IRONCAST_TEST_CO(Probes, "input", "type") {
    auto& s = scene();
    co_await type(s.first, "héllo, wörld");
    CHECK_EQ(s.first.text, std::string("héllo, wörld"));
}

// A key is pressed once; a chord holds its modifier while the key goes down, and releases it after.
IRONCAST_TEST_CO(Probes, "input", "press") {
    auto& s = scene();
    co_await press(s.first, ImGuiKey_Enter);
    CHECK_EQ(s.first.enters, 1);
    CHECK_EQ(s.first.ctrlAs, 0);

    co_await press(s.first, ImGuiMod_Ctrl | ImGuiKey_A);
    CHECK_EQ(s.first.ctrlAs, 1);
    CHECK_EQ(s.first.enters, 1);
    CHECK(!s.first.ctrl);
}
