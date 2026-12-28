#ifndef _XBOX360_WIRED_HOST_H_
#define _XBOX360_WIRED_HOST_H_

#include <cstdint>
#include <memory>

#include "Board/Config.h"
#include "Descriptors/XInput.h"
#include "USBHost/HostDriver/HostDriver.h"

class Xbox360Host : public HostDriver
{
public:
    Xbox360Host(uint8_t idx)
        : HostDriver(idx) {}
#if (OGXM_BOARD == RP2350_USB_A)
    ~Xbox360Host() override;
#endif

    void initialize(Gamepad& gamepad, uint8_t address, uint8_t instance, const uint8_t* report_desc, uint16_t desc_len) override;
    void process_report(Gamepad& gamepad, uint8_t address, uint8_t instance, const uint8_t* report, uint16_t len) override;
    bool send_feedback(Gamepad& gamepad, uint8_t address, uint8_t instance) override;

private:
#if (OGXM_BOARD == RP2350_USB_A)
    std::shared_ptr<uint8_t> usb_lifetime_{std::make_shared<uint8_t>(0)};
#endif
    uint32_t tid_keepalive_{0};
    XInput::InReport prev_in_report_;
};

#endif // _XBOX360_WIRED_HOST_H_