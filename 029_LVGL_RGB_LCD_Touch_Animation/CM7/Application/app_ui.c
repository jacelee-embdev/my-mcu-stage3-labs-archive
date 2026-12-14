/*******************************************************************************
 * Project licensing is documented in the root LICENSE file.
 *
 * @file app_ui.c
 *
 * @par dependencies
 * - app_ui.h
 * - stddef.h
 * - stdint.h
 *
 * @author Unknown
 *
 * @par Organized by
 * Jace | Development Dept. | JesMicro
 *
 * @brief Control two independent animations from the home and detail pages.
 *
 * Processing flow:
 *
 * Create the controls under one parent and bind the frame timer.
 * Delete the parent and release the timer on teardown or setup failure.
 * Keep the two effects alive while switching between pages.
 * Advance their phases from elapsed time and draw only visible previews.
 *
 * @version v1.0 2026-12-14
 *
 * @note 1 tab == 4 spaces!
 *
 ******************************************************************************/

/********************************** Includes **********************************/

#include "app_ui.h"                /* Module header                           */

#include <stddef.h>                /* C standard library                      */
#include <stdint.h>

/********************************** Includes **********************************/

/*********************************** Defines **********************************/

#define UI_PAPER       (0xEFF3F8U)  /* Page background.                       */
#define UI_WHITE       (0xFFFFFFU)  /* Panel background.                      */
#define UI_INK         (0x192C42U)  /* Primary text.                          */
#define UI_MUTED       (0x576A80U)  /* Secondary text.                        */
#define UI_BLUE        (0x2477ECU)  /* Ball accent.                           */
#define UI_AMBER       (0xFFA122U)  /* Lamp accent.                           */
#define UI_RULE        (0xDEE6F0U)  /* Divider and slider track.              */
#define UI_CYCLE_UNITS    (30000U)  /* Tenths of a millisecond per cycle.     */
#define UI_FRAME_MS          (33U)  /* Minimum frame interval in ms.          */
#define UI_SPEED_MIN           (5)  /* Minimum speed in tenths.               */
#define UI_SPEED_MAX          (20)  /* Maximum speed in tenths.               */

typedef struct
{
    /******************* Effect settings ******************/
    const char    *p_title;  /* Display name.                                 */
    const char *p_modes[2];  /* Primary and alternate mode captions.          */
    uint32_t         color;  /* Accent color in RGB888.                       */
    uint32_t           ink;  /* Text color in RGB888.                         */
    uint32_t         phase;  /* Current position within one cycle.            */
    uint32_t         speed;  /* Playback rate in tenths.                      */
    bool           running;  /* True while enabled.                           */
    bool         alternate;  /* Linear motion or steady light.                */

    /******************** Owned widgets *******************/
    lv_obj_t       *p_card;  /* Home card or detail preview panel.            */
    lv_obj_t    *p_heading;  /* Title and navigation chevron.                 */
    lv_obj_t    *p_preview;  /* Custom drawing surface.                       */
    lv_obj_t        *p_row;  /* Interactive status row.                       */
    lv_obj_t      *p_state;  /* Current status caption.                       */
    lv_obj_t     *p_switch;  /* Enable switch.                                */
} app_ui_effect_t;  /* One effect and its reusable controls */

static app_ui_effect_t sg_ball =
{
    .p_title =         "轨迹小球",
    .p_modes =   {"环绕", "往返"},
    .color   =            UI_BLUE,
    .ink     =          0x155CC8U,
    .phase   =             26100U,
    .speed   =                10U
};

static app_ui_effect_t sg_lamp =
{
    .p_title =           "呼吸灯",
    .p_modes =   {"呼吸", "常亮"},
    .color   =           UI_AMBER,
    .ink     =          0x995000U,
    .phase   =             10500U,
    .speed   =                10U
};

/* A null selection denotes the home page. */
static app_ui_effect_t *sg_p_selected;
static lv_timer_t         *sg_p_frame;
static uint32_t          sg_last_tick;

static lv_obj_t      *sg_p_root;
static lv_obj_t      *sg_p_mark;
static lv_obj_t     *sg_p_title;
static lv_obj_t      *sg_p_back;
static lv_obj_t      *sg_p_stop;
static lv_obj_t  *sg_p_settings;
static lv_obj_t  *sg_p_category;
static lv_obj_t      *sg_p_rate;
static lv_obj_t    *sg_p_slider;
static lv_obj_t *sg_p_choice[2];

/*********************************** Defines **********************************/

/**************************** Function Definitions ****************************/

/**
 * @brief Accept only the two effect objects owned by this module.
 *
 * @param[in] p_effect : Ball or lamp state owned by this module.
 *
 * @return True for a recognized effect address.
 */
static bool AppUI_IsEffect(const app_ui_effect_t * const p_effect)
{
    return (&sg_ball == p_effect || &sg_lamp == p_effect);
}

/**
 * @brief Create a non-scrolling surface without theme padding or borders.
 *
 * @param[in,out] p_parent : Existing parent widget.
 * @param[in]     x        : Horizontal position in pixels.
 * @param[in]     y        : Vertical position in pixels.
 * @param[in]     w        : Width in pixels.
 * @param[in]     h        : Height in pixels.
 * @param[in]     color    : Drawing color.
 * @param[in]     radius   : Radius in pixels.
 *
 * @return New widget, or NULL on invalid input or allocation failure.
 */
