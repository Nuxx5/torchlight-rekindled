#include "core/portrait.h"
// The on-screen pad: which control a touch lands on, and what it reads.
#include "core/touch_pad.h"
#include "test_support.h"

#include <cmath>
#include <string>
#include <vector>

namespace {

using tl::core::TouchPad;

/// A foldable phone's cover screen, landscape: the shorter side is 968. On the
/// screen already, as after the tap that shows it.
TouchPad cover_screen() {
    TouchPad pad;
    pad.set_screen(2376.0f, 968.0f);
    pad.set_visible(true);
    return pad;
}

const TouchPad::Shape* labelled(const std::vector<TouchPad::Shape>& shapes, const char* label) {
    for (const TouchPad::Shape& s : shapes) {
        if (std::string(s.label) == label) return &s;
    }
    return nullptr;
}

}  // namespace

/// A face button is held while its touch is down, and its press is latched
/// until the next take() even when the touch lifted in between.
TL_TEST(touch_pad_button_press_is_latched) {
    TouchPad pad = cover_screen();
    const auto shapes = pad.shapes();
    const TouchPad::Shape* a = labelled(shapes, "A");
    TL_CHECK(a != nullptr);
    pad.touch_down(3, a->x, a->y);
    TL_CHECK(pad.visible());
    TL_CHECK((pad.peek().held & TouchPad::kA) != 0);
    pad.touch_up(3);
    TL_CHECK((pad.peek().held & TouchPad::kA) == 0);
    const TouchPad::State first = pad.take();
    TL_CHECK((first.pressed & TouchPad::kA) != 0);
    TL_CHECK((pad.take().pressed & TouchPad::kA) == 0);
}

/// The left stick is centred where the thumb came down, and reads the slide
/// from there, clamped to the unit disc; y is down, as Android's axes are.
TL_TEST(touch_pad_left_stick_floats) {
    TouchPad pad = cover_screen();
    pad.touch_down(0, 500.0f, 700.0f);
    TL_CHECK(std::fabs(pad.peek().lx) < 1e-6f && std::fabs(pad.peek().ly) < 1e-6f);
    pad.touch_move(0, 500.0f + 0.065f * 968.0f, 700.0f);  // half the stick's radius right
    TL_CHECK(std::fabs(pad.peek().lx - 0.5f) < 1e-3f);
    pad.touch_move(0, 500.0f, 700.0f - 1000.0f);  // far up: full deflection
    TL_CHECK(std::fabs(pad.peek().ly + 1.0f) < 1e-3f);
    TL_CHECK(std::fabs(pad.peek().lx) < 1e-3f);
    pad.touch_up(0);
    TL_CHECK(pad.peek().ly == 0.0f);
}

/// A second thumb on the left stick's zone does not take the stick over.
TL_TEST(touch_pad_left_stick_keeps_its_thumb) {
    TouchPad pad = cover_screen();
    pad.touch_down(0, 500.0f, 700.0f);
    pad.touch_down(1, 300.0f, 800.0f);
    pad.touch_move(1, 100.0f, 800.0f);
    TL_CHECK(std::fabs(pad.peek().lx) < 1e-6f);
}

/// The D-pad reads the direction its touch slides to, diagonals as two.
TL_TEST(touch_pad_dpad_slides) {
    TouchPad pad = cover_screen();
    const float u = 968.0f;
    const float cx = 0.20f * u;
    const float cy = 968.0f - 0.62f * u;
    pad.touch_down(5, cx, cy - 0.085f * u);
    TL_CHECK(pad.peek().held == TouchPad::kUp);
    pad.touch_move(5, cx + 0.06f * u, cy + 0.06f * u);
    TL_CHECK(pad.peek().held == (TouchPad::kDown | TouchPad::kRight));
    pad.touch_move(5, cx, cy);  // the centre: nothing
    TL_CHECK(pad.peek().held == 0);
}

