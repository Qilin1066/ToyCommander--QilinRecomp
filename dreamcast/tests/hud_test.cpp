// HUD placement without a GPU or game data: anchors, groups and player viewports.
#include <algorithm>
#include <cmath>
#include <cstdio>

#include "hud.hpp"

namespace {
namespace ta = dreamcast::ta;
namespace hud = dreamcast::hud;
int failures = 0;
void check(bool ok, const char* what) {
    if (!ok) ++failures, std::printf("FAIL %s\n", what);
}
bool near(float a, float b) { return std::abs(a - b) < 0.002f; }
void quad(ta::Scene& scene, float x, float y, float w, float h, float z = 0.9f, bool textured = true) {
    ta::Strip s{};
    s.list = ta::kTranslucent, s.isp = 6u << 29, s.textured = textured;
    s.first = uint32_t(scene.vertices.size()), s.count = 4;
    for (unsigned k = 0; k < 4; ++k) {
        ta::Vertex v{};
        v.x = x + (k & 1u ? w : 0), v.y = y + (k & 2u ? h : 0), v.z = z;
        scene.vertices.push_back(v);
    }
    scene.strips.push_back(s);
}
}

int main() {
    hud::Viewports full;
    full.count = 1, full.player[0] = {0, 0, 640, 480};
    ta::Scene corners;
    quad(corners, 20, 20, 100, 40);
    quad(corners, 520, 420, 100, 40);
    quad(corners, 310, 230, 20, 20);  // crosshair
    quad(corners, 200, 30, 240, 30); // centred text
    quad(corners, 0, 0, 640, 480, 0.95f, false); // fade
    quad(corners, 20, 20, 10, 10, 0.1f); // world geometry
    check(hud::place(corners, full, 640, 2, {}).empty(), "Original has no placement work");
    check(hud::place(corners, {}, 640, 2, {true, 10, 10}).empty(), "menus/movies have no player HUD to move");
    for (float wide : {1.0f, 4.0f / 3.0f, 16.0f / 9.0f, 8.0f / 3.0f, 3.0f}) {
        for (unsigned inset : {0u, 10u, 25u}) {
            const auto p = hud::place(corners, full, 640, wide, {true, inset, inset});
            const float centre = (wide - 1) * 320;
            const float x = std::max(2.0f, 640 * wide * float(inset) / 100);
            const float y = std::max(2.0f, 480 * float(inset) / 100);
            check(near(20 + centre + p[0].x, x) && near(20 + p[0].y, y), "top-left inset is a viewport percentage");
            check(near(620 + centre + p[1].x, 640 * wide - x) && near(460 + p[1].y, 480 - y), "bottom-right inset is a viewport percentage");
            for (unsigned i = 2; i < p.size(); ++i) check(p[i].player == -1, "centre, fades and 3D stay unchanged");
        }
    }
    ta::Scene label;
    quad(label, 20, 20, 20, 20); // icon
    quad(label, 45, 20, 12, 20); // glyphs
    quad(label, 60, 20, 12, 20);
    const auto grouped = hud::place(label, full, 640, 2, {true, 5, 8});
    check(grouped[0] == grouped[1] && grouped[1] == grouped[2], "an icon and its label move rigidly as one group");
    // A chain crossing the middle must stay together, even when it is drawn
    // in a different order from its position on screen.
    quad(label, 290, 20, 30, 20);
    quad(label, 320, 20, 30, 20);
    quad(label, 75, 20, 210, 20);
    const auto central = hud::place(label, full, 640, 2, {true, 5, 8});
    for (const auto& p : central) check(p.player == -1, "transitive text grouping does not split at the middle");
    for (unsigned players : {2u, 4u}) {
        hud::Viewports split;
        split.count = players;
        ta::Scene scene;
        for (unsigned i = 0; i < players; ++i) {
            const float w = players == 4 ? 320.0f : 640.0f;
            const float x = players == 4 ? float(i % 2) * w : 0;
            const float y = float(players == 4 ? i / 2 : i) * 240;
            split.player[i] = {x, y, w, 240};
            quad(scene, x + 10, y + 10, 40, 20);
        }
        const auto p = hud::place(scene, split, 640, 2, {true, 10, 25});
        for (unsigned i = 0; i < players; ++i) {
            const auto& r = split.player[i];
            check(p[i].player == int(i) && near(r.x + 10 + 320 + p[i].x, (r.x + r.width * 0.1f) * 2) &&
                  near(r.y + 10 + p[i].y, r.y + 60), "split-screen insets use each player's own width and height");
        }
    }
    std::printf("HUD placement: %d failures\n", failures);
    return failures ? 1 : 0;
}
