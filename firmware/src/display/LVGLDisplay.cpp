#include "LVGLDisplay.h"

ST7789* LVGLDisplay::display = nullptr;

lv_disp_draw_buf_t LVGLDisplay::drawBuffer;
lv_color_t LVGLDisplay::buffer1[240 * 20];

void LVGLDisplay::begin(ST7789& lcd) {
    display = &lcd;

    lv_init();

	lv_disp_draw_buf_init(
	    &drawBuffer,
	    buffer1,
	    nullptr,
	    240 * 20
	);

    static lv_disp_drv_t driver;

    lv_disp_drv_init(&driver);

    driver.hor_res = 240;
    driver.ver_res = 240;

    driver.draw_buf = &drawBuffer;
    driver.flush_cb = flushCallback;

    lv_disp_drv_register(&driver);

    lastTick = millis();
}


void LVGLDisplay::flushCallback(
    lv_disp_drv_t* driver,
    const lv_area_t* area,
    lv_color_t* colorMap
) {
    int16_t width = area->x2 - area->x1 + 1;
    int16_t height = area->y2 - area->y1 + 1;

	display->drawRGB565Area(
	    area->x1,
	    area->y1,
	    width,
	    height,
	    reinterpret_cast<const uint16_t*>(colorMap)
	);

    lv_disp_flush_ready(driver);
}


void LVGLDisplay::update() {
    unsigned long now = millis();

    lv_tick_inc(now - lastTick);
    lastTick = now;

    lv_timer_handler();
}