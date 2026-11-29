#include <Arduino.h>
#include <esp_display_panel.hpp>

#include <lvgl.h>
#include "lvgl_v8_port.h"
#include "autoscan_ui.h"

using namespace esp_panel::drivers;
using namespace esp_panel::board;

/**
 * To use the built-in examples and demos of LVGL uncomment the includes below respectively.
 */
 // #include "autoscan_ui.h"
 // #include <examples/lv_examples.h>

void setup()
{
    String title = "LVGL porting example";

    Serial.begin(115200);

    Serial.println("Initializing board");
    Board *board = new Board();
    board->init();

    #if LVGL_PORT_AVOID_TEARING_MODE
    auto lcd = board->getLCD();
    // When avoid tearing function is enabled, the frame buffer number should be set in the board driver
    lcd->configFrameBufferNumber(LVGL_PORT_DISP_BUFFER_NUM);
#if ESP_PANEL_DRIVERS_BUS_ENABLE_RGB && CONFIG_IDF_TARGET_ESP32S3
    auto lcd_bus = lcd->getBus();
    /**
     * As the anti-tearing feature typically consumes more PSRAM bandwidth, for the ESP32-S3, we need to utilize the
     * "bounce buffer" functionality to enhance the RGB data bandwidth.
     * This feature will consume `bounce_buffer_size * bytes_per_pixel * 2` of SRAM memory.
     */
    if (lcd_bus->getBasicAttributes().type == ESP_PANEL_BUS_TYPE_RGB) {
        static_cast<BusRGB *>(lcd_bus)->configRGB_BounceBufferSize(lcd->getFrameWidth() * 10);
    }
#endif
#endif
    assert(board->begin());

    Serial.println("Initializing LVGL");
        if (board->getTouch() == nullptr) {
        Serial.println("ERROR: GT911 touchscreen unavailable");
    } else {
        Serial.println("GT911 touchscreen detected");
    }

    if (!lvgl_port_init(board->getLCD(), board->getTouch())) {
        Serial.println("ERROR: LVGL initialization failed");
        while (true) {
            delay(1000);
        }
    }

    Serial.println("LVGL initialization PASS");

    
    Serial.println("Starting AUTO-SCAN X1");

    lvgl_port_lock(-1);
    AutoScan::setExpander(
        static_cast<esp_expander::CH422G*>(
            board->getIO_Expander()->getBase()
        )
    );

    AutoScan::begin();
    lvgl_port_unlock();

    Serial.println("AUTO-SCAN X1 READY");
}

void loop() {
    delay(1000);
}


