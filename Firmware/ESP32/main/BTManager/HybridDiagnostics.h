#pragma once
#if defined(OGXM_DYNAMIGHT_DVD_DONGLE)
#include "uni.h"
#include "I2CDriver/I2CDriver.h"
namespace hybrid_diag {
void connected(uni_hid_device_t* device);
void ready(uni_hid_device_t* device);
void disconnected(uni_hid_device_t* device);
void battery(uni_hid_device_t* device, uint8_t level);
void publish(I2CDriver& driver);
}
#endif
