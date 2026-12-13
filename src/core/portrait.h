#pragma once

#include <algorithm>
#include <cmath>

namespace tl::core::portrait {

// UIKit publishes the safe area before starting the renderer thread.
inline float safe_top = 0;
inline float safe_bottom = 0;

// Console panels are authored at 1024 x 768. Keep the actual viewport
// for anchors and projection, and fit pixel offsets uniformly to width.
inline float canvas(float width, float height) {
    return width < height ? width * 0.75f : height;
}

inline float controls(float width, float height) {
    return width < height ? std::min(width, (height - safe_bottom - safe_top) * 0.60f) : 0;
}

inline float bottom(float width, float height) {
    return width < height ? safe_bottom + 0.67f * controls(width, height) : 0;
}

// Share the loss of horizontal coverage with vertical expansion. Cap
// expansion to keep actors legible on especially narrow displays.
inline float fov(float aspect) {
    if (aspect >= 1 || aspect <= 0) return 35;
    constexpr float radians = 0.01745329252f;
    return 2 * std::atan(std::tan(17.5f * radians) /
                         std::sqrt(std::max(aspect, 0.40f))) / radians;
}

struct Rect { float left, top, width, height; };

inline Rect minimap(float aspect) {
    if (aspect < 1) return {0.75f, 0.22f, 0.23f, 0.23f * aspect};
    const float width = 0.24f / aspect;
    return {0.8973f - width * 0.5f, 0.6696f, width, 0.24f};
}

}  // namespace tl::core::portrait
