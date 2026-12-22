#pragma once
// Szybkość SPI ekranów ustawiana w czasie działania (TFT_eSPI używa SPI_FREQUENCY przy każdej transakcji).
#ifdef __cplusplus
#include <stdint.h>
extern uint32_t panda_spi_hz;
#endif
