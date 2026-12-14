# Match project 04's LVGL 9.3 source set and use the CM7 display port.
LVGL_ROOT := ../../CM7/Middlewares_User/LVGL
LVGL_DIR := $(LVGL_ROOT)/GUI/lvgl
LVGL_SRC := $(LVGL_DIR)/src

# Only the library sources are scanned. Board drivers live in CM7/BSP.
LVGL_SOURCES := $(wildcard $(LVGL_SRC)/*.c $(LVGL_SRC)/*/*.c \
                           $(LVGL_SRC)/*/*/*.c $(LVGL_SRC)/*/*/*/*.c)
LVGL_SOURCES := $(filter-out $(LVGL_SRC)/drivers/% $(LVGL_SRC)/draw/nxp/% \
                             $(LVGL_SRC)/draw/vg_lite/%,$(LVGL_SOURCES))

C_SOURCES += $(LVGL_SOURCES) ../../CM7/BSP/LVGL/lv_port_disp.c \
             ../../CM7/BSP/LVGL/lv_port_indev.c
C_INCLUDES += -I"$(abspath $(LVGL_DIR))" -I../../CM7/BSP/LVGL
