# Only pull in the Furi components used by the local desktop. No FAM registry
# or third-party hardware modules are required to boot this profile.
get_filename_component(c "${CMAKE_CURRENT_LIST_DIR}/../../../components" ABSOLUTE)
file(GLOB graphics "${c}/u8g2/*.c")

idf_component_register(
    SRCS
        "main.c" "keyboard.c" "keys.c" "storage.c" "browser.c" "ui.c" "runtime.c"
        "${c}/furi/core/furi_string.c"
        "${c}/furi/core/timer.c"
        "${c}/furi_hal/furi_hal_display.c"
        "${c}/furi_hal/furi_hal_resources.c"
        "${c}/furi_hal/furi_hal_spi_bus.c"
        "${c}/toolbox/compress.c"
        "${c}/heatshrink/heatshrink_decoder.c"
        "${c}/heatshrink/heatshrink_encoder.c"
        "${c}/assets/assets_icons.c"
        "${c}/gui/canvas.c"
        "${c}/gui/elements.c"
        "${c}/gui/icon.c"
        "${c}/gui/icon_animation.c"
        "${c}/gui/view.c"
        "${c}/gui/modules/submenu.c"
        ${graphics}
    PRIV_INCLUDE_DIRS
        "." "port" "${c}/input" "${c}/furi" "${c}/furi/core"
        "${c}/furi_hal" "${c}/toolbox" "${c}/heatshrink"
        "${c}/mlib" "${c}/u8g2" "${c}/gui" "${c}/assets"
    PRIV_REQUIRES esp_lcd esp_driver_gpio esp_driver_i2c esp_driver_spi
        esp_driver_sdspi esp_driver_ledc esp_timer fatfs sdmmc esp_system
)
target_compile_definitions(${COMPONENT_LIB} PRIVATE BOARD_INCLUDE=\"boards/board_m5stack_cardputer_adv.h\")
