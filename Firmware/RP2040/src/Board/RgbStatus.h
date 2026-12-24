#ifndef OGXM_RGB_STATUS_H
#define OGXM_RGB_STATUS_H

#include <array>
#include <cstdint>

namespace rgb_status {
    struct Colour {
        uint8_t r, g, b;
        constexpr bool operator==(const Colour&) const = default;
    };
    inline constexpr Colour off{0, 0, 0};
    inline constexpr Colour red{255, 0, 0};
    inline constexpr std::array<Colour, 8> palette{{
        {0, 0, 255}, {0, 255, 0}, red, {0, 255, 255},
        {255, 0, 255}, {255, 255, 0}, {255, 255, 255}, off
    }};
    inline constexpr uint8_t default_index = 0;
    inline constexpr uint32_t idle_ms = 60000;
    inline constexpr uint32_t poll_ms = 50;
    inline constexpr uint32_t combo_hold_ms = 3000;
    enum class Mode { Searching, Heartbeat, Connected };

    constexpr Colour scale(Colour c, unsigned percent) {
        return {static_cast<uint8_t>((c.r * percent + 50) / 100),
                static_cast<uint8_t>((c.g * percent + 50) / 100),
                static_cast<uint8_t>((c.b * percent + 50) / 100)};
    }
    constexpr Colour selected(uint8_t index) {
        return palette[index < palette.size() ? index : default_index];
    }
    constexpr Colour render(Mode mode, uint32_t elapsed_ms, uint8_t index) {
        const Colour c = selected(index);
        if (c == off) return off;
        switch (mode) {
            case Mode::Searching:
                return scale((elapsed_ms / 250) % 2 ? (c == red ? off : c) : red, 50);
            case Mode::Heartbeat:
                return elapsed_ms % 3000 < 100 ? scale(c, 5) : off;
            case Mode::Connected:
                return scale(c, 25);
        }
        return off;
    }
    // Hold once per press; unsigned subtraction is safe across timer wrap.
    struct Hold {
        bool pressed = false;
        bool fired = false;
        uint32_t since = 0;
        bool update(bool held, uint32_t now) {
            if (!held) { pressed = fired = false; return false; }
            if (!pressed) { pressed = true; since = now; }
            if (!fired && now - since >= combo_hold_ms) {
                fired = true;
                return true;
            }
            return false;
        }
    };
    struct Animation {
        Mode mode = Mode::Searching;
        uint32_t since = 0;
        bool started = false;
        Colour update(Mode next, uint32_t now, uint8_t index) {
            if (!started || mode != next) {
                started = true;
                mode = next;
                since = now;
            }
            return render(mode, now - since, index);
        }
    };
}

#endif
