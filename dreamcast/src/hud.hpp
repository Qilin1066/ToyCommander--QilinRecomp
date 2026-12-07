// Placement of gameplay HUD groups, in the game's pixels. Independent of Vulkan.
#pragma once

#include <array>
#include <vector>

#include "ta.hpp"

namespace dreamcast::hud {

struct Rect {
    float x = 0, y = 0, width = 0, height = 0;
    bool operator==(const Rect&) const = default;
};
struct Viewports {
    std::array<Rect, 4> player{};
    unsigned count = 0;  // zero for menus, movies and games without HUD placement support
};
struct Options {
    bool custom = false;
    unsigned inset_x = 0, inset_y = 0;  // 0-25 percent of each player's viewport
    bool operator==(const Options&) const = default;
};
struct Placement {
    float x = 0, y = 0;  // translation from the original centred overlay
    int player = -1;     // -1: leave it alone
    bool operator==(const Placement&) const = default;
};

bool overlay(unsigned width, const ta::Strip& strip, const ta::Vertex* vertices);
// Connected HUD pieces move together: a label and its icon cannot acquire
// different anchors. Central messages, crosshairs and full-screen fills stay put.
std::vector<Placement> place(const ta::Scene& scene, const Viewports& viewports, unsigned width,
                             float widening, const Options& options);

}  // namespace dreamcast::hud
