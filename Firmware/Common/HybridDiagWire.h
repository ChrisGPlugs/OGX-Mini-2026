#pragma once
#include <cstdint>
#include <cstring>

// Optional versioned DynaMight telemetry. Normal 32/8-byte pad packet sizes
// and existing packet IDs remain untouched. All multi-byte values are LE.
namespace hybrid_wire {
constexpr uint8_t packet_id = 5;
constexpr uint8_t version = 1;
enum Kind : uint8_t { STATUS = 1, NAME = 2, COMMIT = 3, VERSION = 4, EVENT = 5 };
enum State : uint8_t { NONE = 0, LINK = 1, READY = 2 };
enum EventCode : uint8_t { CONNECTED = 1, READY_EVENT, DISCONNECTED, SECURITY, REPORT_MAP, XBOX_COMMAND, EARLY_PARAMS, PNP, LE_LIFECYCLE };
#pragma pack(push, 1)
struct Frame {
    uint8_t length{32}, id{packet_id}, kind{0}, protocol{version};
    uint8_t data[28]{};
};
struct Status {
    uint32_t uptime_ms, reports, report_age_ms, generation;
    uint16_t vid, pid, reports_per_s, max_gap_ms;
    uint8_t state, link, battery, controller_type;
};
struct Name { uint32_t generation; char text[24]; };
// Added in the previously zero-filled tail of VERSION. 0 = not available,
 // 1 = last scan command stop, 2 = last scan command start.
struct Version {
    char text[24];
    uint8_t reset_reason, le_scan_state;
    uint16_t le_adv_per_s;
};
struct Event {
    uint32_t seq, uptime_ms;
    uint16_t handle;
    uint8_t code, stage;
    int16_t status;
    uint16_t detail, vid, pid;
};
#pragma pack(pop)
static_assert(sizeof(Frame) == 32 && sizeof(Status) == 28 && sizeof(Name) == 28);
static_assert(sizeof(Event) <= 28 && sizeof(Version) <= 28);
template<typename T> Frame make(Kind kind, const T& data) {
    static_assert(sizeof(T) <= sizeof(Frame::data));
    Frame frame{};
    frame.kind = kind;
    std::memcpy(frame.data, &data, sizeof(T));
    return frame;
}
template<typename T> T get(const Frame& frame) {
    static_assert(sizeof(T) <= sizeof(Frame::data));
    T data{};
    std::memcpy(&data, frame.data, sizeof(T));
    return data;
}
}