/// The pad starts off the screen. The tap that shows it presses nothing,
/// though it lands on a button; the next one presses it.
TL_TEST(touch_pad_first_tap_only_shows) {
    TouchPad pad;
    pad.set_screen(2376.0f, 968.0f);
    TL_CHECK(!pad.visible());
    const auto shapes = pad.shapes();
    const TouchPad::Shape* a = labelled(shapes, "A");
    TL_CHECK(a != nullptr);
    pad.touch_down(0, a->x, a->y);
    TL_CHECK(pad.visible());
    TL_CHECK(pad.peek().held == 0);
    pad.touch_up(0);
    TL_CHECK(pad.take().pressed == 0);
    pad.touch_down(1, a->x, a->y);
    TL_CHECK((pad.peek().held & TouchPad::kA) != 0);
}

/// A touch on no control does nothing but bring the pad onto the screen.
TL_TEST(touch_pad_empty_touch_only_shows) {
    TouchPad pad = cover_screen();
    pad.touch_down(0, 1188.0f, 500.0f);  // the middle of the screen
    TL_CHECK(pad.visible());
    const TouchPad::State s = pad.take();
    TL_CHECK(s.held == 0 && s.pressed == 0 && s.lx == 0.0f && s.rx == 0.0f);
}

/// The shapes come in a fixed number, whatever is held.
TL_TEST(touch_pad_shape_count_is_fixed) {
    TouchPad pad = cover_screen();
    const std::size_t idle = pad.shapes().size();
    pad.touch_down(0, 500.0f, 700.0f);
    pad.touch_down(1, 2376.0f - 0.23f * 968.0f, 968.0f - 0.33f * 968.0f + 0.11f * 968.0f);
    TL_CHECK(pad.shapes().size() == idle);
    TL_CHECK(idle == 21);  // 2 sticks x 2, R3, L3, D-pad base + 4, ABXY, 4 shoulders, Back, Start
}

TL_TEST(portrait_controls_respect_insets_and_handedness) {
    namespace layout = tl::core::portrait;
    struct RestoreInsets {
        float top = layout::safe_top, bottom = layout::safe_bottom;
        ~RestoreInsets() {
            layout::safe_top = top;
            layout::safe_bottom = bottom;
        }
    } restore;
    struct Display { float w, h, top, bottom; };
    for (Display d : {Display{390, 844, 47, 34}, Display{375, 667, 20, 0},
                      Display{768, 1024, 24, 20}}) {
        layout::safe_top = d.top;
        layout::safe_bottom = d.bottom;
        for (int mode : {0, 1, 2}) {
            for (float size : {0.8f, 1.0f, 1.25f}) {
                TouchPad pad;
                pad.set_screen(d.w, d.h);
                pad.set_visible(true);
                pad.set_visual_options(size, 1, 0, mode);
                const auto shapes = pad.shapes();
                for (const auto& s : shapes) {
                    TL_CHECK(s.x >= s.radius && s.x + s.radius <= d.w);
                    TL_CHECK(s.y - s.radius >= d.top && s.y + s.radius <= d.h - d.bottom);
                }
                const auto* a = labelled(shapes, "A");
                TL_CHECK(a && (a->x < d.w * .5f) == (mode == 1));
                const float x = mode == 1 ? .8f * d.w : .2f * d.w;
                const float y = d.h - d.bottom - .18f * layout::controls(d.w, d.h);
                pad.touch_down(0, x, y);
                pad.touch_move(0, x, y - .1f * d.w);
                pad.touch_down(1, a->x, a->y);
                TL_CHECK(pad.peek().ly < 0 && (pad.peek().held & TouchPad::kA));
            }
        }
    }
}

TL_TEST(portrait_projection_and_map) {
    namespace layout = tl::core::portrait;
    TL_CHECK(layout::fov(1.78f) == 35);
    for (float aspect : {.46f, .56f, .75f}) {
        const auto map = layout::minimap(aspect);
        TL_CHECK(map.left + map.width <= 1 && map.top + map.height <= 1);
        TL_CHECK(std::abs(map.width * aspect - map.height) < .0001f);
        TL_CHECK(layout::fov(aspect) > 35 && layout::fov(aspect) < 54);
        TL_CHECK(layout::canvas(aspect, 1) * 4 / 3 <= aspect + .0001f);
    }
}
