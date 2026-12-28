#ifndef _XBOX_ONE_HOST_H_
#define _XBOX_ONE_HOST_H_

#include <array>
#include <cstdint>
#include <memory>

#include "Board/Config.h"
#include "Descriptors/XboxOne.h"
#include "USBHost/HostDriver/HostDriver.h"

class XboxOneHost : public HostDriver
{
public:
    XboxOneHost(uint8_t idx)
        : HostDriver(idx) {}
#if (OGXM_BOARD == RP2350_USB_A)
    ~XboxOneHost() override;
#endif

    void initialize(Gamepad& gamepad, uint8_t address, uint8_t instance, const uint8_t* report_desc, uint16_t desc_len) override;
    void process_report(Gamepad& gamepad, uint8_t address, uint8_t instance, const uint8_t* report, uint16_t len) override;
    bool send_feedback(Gamepad& gamepad, uint8_t address, uint8_t instance) override;

private:
    void emit_pad_in(Gamepad& gamepad, uint8_t guide_pressed);
    void cancel_guide_orphan();
    void schedule_guide_orphan_clear(Gamepad& gamepad);

    XboxOne::InReport prev_in_report_;
    std::array<uint8_t, 32> prev_arcade_report_{};
    uint16_t prev_arcade_len_{0};
    bool gip_arcade_stick_{false};
    uint8_t guide_pressed_{0};
    uint32_t last_guide_07_ms_{0};
#if (OGXM_BOARD == RP2350_USB_A)
    uint32_t startup_task_id_{0};
    std::shared_ptr<uint8_t> usb_lifetime_{std::make_shared<uint8_t>(0)};
#endif
    uint32_t guide_orphan_task_id_{0};
    uint8_t guide_orphan_gen_{0};
};

#endif // _XBOX_ONE_HOST_H_
