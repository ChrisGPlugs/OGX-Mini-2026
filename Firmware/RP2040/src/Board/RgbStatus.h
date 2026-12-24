#ifndef OGXM_RGB_STATUS_H
#define OGXM_RGB_STATUS_H

#include <array>
#include <cstdint>
#include <cstddef>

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
    // Fixed-width wire and flash format. Never reorder fields in version 1.
    struct Settings {
        uint8_t version = 1;
        Colour colour{0, 0, 255};
        uint8_t enabled = 1;
        uint8_t connected_percent = 25;
        uint8_t search_percent = 50;
        uint8_t heartbeat_enabled = 1;
        uint8_t heartbeat_percent = 5;
        uint8_t heartbeat_seconds = 3;
        constexpr bool operator==(const Settings&) const = default;
    };
    static_assert(sizeof(Settings) == 10);
    constexpr bool valid(Settings s) {
        return s.version == 1 && s.enabled <= 1 && s.heartbeat_enabled <= 1 &&
            s.connected_percent >= 1 && s.connected_percent <= 100 &&
            s.search_percent >= 1 && s.search_percent <= 100 &&
            s.heartbeat_percent >= 1 && s.heartbeat_percent <= 25 &&
            s.heartbeat_seconds >= 1 && s.heartbeat_seconds <= 10;
    }
    constexpr Settings from_palette(uint8_t index) {
        Settings s;
        s.colour = selected(index);
        s.enabled = s.colour != off;
        if (!s.enabled) s.colour = selected(default_index);
        return s;
    }
    constexpr Settings cycle(Settings s) {
        // Custom colours return to blue; disabled returns to blue.
        size_t index = palette.size() - 1;
        if (s.enabled) {
            for (size_t i = 0; i < palette.size(); ++i) {
                if (s.colour == palette[i]) { index = i; break; }
            }
        }
        const Colour next = palette[(index + 1) % palette.size()];
        s.enabled = next != off;
        if (s.enabled) s.colour = next;
        return s;
    }
    constexpr Colour render(Mode mode, uint32_t elapsed_ms, Settings s) {
        if (!s.enabled || s.colour == off || !valid(s)) return off;
        const Colour c = s.colour;
        switch (mode) {
            case Mode::Searching:
                return scale((elapsed_ms / 250) % 2 ? (c == red ? off : c) : red, s.search_percent);
            case Mode::Heartbeat:
                if (!s.heartbeat_enabled) return off;
                return elapsed_ms % (1000u * s.heartbeat_seconds) < 100 ? scale(c, s.heartbeat_percent) : off;
            case Mode::Connected:
                return scale(c, s.connected_percent);
        }
        return off;
    }
    constexpr Colour render(Mode mode, uint32_t elapsed_ms, uint8_t index) {
        return render(mode, elapsed_ms, from_palette(index));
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
        Colour update(Mode next, uint32_t now, Settings settings) {
            if (!started || mode != next) {
                started = true;
                mode = next;
                since = now;
            }
            return render(mode, now - since, settings);
        }
        Colour update(Mode next, uint32_t now, uint8_t index) {
            return update(next, now, from_palette(index));
        }
    };
}

#endif
