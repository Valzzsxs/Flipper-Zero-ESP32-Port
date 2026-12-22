#include "storage.h"
#include <driver/sdspi_host.h>
#include <driver/spi_master.h>
#include <esp_vfs_fat.h>
#include <boards/board.h>
#include <sdmmc_cmd.h>

_Static_assert(BOARD_SD_SPI_HOST == SPI2_HOST && BOARD_LCD_SPI_HOST == SPI3_HOST,
               "Do not reuse the M5GFX SPI host for microSD");

static sdmmc_card_t* card;
static bool spi_ready;

bool adv_sd_mount(void) {
    if(card) return true;
    if(!spi_ready) {
        const spi_bus_config_t bus = {
            .mosi_io_num = BOARD_PIN_SD_MOSI,
            .miso_io_num = BOARD_PIN_SD_MISO,
            .sclk_io_num = BOARD_PIN_SD_SCLK,
            .quadwp_io_num = -1,
            .quadhd_io_num = -1,
            .max_transfer_sz = 4096,
        };
        if(spi_bus_initialize(BOARD_SD_SPI_HOST, &bus, SPI_DMA_CH_AUTO) != ESP_OK)
            return false;
        spi_ready = true;
    }

    sdmmc_host_t host = SDSPI_HOST_DEFAULT();
    host.slot = BOARD_SD_SPI_HOST;
    host.max_freq_khz = 10000;
    sdspi_device_config_t slot = SDSPI_DEVICE_CONFIG_DEFAULT();
    slot.host_id = BOARD_SD_SPI_HOST;
    slot.gpio_cs = BOARD_PIN_SD_CS;
    const esp_vfs_fat_sdmmc_mount_config_t mount = {
        .format_if_mount_failed = false,
        .max_files = 3,
        .allocation_unit_size = 0,
    };
    sdmmc_card_t* mounted = NULL;
    if(esp_vfs_fat_sdspi_mount(ADV_SD_ROOT, &host, &slot, &mount, &mounted) != ESP_OK)
        return false;
    card = mounted;
    return true;
}

void adv_sd_unmount(void) {
    if(card && esp_vfs_fat_sdcard_unmount(ADV_SD_ROOT, card) == ESP_OK) card = NULL;
}
