#include "../src/UserSettings/SettingsFormat.h"
#include <cassert>
#include <array>
#include <cstdio>
using namespace settings_format;
int main() {
    assert(crc("123456789", 9) == 0xcbf43926u);
    assert(newer(0, 0xffffffffu));
    assert(!newer(0xffffffffu, 0));
    assert(!newer(1, 1));
    std::array<uint8_t, bank_size - page_size> payload;
    payload.fill(0xff);
    Header h{};
    h.magic = magic; h.schema = schema; h.generation = 1;
    std::memcpy(h.project, "OGX-Mini", 9);
    Entry e{};
    std::memcpy(e.key, "diag_session", 13);
    std::memset(e.value, 0xa5, sizeof(e.value));
    std::memcpy(payload.data(), &e, sizeof(e));
    h.lengths[0] = sizeof(e.value);
    h.payload_crc = crc(payload.data(), payload.size());
    h.header_crc = crc(&h, offsetof(Header, header_crc));
    assert(payload_valid(h, payload.data()));
    assert(key_matches(e, "diag_session", 12));
    assert(!key_matches(e, "diag", 4));
    Header foreign = h; foreign.repository[0] = 'x';
    assert(!same_identity(h, foreign));
    foreign = h; foreign.version[0] = 'x';
    assert(same_identity(h, foreign)); // firmware versions are not schema versions
    payload[sizeof(e.key)] ^= 1;
    assert(!payload_valid(h, payload.data()));
    payload[sizeof(e.key)] ^= 1;
    h.lengths[0] = 241;
    h.header_crc = crc(&h, offsetof(Header, header_crc));
    assert(!payload_valid(h, payload.data()));
    h.lengths[0] = 240;
    h.header_crc = crc(&h, offsetof(Header, header_crc));
    assert(payload_valid(h, payload.data()));
    h.generation ^= 1;
    assert(!header_valid(h));
    std::puts("settings format checks passed");
}
