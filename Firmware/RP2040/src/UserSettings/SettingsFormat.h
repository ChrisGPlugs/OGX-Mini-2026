#pragma once
#include <cstddef>
#include <cstdint>
#include <cstring>

namespace settings_format {
constexpr uint32_t magic = 0x3158474f; // "OGX1", little endian
constexpr uint32_t schema = 1;
constexpr size_t page_size = 256, bank_size = 16384, records = 63;
constexpr size_t reserved_bytes = 3 * bank_size;
struct Entry {
    char key[16];
    uint8_t value[240];
};
struct Header {
    uint32_t magic, schema, generation, payload_crc;
    char project[16], fork[37], repository[33], version[20], build[48];
    uint8_t lengths[records];
    uint8_t reserved[19];
    uint32_t header_crc;
};
static_assert(sizeof(Entry) == page_size);
static_assert(sizeof(Header) == page_size);
static_assert(offsetof(Header, header_crc) == 252);
inline uint32_t crc_update(uint32_t crc, const void* data, size_t size) {
    const auto* b = static_cast<const uint8_t*>(data);
    while (size--) {
        crc ^= *b++;
        for (unsigned bit = 0; bit < 8; ++bit)
            crc = (crc >> 1) ^ (0xedb88320u & (0u - (crc & 1u)));
    }
    return crc;
}
inline uint32_t crc(const void* data, size_t size) {
    return ~crc_update(0xffffffffu, data, size);
}
inline bool erased(const void* data, size_t size) {
    const auto* b = static_cast<const uint8_t*>(data);
    while (size--) if (*b++ != 0xff) return false;
    return true;
}
inline bool newer(uint32_t a, uint32_t b) {
    return a != b && uint32_t(a - b) < 0x80000000u;
}
inline bool key_matches(const Entry& e, const char* key, size_t n) {
    return n < sizeof(e.key) && e.key[n] == '\0' && std::memcmp(e.key, key, n) == 0;
}
inline bool header_valid(const Header& h) {
    return h.magic == magic && h.header_crc == crc(&h, offsetof(Header, header_crc));
}
inline bool same_identity(const Header& h, const Header& expected) {
    return std::memcmp(h.project, expected.project, sizeof(h.project)) == 0 &&
           std::memcmp(h.fork, expected.fork, sizeof(h.fork)) == 0 &&
           std::memcmp(h.repository, expected.repository, sizeof(h.repository)) == 0;
}
inline bool payload_valid(const Header& h, const void* payload) {
    if (!header_valid(h) || h.schema != schema) return false;
    const auto* bytes = static_cast<const uint8_t*>(payload);
    for (size_t i = 0; i < records; ++i) {
        const auto n = h.lengths[i];
        const auto* page = bytes + i * page_size;
        if (n > sizeof(Entry::value)) return false;
        if (!n && !erased(page, page_size)) return false;
        if (n && (page[0] == 0 || page[0] == 0xff || !std::memchr(page, 0, sizeof(Entry::key)))) return false;
    }
    return h.payload_crc == crc(payload, bank_size - page_size);
}
} // namespace settings_format
