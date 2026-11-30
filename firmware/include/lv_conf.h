#ifndef LV_CONF_H
#define LV_CONF_H

/* Display */
#define LV_COLOR_DEPTH 16
#define LV_COLOR_16_SWAP 0

/* Memory */
#define LV_MEM_CUSTOM 0
#define LV_MEM_SIZE (48U * 1024U)

/* Timing */
#define LV_DISP_DEF_REFR_PERIOD 30
#define LV_INDEV_DEF_READ_PERIOD 30
#define LV_TICK_CUSTOM 0

/* Logging */
#define LV_USE_LOG 0

/* Debug */
#define LV_USE_ASSERT_NULL 1
#define LV_USE_ASSERT_MALLOC 1

/* Built-in fonts */
#define LV_FONT_MONTSERRAT_12 1   /* dashboard: date */
#define LV_FONT_MONTSERRAT_14 1
#define LV_FONT_MONTSERRAT_36 1   /* dashboard: clock */
#define LV_FONT_MONTSERRAT_16 1
#define LV_FONT_MONTSERRAT_20 1
#define LV_FONT_MONTSERRAT_24 0

#define LV_FONT_DEFAULT &lv_font_montserrat_14

/* Widgets and layouts */
#define LV_USE_ARC 1
#define LV_USE_BAR 1
#define LV_USE_LABEL 1
#define LV_USE_LINE 1
#define LV_USE_FLEX 1
#define LV_USE_GRID 1

/* Themes */
#define LV_USE_THEME_DEFAULT 1
#define LV_THEME_DEFAULT_DARK 1
#define LV_THEME_DEFAULT_GROW 1

/* Disable unnecessary features */
#define LV_USE_FILESYSTEM 0
#define LV_USE_GPU 0
#define LV_USE_MONKEY 0
#define LV_USE_DEMO_WIDGETS 0
#define LV_USE_DEMO_BENCHMARK 0

#endif
