#pragma once

#include "guest.hpp"
#include "video.hpp"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cmath>
#include <cstdint>

namespace shinobi {

// Each view stores its lower and upper clip Z limits at +0x24/+0x28.
// The engine copies them to adjacent words in its active clip state.
template <std::size_t ViewCount>
void extend_camera_distance(uint32_t cameras, uint32_t stride, uint32_t active_bits,
                            const std::array<uint32_t, ViewCount>& views,
                            uint32_t active_view, uint32_t active_lower) {
    using namespace qilin::rt;
    struct Applied { uint32_t original = 0, written = 0, offset = 0; };
    static std::array<Applied, 4 * ViewCount> previous{};
    const float scale = float(dreamcast::video::draw_distance());
    if (scale == 1.0f && std::ranges::none_of(previous, [](const Applied& a) { return a.written != 0; })) return;
    for (unsigned i = 0; i < 4; ++i) {
        const uint32_t camera = cameras + i * stride;
        const bool active = (ld32(camera) & active_bits) != 0;
        for (std::size_t j = 0; j < views.size(); ++j) {
            auto& entry = previous[i * ViewCount + j];
            if (!active && !entry.written) continue;
            const uint32_t view = camera + views[j];
            const float lower = flt(ld32(view + 0x24u)), upper = flt(ld32(view + 0x28u));
            // The volume tests reject Z below the lower bound or above the upper one.
            // A positive-Z view therefore extends its upper bound.
            if (!(lower < upper && (lower > 0.0f || upper < 0.0f))) {
                entry = {};
                continue;
            }
            const bool positive_z = lower > 0.0f;
            const uint32_t offset = positive_z ? 0x28u : 0x24u;
            const uint32_t address = view + offset;
            const uint32_t current = ld32(address);
            const uint32_t original = entry.offset == offset && entry.written == current ? entry.original : current;
            const float extended = flt(original) * (active ? scale : 1.0f);
            if (!std::isfinite(extended)) {
                entry = {};
                continue;
            }
            const uint32_t value = bits(extended);
            if (value != current) st32(address, value);
            if (ld32(active_view) == view) {
                const uint32_t clip_address = positive_z ? active_lower - 4u : active_lower;
                const uint32_t clip_far = ld32(clip_address);
                if (clip_far != value && (clip_far == current || clip_far == original)) st32(clip_address, value);
            }
            entry = value == original ? Applied{} : Applied{original, value, offset};
        }
    }
}

}  // namespace shinobi
