#include "Board/Config.h"

static_assert(OGXM_BOARD == ESP32_BLUEPAD32_I2C);
static_assert(MAX_GAMEPADS == 1);
static_assert(I2C_BAUDRATE == 400000);
#if defined(CONFIG_OGXM_DYNAMIGHT_DVD_DONGLE)
static_assert(I2C_SDA_PIN == 6 && I2C_SCL_PIN == 7);
static_assert(UART0_TX_PIN == 12 && UART0_RX_PIN == 13);
static_assert(MODE_SEL_PIN == 3 && ESP_PROG_PIN == 15 && ESP_RST_PIN == 8);
#else
static_assert(I2C_SDA_PIN == 18 && I2C_SCL_PIN == 19);
static_assert(UART0_TX_PIN == 16 && UART0_RX_PIN == 17);
static_assert(MODE_SEL_PIN == 21 && ESP_PROG_PIN == 20 && ESP_RST_PIN == 8);
#endif
int main() {}
