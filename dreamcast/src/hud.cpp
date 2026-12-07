#include "hud.hpp"

#include <algorithm>
#include <cmath>

namespace dreamcast::hud {
namespace {
struct Box { float x0, y0, x1, y1; };
Box bounds(const ta::Strip& s, const ta::Vertex* v) {
    Box b{v[0].x, v[0].y, v[0].x, v[0].y};
    for (unsigned k = 1; k < s.count; ++k) {
        b.x0 = std::min(b.x0, v[k].x), b.x1 = std::max(b.x1, v[k].x);
        b.y0 = std::min(b.y0, v[k].y), b.y1 = std::max(b.y1, v[k].y);
    }
    return b;
}
bool contains(const Rect& r, const Box& b) {
    return r.width > 0 && r.height > 0 && b.x0 >= r.x && b.y0 >= r.y &&
           b.x1 <= r.x + r.width && b.y1 <= r.y + r.height;
}
}

bool overlay(unsigned width, const ta::Strip& s, const ta::Vertex* v) {
    if (s.count < 3) return false;
    const float z = v[0].z;
    for (unsigned k = 0; k < s.count; ++k)
        if (v[k].z != z || !std::isfinite(v[k].x) || !std::isfinite(v[k].y)) return false;
    if ((s.isp >> 29) != 7 && !(z >= 0.5f)) return false;
    const Box b = bounds(s, v);
    return s.textured || b.x0 > 0 || b.x1 < float(width);
}

std::vector<Placement> place(const ta::Scene& scene, const Viewports& viewports, unsigned width,
                             float widening, const Options& options) {
    std::vector<Placement> result;
    if (!options.custom || !viewports.count) return result;
    result.resize(scene.strips.size());
    struct Group { Box box; unsigned player; std::vector<size_t> strips; };
    std::vector<Group> groups;
    for (size_t i = 0; i < scene.strips.size(); ++i) {
        const ta::Strip& s = scene.strips[i];
        const ta::Vertex* v = scene.vertices.data() + s.first;
        if (!overlay(width, s, v)) continue;
        const Box b = bounds(s, v);
        for (unsigned p = 0; p < std::min(viewports.count, 4u); ++p) {
            if (!contains(viewports.player[p], b)) continue;
            groups.push_back({b, p, {i}});
            break;
        }
    }
    // Join neighbouring pieces transitively, including pieces drawn in different
    // lists/depths (an icon's background, its border and the text above it).
    for (size_t i = 0; i < groups.size(); ++i) {
        bool joined;
        do {
            joined = false;
            for (size_t j = i + 1; j < groups.size();) {
                Group& a = groups[i];
                const Group& b = groups[j];
                const float gap = std::min(viewports.player[a.player].width, viewports.player[a.player].height) / 40.0f;
                if (a.player == b.player && a.box.x0 <= b.box.x1 + gap && a.box.x1 + gap >= b.box.x0 &&
                    a.box.y0 <= b.box.y1 + gap && a.box.y1 + gap >= b.box.y0) {
                    a.box = {std::min(a.box.x0, b.box.x0), std::min(a.box.y0, b.box.y0),
                             std::max(a.box.x1, b.box.x1), std::max(a.box.y1, b.box.y1)};
                    a.strips.insert(a.strips.end(), b.strips.begin(), b.strips.end());
                    groups.erase(groups.begin() + static_cast<std::ptrdiff_t>(j));
                    joined = true;
                } else ++j;
            }
        } while (joined);
    }
    const float centred = (widening - 1.0f) * float(width) * 0.5f;
    for (const Group& g : groups) {
        const Rect& r = viewports.player[g.player];
        const Box& b = g.box;
        const bool left = b.x0 < r.x + r.width * 0.25f && b.x1 <= r.x + r.width * 0.5f;
        const bool right = b.x1 > r.x + r.width * 0.75f && b.x0 >= r.x + r.width * 0.5f;
        const bool top = b.y0 < r.y + r.height * 0.25f && b.y1 <= r.y + r.height * 0.5f;
        const bool bottom = b.y1 > r.y + r.height * 0.75f && b.y0 >= r.y + r.height * 0.5f;
        if ((!left && !right) || (!top && !bottom)) continue;
        const float pad_x = std::max(2.0f, r.width * widening * float(std::min(options.inset_x, 25u)) / 100.0f);
        const float pad_y = std::max(2.0f, r.height * float(std::min(options.inset_y, 25u)) / 100.0f);
        Placement p;
        p.player = int(g.player);
        p.x = left ? r.x * widening + pad_x - b.x0 - centred
                   : (r.x + r.width) * widening - pad_x - b.x1 - centred;
        p.y = top ? r.y + pad_y - b.y0 : r.y + r.height - pad_y - b.y1;
        for (size_t i : g.strips) result[i] = p;
    }
    return result;
}
}  // namespace dreamcast::hud
