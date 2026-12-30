#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <freertos/timers.h>
#include <driver/gpio.h>
#include <esp_log.h>

#include "I2CDriver/I2CDriver.h"

I2CDriver::~I2CDriver()
{
    i2c_driver_delete(i2c_port_);
}

void I2CDriver::initialize_i2c(i2c_port_t i2c_port, gpio_num_t sda, gpio_num_t scl, uint32_t clk_speed)
{
    if (initialized_)
    {
        return;
    }

    i2c_port_ = i2c_port;

    i2c_config_t conf;
    std::memset(&conf, 0, sizeof(i2c_config_t));

    conf.mode = I2C_MODE_MASTER;
    conf.sda_io_num = sda;
    conf.scl_io_num = scl;
    conf.sda_pullup_en = GPIO_PULLUP_ENABLE;
    conf.scl_pullup_en = GPIO_PULLUP_ENABLE;
    conf.master.clk_speed = clk_speed;

    i2c_param_config(i2c_port_, &conf);
    i2c_driver_install(i2c_port_, conf.mode, 0, 0, 0);

    initialized_ = true;
}

void I2CDriver::run_tasks()
{
    std::function<void()> task;

    while (true)
    {   
        while (task_queue_.pop(task))
        {
            task();
        }

        vTaskDelay(1);
    }
}

void I2CDriver::write_packet(uint8_t address, const PacketIn& data_in) 
{
    task_queue_.push([this, address, data_in]() 
    {
        i2c_write_blocking(address, reinterpret_cast<const uint8_t*>(&data_in), sizeof(PacketIn));
    });
}

void I2CDriver::read_packet(uint8_t address, std::function<void(const PacketOut&)> callback) 
{
    task_queue_.push([this, address, callback]() 
    {
        PacketOut data_out;
        if (i2c_read_blocking(address, reinterpret_cast<uint8_t*>(&data_out), sizeof(PacketOut)) == ESP_OK)
        {
            callback(data_out);
        }
    });
}
#if defined(OGXM_DYNAMIGHT_DVD_DONGLE)
#include "Board/ExtRgb.h"
void I2CDriver::request_mode(DeviceDriverType mode) {
    PacketIn request;
    request.packet_id = PacketID::REQUEST_DRIVER;
    request.device_driver = mode;
    task_queue_.push([request]() {
        // Retry transient bus failures only for this explicit request. Never
        // replay a saved ESP32 mode periodically or after reboot.
        for (unsigned attempt = 0; attempt < 3; ++attempt) {
            if (i2c_write_blocking(0x01, reinterpret_cast<const uint8_t*>(&request), sizeof(request)) == ESP_OK) return;
        }
        ESP_LOGW("I2CDriver", "Mode request write failed; repeat the selection");
    });
}

void I2CDriver::query_mode(std::function<void(DeviceDriverType)> callback) {
    // A single queue entry prevents a pad/LED packet splitting the exchange.
    task_queue_.try_push([callback]() {
        PacketIn request;
        request.packet_id = PacketID::QUERY_DRIVER;
        PacketOut reply;
        if (i2c_write_blocking(0x01, reinterpret_cast<const uint8_t*>(&request), sizeof(request)) == ESP_OK &&
            i2c_read_blocking(0x01, reinterpret_cast<uint8_t*>(&reply), sizeof(reply)) == ESP_OK &&
            reply.packet_len == sizeof(reply) && reply.packet_id == PacketID::QUERY_DRIVER && reply.index == 0) {
            callback(static_cast<DeviceDriverType>(reply.reserved[0]));
        }
    });
}

bool I2CDriver::write_diagnostic(const hybrid_wire::Frame& frame) {
    return task_queue_.try_push([this, frame]() {
        i2c_write_blocking(0x01, reinterpret_cast<const uint8_t*>(&frame), sizeof(frame));
    });
}
void I2CDriver::exchange_rgb(uint8_t address, bool connected) {
    // One queue entry so unrelated I2C writes cannot split the exchange.
    task_queue_.push([this, address, connected]() {
        PacketIn request;
        request.packet_id = PacketID::RGB_STATUS;
        request.dpad = connected ? 1 : 0;
        PacketOut response;
        if (i2c_write_blocking(address, reinterpret_cast<const uint8_t*>(&request), sizeof(request)) == ESP_OK &&
            i2c_read_blocking(address, reinterpret_cast<uint8_t*>(&response), sizeof(response)) == ESP_OK &&
            response.packet_len == sizeof(response) && response.packet_id == PacketID::GET_PAD) {
            ext_rgb::set(response.reserved[0], response.reserved[1], response.reserved[2]);
        } else {
            ext_rgb::set(0, 0, 0);
        }
    });
}
#endif
