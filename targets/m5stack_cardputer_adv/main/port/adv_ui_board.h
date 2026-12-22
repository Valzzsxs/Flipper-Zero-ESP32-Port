#pragma once
#include <boards/board_m5stack_cardputer_adv.h>

// Only the standalone desktop uses M5GFX. Its Cardputer-Adv profile owns
// SPI3, so reserve SPI2 for the removable card, keeping the same GPIOs.
#undef BOARD_LCD_SPI_HOST
#undef BOARD_SD_SPI_HOST
#define BOARD_LCD_SPI_HOST SPI3_HOST
#define BOARD_SD_SPI_HOST SPI2_HOST
