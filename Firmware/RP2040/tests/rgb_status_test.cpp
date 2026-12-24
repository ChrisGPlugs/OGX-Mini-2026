#include "Board/RgbStatus.h"
#include "USBDevice/DeviceDriver/WebApp/RgbProtocol.h"
#include <cassert>
#include <limits>

using namespace rgb_status;

int main() {
    constexpr Colour blue{0, 0, 255};
    static_assert(selected(default_index) == blue);
    static_assert(selected(255) == blue);
    static_assert(render(Mode::Connected, 0, 0) == Colour{0, 0, 64});
    static_assert(render(Mode::Searching, 0, 0) == Colour{128, 0, 0});
    static_assert(render(Mode::Searching, 250, 0) == Colour{0, 0, 128});
    static_assert(render(Mode::Searching, 250, 2) == off);
    static_assert(render(Mode::Heartbeat, 0, 0) == Colour{0, 0, 13});
    static_assert(render(Mode::Heartbeat, 99, 0) == Colour{0, 0, 13});
    static_assert(render(Mode::Heartbeat, 100, 0) == off);
    static_assert(render(Mode::Heartbeat, 2999, 0) == off);
    static_assert(render(Mode::Heartbeat, 3000, 0) == Colour{0, 0, 13});
    for (auto mode : {Mode::Connected, Mode::Searching, Mode::Heartbeat})
        assert(render(mode, 0, 7) == off);
    Animation animation;
    assert((animation.update(Mode::Heartbeat, 10000, 0) == Colour{0, 0, 13}));
    assert(animation.update(Mode::Heartbeat, 10100, 0) == off);
    assert((animation.update(Mode::Connected, 10101, 0) == Colour{0, 0, 64}));
    assert((animation.update(Mode::Connected, 10102, 1) == Colour{0, 64, 0}));
    Settings custom;
    custom.colour = {111, 22, 200};
    custom.connected_percent = 10;
    assert((render(Mode::Connected, 0, custom) == Colour{11, 2, 20}));
    custom.heartbeat_enabled = 0;
    assert(render(Mode::Heartbeat, 0, custom) == off);
    assert(cycle(custom).colour == blue);
    assert(cycle(from_palette(6)).enabled == 0);
    assert(cycle(from_palette(7)).colour == blue);
    Settings decoded;
    constexpr uint8_t wire[] = {1,111,22,200,1,10,50,0,5,3};
    assert(rgb_protocol::decode(wire, sizeof(wire), decoded) && decoded == custom);
    assert(!rgb_protocol::decode(wire, 9, decoded));
    const uint8_t invalid[] = {1,111,22,200,1,101,50,0,5,3};
    assert(!rgb_protocol::decode(invalid, sizeof(invalid), decoded) && decoded == custom);
    const uint8_t preview[] = {1,111,22,200};
    assert(rgb_protocol::valid_preview(preview, sizeof(preview)));
    Hold hold;
    assert(!hold.update(true, 100));
    assert(!hold.update(true, 3099));
    assert(hold.update(true, 3100));
    assert(!hold.update(true, 9000));
    assert(!hold.update(false, 9100));
    assert(!hold.update(true, 9200));
    assert(hold.update(true, 12200));
    Hold wrap;
    assert(!wrap.update(true, std::numeric_limits<uint32_t>::max() - 999));
    assert(wrap.update(true, 2000));
}