static lv_obj_t *AppUI_Box(
                                                lv_obj_t       * const p_parent,
                                                const int                     x,
                                                const int                     y,
                                                const int                     w,
                                                const int                     h,
                                                const uint32_t            color,
                                                const int                radius
                                                                               )
{
    if (NULL == p_parent || x < 0 || y < 0 || w <= 0 || h <= 0 ||
        color > UI_WHITE || radius < 0 || radius > w / 2 || radius > h / 2)
    {
        return NULL;
    }

    lv_obj_t * const p_box = lv_obj_create(p_parent);

    if (NULL == p_box)
    {
        return NULL;
    }

    lv_obj_remove_style_all(p_box);
    lv_obj_remove_flag(p_box, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_pos(p_box, x, y);
    lv_obj_set_size(p_box, w, h);
    lv_obj_set_style_bg_color(p_box, lv_color_hex(color), 0U);
    lv_obj_set_style_bg_opa(p_box, LV_OPA_COVER, 0U);
    lv_obj_set_style_radius(p_box, radius, 0U);
    return p_box;
}

/**
 * @brief Place a caption that passes pointer events to its parent.
 *
 * @param[in,out] p_parent : Existing parent widget.
 * @param[in]     p_text   : UTF-8 text copied by the label.
 * @param[in]     p_font   : Font valid for the lifetime of the label.
 * @param[in]     color    : Drawing color.
 * @param[in]     x        : Horizontal position in pixels.
 * @param[in]     y        : Vertical position in pixels.
 *
 * @return New widget, or NULL on invalid input or allocation failure.
 */
static lv_obj_t *AppUI_Label(
                                               lv_obj_t        * const p_parent,
                                               const char      * const   p_text,
                                               const lv_font_t * const   p_font,
                                               const uint32_t             color,
                                               const int                      x,
                                               const int                      y
                                                                               )
{
    if (NULL == p_parent || NULL == p_text || NULL == p_font ||
        color > UI_WHITE || x < 0 || y < 0)
    {
        return NULL;
    }

    lv_obj_t * const p_label = lv_label_create(p_parent);

    if (NULL == p_label)
    {
        return NULL;
    }

    lv_obj_remove_flag(p_label, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_style_text_font(p_label, p_font, 0U);
    lv_obj_set_style_text_color(p_label, lv_color_hex(color), 0U);
    lv_label_set_text(p_label, p_text);
    lv_obj_set_pos(p_label, x, y);
    return p_label;
}

/**
 * @brief Make an entire surface respond to one tap.
 *
 * @param[in,out] p_obj       : Widget that receives the tap.
 * @param[in]     pf_callback : Handler invoked by LVGL on a tap.
 * @param[in]     p_data      : Effect passed to the handler, or NULL.
 *
 * @retval  0 The requested controls or binding are ready.
 * @retval -1 A required argument is invalid.
 * @retval -2 LVGL could not create a widget or event binding.
 */
static int AppUI_OnTap(
                                        lv_obj_t            * const       p_obj,
                                        const lv_event_cb_t         pf_callback,
                                        app_ui_effect_t     * const      p_data
                                                                               )
{
    if (NULL == p_obj || NULL == pf_callback ||
        (NULL != p_data && !AppUI_IsEffect(p_data)))
    {
        return -1;
    }

    if (NULL == lv_obj_add_event_cb(p_obj, pf_callback, LV_EVENT_CLICKED,
                                    p_data))
    {
        return -2;
    }
    lv_obj_add_flag(p_obj, LV_OBJ_FLAG_CLICKABLE);
    return 0;
}

/**
 * @brief Draw a solid disc or a two-pixel orbit.
 *
 * @param[in,out] p_layer : Current LVGL drawing layer.
 * @param[in]     x       : Horizontal position in pixels.
 * @param[in]     y       : Vertical position in pixels.
 * @param[in]     radius  : Radius in pixels.
 * @param[in]     color   : Drawing color.
 * @param[in]     ring    : True draws only the outline.
 */
static void AppUI_Circle(
                                               lv_layer_t       * const p_layer,
                                               const int                      x,
                                               const int                      y,
                                               const int                 radius,
                                               const lv_color_t           color,
                                               const bool                  ring
                                                                               )
{
    if (NULL == p_layer || radius <= 0 || x < radius || y < radius)
    {
        return;
    }

    lv_draw_rect_dsc_t circle = {0};

    const lv_area_t bounds =
    {
        x - radius, y - radius, x + radius - 1, y + radius - 1
    };

    lv_draw_rect_dsc_init(&circle);
    circle.radius   = LV_RADIUS_CIRCLE;
    circle.bg_color =            color;
    if (ring)
    {
        circle.bg_opa       = LV_OPA_TRANSP;
        circle.border_color =         color;
        circle.border_width =             2;
    }
    lv_draw_rect(p_layer, &circle, &bounds);
}

/**
 * @brief Draw a round-ended segment for the lamp and the linear track.
 *
 * @param[in,out] p_layer : Current LVGL drawing layer.
 * @param[in]     x1      : Starting X coordinate in pixels.
 * @param[in]     y1      : Starting Y coordinate in pixels.
 * @param[in]     x2      : Ending X coordinate in pixels.
 * @param[in]     y2      : Ending Y coordinate in pixels.
 * @param[in]     width   : Stroke width in pixels.
 * @param[in]     color   : Drawing color.
 */
static void AppUI_Line(
                                               lv_layer_t       * const p_layer,
                                               const int                     x1,
                                               const int                     y1,
                                               const int                     x2,
                                               const int                     y2,
                                               const int                  width,
                                               const lv_color_t           color
                                                                               )
{
    if (NULL == p_layer || width <= 0 || x1 < 0 || y1 < 0 ||
        x2 < 0 || y2 < 0)
    {
        return;
    }

    lv_draw_line_dsc_t line = {0};

    lv_draw_line_dsc_init(&line);
    line.p1          = (lv_point_precise_t){x1, y1};
    line.p2          = (lv_point_precise_t){x2, y2};
    line.width       =                        width;
    line.color       =                        color;
    line.round_start =                           1U;
    line.round_end   =                           1U;
    lv_draw_line(p_layer, &line);
}

/**
 * @brief Draw the head and its seven trailing positions, oldest first.
 *
 * @param[in,out] p_layer : Current LVGL drawing layer.
 * @param[in]     x       : Horizontal position in pixels.
 * @param[in]     y       : Vertical position in pixels.
 * @param[in]     radius  : Radius in pixels.
 */
static void AppUI_DrawBall(
                                                     lv_layer_t * const p_layer,
                                                     const int                x,
                                                     const int                y,
                                                     const int           radius
                                                                               )
{
    if (NULL == p_layer || radius <= 0 || x < radius || y < radius)
    {
        return;
    }

    /************** 1. Draw the selected path *************/
    const lv_color_t blue   =                        lv_color_hex(UI_BLUE);
    const lv_color_t track  =    lv_color_mix(blue, lv_color_white(), 85U);
    const int        angle  = (int)(sg_ball.phase * 360U / UI_CYCLE_UNITS);
    const int        travel =             sg_ball.alternate ? 125 : radius;
    const int        size   =                            radius * 19 / 100;

    if (sg_ball.alternate)
    {
        AppUI_Line(p_layer, x - travel, y, x + travel, y, 2, track);
    }
    else
    {
        AppUI_Circle(p_layer, x, y, radius, track, true);
        AppUI_Circle(p_layer, x, y, 4, blue, false);
    }

    /************* 2. Paint the trail and head ************/
    for (int i = 7; i >= 0; i--)
    {
        const int16_t a  =                 (int16_t)(angle + 360 - 10 * i);
        const int     px = x + travel * lv_trigo_cos(a) / LV_TRIGO_SIN_MAX;

        const int py = sg_ball.alternate ? y :
                       y + travel * lv_trigo_sin(a) / LV_TRIGO_SIN_MAX;

        if (0 == i)
        {
            AppUI_Circle(p_layer, px, py, size * 10 / 7,
                         lv_color_mix(blue, lv_color_white(), 38U), false);
        }
        const uint8_t alpha = (0 == i) ? 255U : (uint8_t)(205 - 24 * i);
        AppUI_Circle(p_layer, px, py, size * (10 - i) / 10,
                     lv_color_mix(blue, lv_color_white(), alpha), false);
    }
}

/**
 * @brief Render the light, concentric glow and a scaled bulb outline.
 *
 * @param[in,out] p_layer : Current LVGL drawing layer.
 * @param[in]     x       : Horizontal position in pixels.
 * @param[in]     y       : Vertical position in pixels.
 * @param[in]     radius  : Radius in pixels.
 */
static void AppUI_DrawLamp(
                                                     lv_layer_t * const p_layer,
                                                     const int                x,
                                                     const int                y,
                                                     const int           radius
                                                                               )
{
    static const lv_point_t s_bulb[] =
    {
        {-5, 8}, {-6, 5}, {-10, 0}, {-11, -5}, {-10, -10}, {-6, -14},
        {0, -16}, {6, -14}, {10, -10}, {11, -5}, {10, 0}, {6, 5}, {5, 8}
    };

    if (NULL == p_layer || radius <= 0 || x < radius || y < radius)
    {
        return;
    }

    /******* 1. Compute brightness and draw the glow ******/
    const lv_color_t amber =                           lv_color_hex(UI_AMBER);
    const lv_color_t ring  =       lv_color_mix(amber, lv_color_white(), 70U);
    const int        width =                            (radius > 90) ? 4 : 3;
    const int16_t    angle = (int16_t)(sg_lamp.phase * 360U / UI_CYCLE_UNITS);
    uint8_t          light =                                             122U;

    if (sg_lamp.running)
    {
        light = sg_lamp.alternate ? 255U :
                (uint8_t)(148 - 102 * lv_trigo_cos(angle) / LV_TRIGO_SIN_MAX);
        for (int i = 10; i > 0; i--)
        {
            const uint8_t glow = (uint8_t)(light * (11 - i) / 28);
            AppUI_Circle(p_layer, x, y, radius * (10 + i) / 20,
                         lv_color_mix(amber, lv_color_white(), glow), false);
        }
    }

    /************* 2. Draw the rings and bulb *************/
    AppUI_Circle(p_layer, x, y, radius, ring, true);
    AppUI_Circle(p_layer, x, y, radius * 78 / 100, ring, true);
    AppUI_Circle(p_layer, x, y, radius / 2,
                 lv_color_mix(amber, lv_color_white(), light), false);

    const lv_color_t ink = lv_color_mix(lv_color_hex(0x542800U),
                                        lv_color_white(), 95U + light * 3 / 5);
    for (uint32_t i = 1U; i < sizeof(s_bulb) / sizeof(s_bulb[0]); i++)
    {
        AppUI_Line(p_layer, x + s_bulb[i - 1U].x * radius / 80,
                   y + s_bulb[i - 1U].y * radius / 80,
                   x + s_bulb[i].x * radius / 80,
                   y + s_bulb[i].y * radius / 80, width, ink);
    }
    for (int i = 0; i < 2; i++)
    {
        const int half =      (5 - i * 2) * radius / 80;
        const int row  = y + (12 + 5 * i) * radius / 80;
        AppUI_Line(p_layer, x - half, row, x + half, row, width, ink);
    }
}

/**
 * @brief Paint within the current preview bounds using the LVGL draw layer.
 *
 * @param[in] p_event : LVGL event for the registered widget.
 */
static void AppUI_DrawPreview(lv_event_t * const p_event)
{
    if (NULL == p_event)
    {
        return;
    }

    const app_ui_effect_t * const p_effect = lv_event_get_user_data(p_event);
    lv_layer_t * const            p_layer  =     lv_event_get_layer(p_event);

    if (!AppUI_IsEffect(p_effect) || NULL == p_layer ||
        NULL == p_effect->p_preview ||
        p_effect->p_preview != lv_event_get_current_target(p_event))
    {
        return;
    }

    lv_area_t area = {0};

    lv_obj_get_coords(p_effect->p_preview, &area);
    const int x = (area.x1 + area.x2 + 1) / 2;
    const int y = (area.y1 + area.y2 + 1) / 2;

    if (&sg_ball == p_effect)
    {
        AppUI_DrawBall(p_layer, x, y, (NULL == sg_p_selected) ? 79 : 118);
    }
    else
    {
        AppUI_DrawLamp(p_layer, x, y, (NULL == sg_p_selected) ? 83 : 125);
    }
}

/**
 * @brief Update one phase even if the other effect is being configured.
 *
 * @param[in,out] p_effect : Ball or lamp state owned by this module.
 * @param[in]     elapsed  : Milliseconds since the last frame.
 */
static void AppUI_Advance(
                                               app_ui_effect_t * const p_effect,
                                               const uint32_t           elapsed
                                                                               )
{
    if (!AppUI_IsEffect(p_effect) || NULL == p_effect->p_preview ||
        !p_effect->running || 0U == elapsed ||
        (&sg_lamp == p_effect && p_effect->alternate))
    {
        return;
    }

    p_effect->phase = (p_effect->phase + elapsed * p_effect->speed) %
                      UI_CYCLE_UNITS;
    if (NULL == sg_p_selected || p_effect == sg_p_selected)
    {
        lv_obj_invalidate(p_effect->p_preview);
    }
}

/**
 * @brief Use elapsed milliseconds so missed frames do not slow motion.
 *
 * @param[in] p_timer : Active frame timer.
 */
static void AppUI_Frame(lv_timer_t * const p_timer)
{
    if (NULL == p_timer || p_timer != sg_p_frame)
    {
        return;
    }

    const uint32_t now     =      lv_tick_get();
    const uint32_t elapsed = now - sg_last_tick;

    sg_last_tick = now;
    AppUI_Advance(&sg_ball, elapsed);
    AppUI_Advance(&sg_lamp, elapsed);
}

/**
 * @brief Synchronize one switch and its caption on either page.
 *
 * @param[in,out] p_effect : Ball or lamp state owned by this module.
 * @param[in]     running  : True enables the effect.
 */
static void AppUI_SetRunning(
                                               app_ui_effect_t * const p_effect,
                                               const bool               running
                                                                               )
{
    if (!AppUI_IsEffect(p_effect) || NULL == p_effect->p_state ||
        NULL == p_effect->p_switch || NULL == p_effect->p_preview ||
        NULL == sg_p_stop)
    {
        return;
    }

    const bool  lamp    =     (&sg_lamp == p_effect);
    const char *p_state = lamp ? "已关闭" : "已暂停";

    p_effect->running = running;
    if (running)
    {
        p_state = (lamp && p_effect->alternate) ? "常亮中" : "运行中";
    }
    lv_label_set_text(p_effect->p_state, p_state);
    lv_obj_set_style_text_color(p_effect->p_state,
        lv_color_hex(running ? p_effect->ink : UI_MUTED), 0U);
    lv_obj_set_state(p_effect->p_switch, LV_STATE_CHECKED, running);
    lv_obj_set_state(sg_p_stop, LV_STATE_DISABLED,
                     !sg_ball.running && !sg_lamp.running);
    lv_obj_invalidate(p_effect->p_preview);
}

/**
 * @brief Show the rate without linking floating-point printf support.
 */
static void AppUI_UpdateRate(void)
{
    if (!AppUI_IsEffect(sg_p_selected) || NULL == sg_p_rate)
    {
        return;
    }

    if (&sg_lamp == sg_p_selected && sg_lamp.alternate)
    {
        lv_label_set_text(sg_p_rate, "—");
    }
    else
    {
        const unsigned int speed = sg_p_selected->speed;

        lv_label_set_text_fmt(sg_p_rate, "%u.%u×", speed / 10U, speed % 10U);
    }
    lv_obj_align(sg_p_rate, LV_ALIGN_TOP_RIGHT, -24, 111);
}

/**
 * @brief Bind the shared settings panel to the currently selected effect.
 */
static void AppUI_UpdateSettings(void)
{
    if (!AppUI_IsEffect(sg_p_selected) || NULL == sg_p_category ||
        NULL == sg_p_rate || NULL == sg_p_slider)
    {
        return;
    }

    /********** 1. Refresh speed and availability *********/
    const app_ui_effect_t * const p_effect =                 sg_p_selected;
    const bool                    lamp     =        (&sg_lamp == p_effect);
    const bool                    steady   =   lamp && p_effect->alternate;
    const lv_color_t              tone     = lv_color_hex(p_effect->color);
    const lv_color_t              ink      =   lv_color_hex(p_effect->ink);

    lv_label_set_text(sg_p_category, lamp ? "灯光模式" : "运动轨迹");
    lv_obj_set_style_text_color(sg_p_rate, ink, 0U);
    lv_obj_set_style_bg_color(sg_p_slider, tone, LV_PART_INDICATOR);
    lv_obj_set_style_bg_color(sg_p_slider, tone, LV_PART_KNOB);
    lv_slider_set_value(sg_p_slider, (int32_t)p_effect->speed, LV_ANIM_OFF);
    lv_obj_set_state(sg_p_slider, LV_STATE_DISABLED, steady);
    AppUI_UpdateRate();

    /*********** 2. Highlight the selected mode ***********/
    for (int i = 0; i < 2; i++)
    {
        lv_obj_t * const p_button = sg_p_choice[i];

        if (NULL == p_button)
        {
            return;
        }

        lv_obj_t * const p_label =   lv_obj_get_child(p_button, 0);
        const bool       active  = (i == (int)p_effect->alternate);

        const lv_color_t fill = active ?
            lv_color_mix(tone, lv_color_white(), 36U) : lv_color_hex(UI_PAPER);

        if (NULL == p_label)
        {
            return;
        }
        lv_label_set_text(p_label, p_effect->p_modes[i]);
        lv_obj_set_style_text_color(p_label, active ? ink :
                                    lv_color_hex(UI_INK), 0U);
        lv_obj_set_style_bg_color(p_button, fill, 0U);
        lv_obj_set_style_border_color(p_button, tone, 0U);
        lv_obj_set_style_border_width(p_button, active ? 1 : 0, 0U);
    }
}

/**
 * @brief Reuse the same preview and switch in both layouts.
 *
 * @param[in] p_effect : Ball or lamp state owned by this module.
 * @param[in] home_x   : Home card left edge in pixels.
 */
static void AppUI_LayoutCard(app_ui_effect_t * const p_effect, const int home_x)
{
    if (!AppUI_IsEffect(p_effect) || home_x < 0 ||
        NULL == p_effect->p_card || NULL == p_effect->p_row ||
        NULL == p_effect->p_heading || NULL == p_effect->p_preview)
    {
        return;
    }

    const bool detail =             (NULL != sg_p_selected);
    const bool hidden = detail && p_effect != sg_p_selected;

    lv_obj_set_flag(p_effect->p_card, LV_OBJ_FLAG_HIDDEN, hidden);
    lv_obj_set_flag(p_effect->p_row, LV_OBJ_FLAG_HIDDEN, hidden);
    if (hidden)
    {
        return;
    }

    lv_obj_set_flag(p_effect->p_heading, LV_OBJ_FLAG_HIDDEN, detail);
    lv_obj_set_flag(p_effect->p_card, LV_OBJ_FLAG_CLICKABLE, !detail);
    lv_obj_set_x(p_effect->p_card, detail ? 28 : home_x);
    lv_obj_set_width(p_effect->p_card, detail ? 382 : 362);
    lv_obj_set_pos(p_effect->p_preview, detail ? 31 : 21, detail ? 20 : 51);
    lv_obj_set_height(p_effect->p_preview, detail ? 312 : 212);
    lv_obj_set_pos(p_effect->p_row, detail ? 454 : home_x + 24,
                   detail ? 112 : 372);
    lv_obj_set_width(p_effect->p_row, detail ? 294 : 314);
    lv_obj_set_style_border_side(p_effect->p_row,
        detail ? LV_BORDER_SIDE_BOTTOM : LV_BORDER_SIDE_TOP, 0U);
    lv_obj_invalidate(p_effect->p_preview);
}

/**
 * @brief Open the selected card or return home without recreating widgets.
 *
 * @param[in] p_selected : Target effect, or NULL for the home page.
 */
static void AppUI_Show(app_ui_effect_t * const p_selected)
{
    if ((NULL != p_selected && !AppUI_IsEffect(p_selected)) ||
        NULL == sg_p_root)
    {
        return;
    }

    sg_p_selected = p_selected;
    const bool detail = (NULL != sg_p_selected);

    lv_obj_set_flag(sg_p_mark, LV_OBJ_FLAG_HIDDEN, detail);
    lv_obj_set_flag(sg_p_stop, LV_OBJ_FLAG_HIDDEN, detail);
    lv_obj_set_flag(sg_p_back, LV_OBJ_FLAG_HIDDEN, !detail);
    lv_obj_set_flag(sg_p_settings, LV_OBJ_FLAG_HIDDEN, !detail);
    lv_label_set_text(sg_p_title, detail ? sg_p_selected->p_title :
                      "动效实验室");
    lv_obj_set_x(sg_p_title, detail ? 131 : 86);
    AppUI_LayoutCard(&sg_ball, 28);
    AppUI_LayoutCard(&sg_lamp, 410);
    if (detail)
    {
        AppUI_UpdateSettings();
    }
}

/**
 * @brief Accept either a native switch change or a tap on its status row.
 *
 * @param[in] p_event : LVGL event for the registered widget.
 */
static void AppUI_Toggle(lv_event_t * const p_event)
{
    if (NULL == p_event)
    {
        return;
    }

    app_ui_effect_t * const p_effect = lv_event_get_user_data(p_event);

    if (!AppUI_IsEffect(p_effect) || NULL == p_effect->p_switch)
    {
        return;
    }

    const bool changed = (LV_EVENT_VALUE_CHANGED == lv_event_get_code(p_event));
    const bool running = changed ?
        lv_obj_has_state(p_effect->p_switch, LV_STATE_CHECKED) :
        !p_effect->running;

    AppUI_SetRunning(p_effect, running);
}

/**
 * @brief Pause both animations without resetting their positions.
 *
 * @param[in] p_event : LVGL event for the registered widget.
 */
static void AppUI_Stop(lv_event_t * const p_event)
{
    if (NULL == p_event || NULL == sg_p_stop ||
        sg_p_stop != lv_event_get_current_target(p_event))
    {
        return;
    }

    AppUI_SetRunning(&sg_ball, false);
    AppUI_SetRunning(&sg_lamp, false);
}

/**
 * @brief Select a path or light mode and refresh its dependent controls.
 *
 * @param[in] p_event : LVGL event for the registered widget.
 */
static void AppUI_SelectMode(lv_event_t * const p_event)
{
    if (NULL == p_event || !AppUI_IsEffect(sg_p_selected))
    {
        return;
    }

    const lv_obj_t * const p_target = lv_event_get_current_target(p_event);

    if (NULL == p_target ||
        (sg_p_choice[0] != p_target && sg_p_choice[1] != p_target))
    {
        return;
    }

    sg_p_selected->alternate = (sg_p_choice[1] == p_target);
    AppUI_SetRunning(sg_p_selected, sg_p_selected->running);
    AppUI_UpdateSettings();
}

/**
 * @brief Apply the new speed while the user drags the slider.
 *
 * @param[in] p_event : LVGL event for the registered widget.
 */
static void AppUI_SetRate(lv_event_t * const p_event)
{
    if (NULL == p_event || !AppUI_IsEffect(sg_p_selected) ||
        NULL == sg_p_slider ||
        sg_p_slider != lv_event_get_current_target(p_event))
    {
        return;
    }

    const int32_t speed = lv_slider_get_value(sg_p_slider);

    if (speed < UI_SPEED_MIN || speed > UI_SPEED_MAX)
    {
        return;
    }

    sg_p_selected->speed = (uint32_t)speed;
    AppUI_UpdateRate();
}

/**
 * @brief Route the preview and back buttons to their associated page.
 *
 * @param[in] p_event : LVGL event for the registered widget.
 */
static void AppUI_Navigate(lv_event_t * const p_event)
{
    if (NULL != p_event)
    {
        AppUI_Show(lv_event_get_user_data(p_event));
    }
}

/**
 * @brief Add a centered label to a clickable surface.
 *
 * @param[in,out] p_parent : Existing parent widget.
 * @param[in]     p_text   : UTF-8 text copied by the label.
 * @param[in]     color    : Drawing color.
 *
 * @retval  0 The requested controls or binding are ready.
 * @retval -1 A required argument is invalid.
 * @retval -2 LVGL could not create a widget or event binding.
 */
static int AppUI_Caption(
                                                lv_obj_t       * const p_parent,
                                                const char     * const   p_text,
                                                const uint32_t            color
                                                                               )
{
    if (NULL == p_parent || NULL == p_text || color > UI_WHITE)
    {
        return -1;
    }

    lv_obj_t * const p_label =
        AppUI_Label(p_parent, p_text, &g_ui_font_20, color, 0, 0);

    if (NULL == p_label)
    {
        return -2;
    }
    lv_obj_center(p_label);
    return 0;
}

/**
 * @brief Create the title bar and the two navigation actions.
 *
 * @param[in,out] p_screen    : Panel root that owns the new controls.
 * @param[in]     touch_ready : True when a touch pointer is available.
 *
 * @retval  0 The requested controls or binding are ready.
 * @retval -1 A required argument is invalid.
 * @retval -2 LVGL could not create a widget or event binding.
 */
static int AppUI_CreateHeader(lv_obj_t * const p_screen, const bool touch_ready)
{
    static const lv_point_precise_t s_wave[] =
    {
        {0, 13}, {7, 13}, {12, 1}, {18, 25}, {23, 13}, {29, 13}
    };

    if (NULL == p_screen)
    {
        return -1;
    }

    /********** 1. Create the waveform and title **********/
    sg_p_mark = AppUI_Box(p_screen, 28, 26, 45, 45, UI_BLUE, 13);
    if (NULL == sg_p_mark)
    {
        return -2;
    }

    lv_obj_t * const p_wave = lv_line_create(sg_p_mark);

    if (NULL == p_wave)
    {
        return -2;
    }
    lv_line_set_points(p_wave, s_wave, 6U);
    lv_obj_set_style_line_color(p_wave, lv_color_white(), 0U);
    lv_obj_set_style_line_width(p_wave, 3, 0U);
    lv_obj_set_style_line_rounded(p_wave, true, 0U);
    lv_obj_center(p_wave);

    sg_p_title = AppUI_Label(p_screen, "", &g_ui_font_30, UI_INK, 86, 31);
    if (NULL == sg_p_title)
    {
        return -2;
    }

    /****** 2. Bind the navigation and pause actions ******/
    sg_p_back = AppUI_Box(p_screen, 22, 20, 94, 56, UI_PAPER, 12);
    if (NULL == sg_p_back ||
        0 != AppUI_Caption(sg_p_back, LV_SYMBOL_LEFT "  返回", 0x155CC8U) ||
        0 != AppUI_OnTap(sg_p_back, AppUI_Navigate, NULL))
    {
        return -2;
    }

    sg_p_stop = AppUI_Box(p_screen, 624, 24, 148, 48, UI_WHITE, 24);
    if (NULL == sg_p_stop ||
        0 != AppUI_Caption(sg_p_stop, LV_SYMBOL_PAUSE "  全部暂停", UI_INK) ||
        0 != AppUI_OnTap(sg_p_stop, AppUI_Stop, NULL))
    {
        return -2;
    }
    lv_obj_set_style_opa(sg_p_stop, LV_OPA_50, LV_STATE_DISABLED);

    if (!touch_ready &&
        NULL == AppUI_Label(p_screen, "触摸未连接", &g_ui_font_20,
                            0xAC3800U, 475, 36))
    {
        return -2;
    }
    return 0;
}

/**
 * @brief Create one preview and a separate switch row above the panels.
 *
 * @param[in,out] p_screen : Panel root that owns the new controls.
 * @param[in,out] p_effect : Ball or lamp state owned by this module.
 *
 * @retval  0 The requested controls or binding are ready.
 * @retval -1 A required argument is invalid.
 * @retval -2 LVGL could not create a widget or event binding.
 */
static int AppUI_CreateCard(
                                               lv_obj_t        * const p_screen,
                                               app_ui_effect_t * const p_effect
                                                                               )
{
    if (NULL == p_screen || !AppUI_IsEffect(p_effect))
    {
        return -1;
    }

    /********** 1. Create the navigation surface **********/
    p_effect->p_card = AppUI_Box(p_screen, 0, 100, 362, 352, UI_WHITE, 22);
    if (NULL == p_effect->p_card ||
        0 != AppUI_OnTap(p_effect->p_card, AppUI_Navigate, p_effect))
    {
        return -2;
    }

    p_effect->p_heading = AppUI_Box(p_effect->p_card, 24, 21, 314, 30,
                                    UI_WHITE, 0);
    if (NULL == p_effect->p_heading ||
        NULL == AppUI_Label(p_effect->p_heading, p_effect->p_title,
                            &g_ui_font_24, UI_INK, 0, 0) ||
        NULL == AppUI_Label(p_effect->p_heading, LV_SYMBOL_RIGHT,
                            &lv_font_montserrat_20, UI_MUTED, 296, 3))
    {
        return -2;
    }

    p_effect->p_preview = AppUI_Box(p_effect->p_card, 21, 51, 320, 212,
                                    UI_WHITE, 0);
    if (NULL == p_effect->p_preview ||
        NULL == lv_obj_add_event_cb(p_effect->p_preview, AppUI_DrawPreview,
                                    LV_EVENT_DRAW_MAIN, p_effect))
    {
        return -2;
    }

    /********* 2. Create the status row and switch ********/
    lv_obj_t * const p_row = AppUI_Box(p_screen, 0, 372, 314, 78, UI_WHITE, 0);

    if (NULL == p_row || 0 != AppUI_OnTap(p_row, AppUI_Toggle, p_effect))
    {
        return -2;
    }
    p_effect->p_row = p_row;
    lv_obj_set_style_border_width(p_row, 1, 0U);
    lv_obj_set_style_border_color(p_row, lv_color_hex(UI_RULE), 0U);
    p_effect->p_state = AppUI_Label(p_row, "", &g_ui_font_20, UI_MUTED, 0, 26);
    if (NULL == p_effect->p_state)
    {
        return -2;
    }

    lv_obj_t * const p_switch = lv_switch_create(p_row);

    if (NULL == p_switch ||
        NULL == lv_obj_add_event_cb(p_switch, AppUI_Toggle,
                                    LV_EVENT_VALUE_CHANGED, p_effect))
    {
        return -2;
    }
    p_effect->p_switch = p_switch;
    lv_obj_set_size(p_switch, 64, 38);
    lv_obj_align(p_switch, LV_ALIGN_RIGHT_MID, 0, 0);
    lv_obj_set_style_bg_color(p_switch, lv_color_hex(0xC4CFDDU), LV_PART_MAIN);
    lv_obj_set_style_bg_color(p_switch, lv_color_hex(p_effect->color),
                              LV_PART_INDICATOR | LV_STATE_CHECKED);
    lv_obj_set_style_pad_all(p_switch, -4, LV_PART_KNOB);
    lv_obj_remove_flag(p_switch, LV_OBJ_FLAG_EVENT_BUBBLE);
    AppUI_SetRunning(p_effect, false);
    return 0;
}

/**
 * @brief Create the shared controls for speed and mode selection.
 *
 * @param[in,out] p_screen : Panel root that owns the new controls.
 *
 * @retval  0 The requested controls or binding are ready.
 * @retval -1 A required argument is invalid.
 * @retval -2 LVGL could not create a widget or event binding.
 */
static int AppUI_CreateSettings(lv_obj_t * const p_screen)
{
    if (NULL == p_screen)
    {
        return -1;
    }

    /************ 1. Prepare the rate controls ************/
    sg_p_settings = AppUI_Box(p_screen, 430, 100, 342, 352, UI_WHITE, 22);
    if (NULL == sg_p_settings ||
        NULL == AppUI_Label(sg_p_settings, "动画速度", &g_ui_font_20,
                            UI_MUTED, 24, 111))
    {
        return -2;
    }

    sg_p_rate = AppUI_Label(sg_p_settings, "", &g_ui_font_20, UI_INK, 0, 0);
    if (NULL == sg_p_rate)
    {
        return -2;
    }

    sg_p_slider = lv_slider_create(sg_p_settings);
    if (NULL == sg_p_slider ||
        NULL == lv_obj_add_event_cb(sg_p_slider, AppUI_SetRate,
                                    LV_EVENT_VALUE_CHANGED, NULL))
    {
        return -2;
    }
    lv_obj_set_pos(sg_p_slider, 37, 167);
    lv_obj_set_size(sg_p_slider, 268, 10);
    lv_obj_set_ext_click_area(sg_p_slider, 20);
    lv_slider_set_range(sg_p_slider, UI_SPEED_MIN, UI_SPEED_MAX);
    lv_obj_set_style_bg_color(sg_p_slider, lv_color_hex(UI_RULE), LV_PART_MAIN);
    lv_obj_set_style_pad_all(sg_p_slider, 9, LV_PART_KNOB);
    lv_obj_set_style_opa(sg_p_slider, LV_OPA_40, LV_STATE_DISABLED);

    /*********** 2. Create the two mode buttons ***********/
    sg_p_category = AppUI_Label(sg_p_settings, "", &g_ui_font_20,
                                UI_MUTED, 24, 218);
    if (NULL == sg_p_category)
    {
        return -2;
    }

    for (int i = 0; i < 2; i++)
    {
        sg_p_choice[i] = AppUI_Box(sg_p_settings, 24 + 152 * i, 260, 142, 56,
                                   UI_PAPER, 12);
        if (NULL == sg_p_choice[i] ||
            0 != AppUI_Caption(sg_p_choice[i], "", UI_INK) ||
            0 != AppUI_OnTap(sg_p_choice[i], AppUI_SelectMode, NULL))
        {
            return -2;
        }
    }
    return 0;
}

/**
 * @brief Drop references before LVGL destroys the card's child objects.
 *
 * @param[in,out] p_effect : Ball or lamp state owned by this module.
 */
static void AppUI_ClearCard(app_ui_effect_t * const p_effect)
{
    if (!AppUI_IsEffect(p_effect))
    {
        return;
    }

    p_effect->p_card    = NULL;
    p_effect->p_heading = NULL;
    p_effect->p_preview = NULL;
    p_effect->p_row     = NULL;
    p_effect->p_state   = NULL;
    p_effect->p_switch  = NULL;
}

/**
 * @brief Stop callbacks before LVGL deletes the panel's widget tree.
 *
 * @param[in] p_event : LVGL event for the registered widget.
 */
static void AppUI_Release(lv_event_t * const p_event)
{
    if (NULL == p_event || NULL == sg_p_root ||
        sg_p_root != lv_event_get_target(p_event))
    {
        return;
    }

    /********* 1. Stop the separately owned timer *********/
    if (NULL != sg_p_frame)
    {
        lv_timer_delete(sg_p_frame);
        sg_p_frame = NULL;
    }

    /******** 2. Clear references to the owned tree *******/
    AppUI_ClearCard(&sg_lamp);
    AppUI_ClearCard(&sg_ball);
    sg_p_selected  = NULL;
    sg_p_choice[1] = NULL;
    sg_p_choice[0] = NULL;
    sg_p_slider   = NULL;
    sg_p_category = NULL;
    sg_p_rate     = NULL;
    sg_p_settings = NULL;
    sg_p_stop     = NULL;
    sg_p_back     = NULL;
    sg_p_title    = NULL;
    sg_p_mark     = NULL;
    sg_p_root     = NULL;
}

/**
 * @brief Build the motion panel on the active LVGL screen.
 * @param[in] touch_ready : False displays the touch connection warning.
 * @retval  0 The panel and its frame timer are ready.
 * @retval -1 No active screen is available.
 * @retval -2 The panel is already active.
 * @retval -3 A widget, event binding or timer could not be created.
 * @note Deleting the panel releases its timer and all child widgets.
 */
int AppUI_Init(const bool touch_ready)
{
    /******* 1. Validate the display and panel state ******/
    if (NULL != sg_p_root)
    {
        return -2;
    }

    if (NULL == lv_display_get_default())
    {
        return -1;
    }

    lv_obj_t * const p_screen = lv_screen_active();

    if (NULL == p_screen)
    {
        return -1;
    }

    /******* 2. Own the panel through a single root *******/
    lv_obj_t * const p_root = AppUI_Box(p_screen, 0, 0, 800, 480, UI_PAPER, 0);

    if (NULL == p_root)
    {
        return -3;
    }
    if (NULL == lv_obj_add_event_cb(p_root, AppUI_Release,
                                    LV_EVENT_DELETE, NULL))
    {
        lv_obj_delete(p_root);
        return -3;
    }

    sg_p_root = p_root;
    if (0 != AppUI_CreateHeader(p_root, touch_ready) ||
        0 != AppUI_CreateSettings(p_root) ||
        0 != AppUI_CreateCard(p_root, &sg_ball) ||
        0 != AppUI_CreateCard(p_root, &sg_lamp))
    {
        lv_obj_delete(p_root);
        return -3;
    }

    /****** 3. Start updates after all controls exist *****/
    sg_p_frame = lv_timer_create(AppUI_Frame, UI_FRAME_MS, NULL);
    if (NULL == sg_p_frame)
    {
        lv_obj_delete(p_root);
        return -3;
    }

    lv_obj_remove_flag(p_screen, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(p_screen, lv_color_hex(UI_PAPER), 0U);
    AppUI_Show(NULL);
    sg_last_tick = lv_tick_get();
    return 0;
}

/**************************** Function Definitions ****************************/
