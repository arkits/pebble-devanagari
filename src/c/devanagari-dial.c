#include <pebble.h>

#define NUMERAL_COUNT 12
#define SETTINGS_KEY 1

typedef enum {
  THEME_LIGHT = 0,
  THEME_DARK = 1,
} Theme;

typedef struct {
  uint8_t theme;
} Settings;

static Settings s_settings;

static Window *s_window;
static Layer *s_dial_layer;
static Layer *s_hand_layer;
static Layer *s_second_hand_layer;
static TextLayer *s_numeral_layers[NUMERAL_COUNT];
static TextLayer *s_brand_layer;
static TextLayer *s_date_layer;
static GFont s_devanagari_font;
static char s_date_buffer[7];
static struct tm s_time;
static GPath *s_hour_hand;
static GPath *s_hour_hand_inlay;
static GPath *s_minute_hand;
static GPath *s_minute_hand_inlay;

static const GPathInfo HOUR_HAND_PATH = {
  .num_points = 3,
  .points = (GPoint[]) {{0, -52}, {-7, 8}, {7, 8}}
};

static const GPathInfo HOUR_HAND_INLAY_PATH = {
  .num_points = 3,
  .points = (GPoint[]) {{0, -47}, {-3, 4}, {3, 4}}
};

static const GPathInfo MINUTE_HAND_PATH = {
  .num_points = 3,
  .points = (GPoint[]) {{0, -76}, {-5, 8}, {5, 8}}
};

static const GPathInfo MINUTE_HAND_INLAY_PATH = {
  .num_points = 3,
  .points = (GPoint[]) {{0, -70}, {-2, 4}, {2, 4}}
};

static const char *s_numerals[NUMERAL_COUNT] = {
  "१२", "१", "२", "३", "४", "५",
  "६", "७", "८", "९", "१०", "११"
};

static GColor prv_background_color(void) {
  return s_settings.theme == THEME_DARK ? GColorBlack : GColorWhite;
}

static GColor prv_foreground_color(void) {
  return s_settings.theme == THEME_DARK ? GColorWhite : GColorBlack;
}

static void prv_load_settings(void) {
  s_settings.theme = THEME_LIGHT;
  if (persist_exists(SETTINGS_KEY)) {
    persist_read_data(SETTINGS_KEY, &s_settings, sizeof(s_settings));
  }
  if (s_settings.theme > THEME_DARK) {
    s_settings.theme = THEME_LIGHT;
  }
}

static void prv_save_settings(void) {
  persist_write_data(SETTINGS_KEY, &s_settings, sizeof(s_settings));
}

static GPoint prv_point_for_angle(GPoint center, int32_t angle, int16_t radius) {
  return GPoint(center.x + (sin_lookup(angle) * radius) / TRIG_MAX_RATIO,
                center.y - (cos_lookup(angle) * radius) / TRIG_MAX_RATIO);
}

static void prv_draw_thick_line(GContext *ctx, GPoint from, GPoint to,
                                GColor color, uint8_t width) {
  graphics_context_set_stroke_color(ctx, color);
  graphics_context_set_stroke_width(ctx, width);
  graphics_draw_line(ctx, from, to);
}

static void prv_dial_update_proc(Layer *layer, GContext *ctx) {
  GRect bounds = layer_get_bounds(layer);
  GPoint center = grect_center_point(&bounds);
  int16_t radius = (bounds.size.w < bounds.size.h ? bounds.size.w : bounds.size.h) / 2;

  GColor background = prv_background_color();
  GColor foreground = prv_foreground_color();
  graphics_context_set_fill_color(ctx, background);
  graphics_fill_circle(ctx, center, radius);

  // Fine minute track with stronger five-minute indices.
  for (int minute = 0; minute < 60; minute++) {
    int32_t angle = TRIG_MAX_ANGLE * minute / 60;
    bool hour_index = minute % 5 == 0;
    int16_t outer = radius - 5;
    int16_t inner = radius - (hour_index ? 13 : 9);
    graphics_context_set_stroke_color(ctx, foreground);
    graphics_context_set_stroke_width(ctx, hour_index ? 3 : 1);
    graphics_draw_line(ctx, prv_point_for_angle(center, angle, inner),
                       prv_point_for_angle(center, angle, outer));
  }

}

static void prv_hand_update_proc(Layer *layer, GContext *ctx) {
  GRect bounds = layer_get_bounds(layer);
  GPoint center = grect_center_point(&bounds);
  GColor foreground = prv_foreground_color();
  GColor inlay = s_settings.theme == THEME_DARK ?
      GColorDarkGray : GColorLightGray;
  int32_t hour_angle = TRIG_MAX_ANGLE *
      ((s_time.tm_hour % 12) * 60 + s_time.tm_min) / 720;
  int32_t minute_angle = TRIG_MAX_ANGLE * s_time.tm_min / 60;

  // Long outlined triangles reproduce the tapered metal hands in the reference.
  gpath_rotate_to(s_hour_hand, hour_angle);
  gpath_rotate_to(s_hour_hand_inlay, hour_angle);
  gpath_rotate_to(s_minute_hand, minute_angle);
  gpath_rotate_to(s_minute_hand_inlay, minute_angle);

  // A small down-right offset gives both hands a restrained raised-metal shadow.
  GPoint shadow_center = GPoint(center.x + 2, center.y + 3);
  gpath_move_to(s_hour_hand, shadow_center);
  gpath_move_to(s_minute_hand, shadow_center);
  graphics_context_set_fill_color(ctx, inlay);
  gpath_draw_filled(ctx, s_hour_hand);
  gpath_draw_filled(ctx, s_minute_hand);

  gpath_move_to(s_hour_hand, center);
  gpath_move_to(s_minute_hand, center);
  graphics_context_set_fill_color(ctx, foreground);
  gpath_draw_filled(ctx, s_hour_hand);
  graphics_context_set_fill_color(ctx, inlay);
  gpath_draw_filled(ctx, s_hour_hand_inlay);

  graphics_context_set_fill_color(ctx, foreground);
  gpath_draw_filled(ctx, s_minute_hand);
  graphics_context_set_fill_color(ctx, inlay);
  gpath_draw_filled(ctx, s_minute_hand_inlay);
}

static void prv_second_hand_update_proc(Layer *layer, GContext *ctx) {
  GRect bounds = layer_get_bounds(layer);
  GPoint center = grect_center_point(&bounds);
  int16_t radius = (bounds.size.w < bounds.size.h ? bounds.size.w : bounds.size.h) / 2;
  int32_t second_angle = TRIG_MAX_ANGLE * s_time.tm_sec / 60;

  // Kept on a separate topmost layer so the sweep hand crosses the date cleanly.
  GPoint second_tip = prv_point_for_angle(center, second_angle, radius - 17);
  GPoint second_tail = prv_point_for_angle(center,
      (second_angle + TRIG_MAX_ANGLE / 2) % TRIG_MAX_ANGLE, 20);
  prv_draw_thick_line(ctx, second_tail, second_tip,
                      PBL_IF_COLOR_ELSE(GColorRed, GColorBlack), 2);

  graphics_context_set_fill_color(ctx, PBL_IF_COLOR_ELSE(GColorRed, GColorBlack));
  graphics_fill_circle(ctx, center, 6);
  graphics_context_set_fill_color(ctx, prv_background_color());
  graphics_fill_circle(ctx, center, 2);
}

static void prv_apply_theme(void) {
  GColor background = prv_background_color();
  GColor foreground = prv_foreground_color();
  window_set_background_color(s_window, background);
  for (int i = 0; i < NUMERAL_COUNT; i++) {
    text_layer_set_text_color(s_numeral_layers[i], foreground);
  }
  text_layer_set_text_color(s_brand_layer, foreground);
  text_layer_set_text_color(s_date_layer, foreground);
  text_layer_set_background_color(s_date_layer, background);
  layer_mark_dirty(s_dial_layer);
  layer_mark_dirty(s_hand_layer);
  layer_mark_dirty(s_second_hand_layer);
}

static void prv_inbox_received(DictionaryIterator *iterator, void *context) {
  Tuple *theme_tuple = dict_find(iterator, MESSAGE_KEY_Theme);
  if (!theme_tuple) {
    return;
  }

  int32_t theme = theme_tuple->value->int32;
  if (theme != THEME_LIGHT && theme != THEME_DARK) {
    return;
  }

  s_settings.theme = theme;
  prv_save_settings();
  if (s_dial_layer) {
    prv_apply_theme();
  }
}

static void prv_set_devanagari_date(int day) {
  static const char *digits[] = {"०", "१", "२", "३", "४", "५", "६", "७", "८", "९"};
  if (day >= 10) {
    snprintf(s_date_buffer, sizeof(s_date_buffer), "%s%s", digits[day / 10], digits[day % 10]);
  } else {
    snprintf(s_date_buffer, sizeof(s_date_buffer), "%s", digits[day]);
  }
  text_layer_set_text(s_date_layer, s_date_buffer);
}

static void prv_update_time(void) {
  time_t now = time(NULL);
  s_time = *localtime(&now);
  if (s_date_layer) {
    prv_set_devanagari_date(s_time.tm_mday);
  }
  if (s_hand_layer) {
    layer_mark_dirty(s_hand_layer);
  }
  if (s_second_hand_layer) {
    layer_mark_dirty(s_second_hand_layer);
  }
}

static void prv_tick_handler(struct tm *tick_time, TimeUnits units_changed) {
  s_time = *tick_time;
  if ((units_changed & DAY_UNIT) && s_date_layer) {
    prv_set_devanagari_date(s_time.tm_mday);
  }
  layer_mark_dirty(s_hand_layer);
  layer_mark_dirty(s_second_hand_layer);
}

static TextLayer *prv_make_text_layer(Layer *parent, GRect frame, GFont font,
                                      GTextAlignment alignment) {
  TextLayer *text_layer = text_layer_create(frame);
  text_layer_set_background_color(text_layer, GColorClear);
  text_layer_set_text_color(text_layer, GColorBlack);
  text_layer_set_font(text_layer, font);
  text_layer_set_text_alignment(text_layer, alignment);
  layer_add_child(parent, text_layer_get_layer(text_layer));
  return text_layer;
}

static void prv_window_load(Window *window) {
  Layer *window_layer = window_get_root_layer(window);
  GRect bounds = layer_get_bounds(window_layer);
  GPoint center = grect_center_point(&bounds);

  window_set_background_color(window, GColorWhite);
  s_devanagari_font = fonts_load_custom_font(resource_get_handle(RESOURCE_ID_FONT_DEVANAGARI_22));

  s_dial_layer = layer_create(bounds);
  layer_set_update_proc(s_dial_layer, prv_dial_update_proc);
  layer_add_child(window_layer, s_dial_layer);

  s_hour_hand = gpath_create(&HOUR_HAND_PATH);
  s_hour_hand_inlay = gpath_create(&HOUR_HAND_INLAY_PATH);
  s_minute_hand = gpath_create(&MINUTE_HAND_PATH);
  s_minute_hand_inlay = gpath_create(&MINUTE_HAND_INLAY_PATH);
  gpath_move_to(s_hour_hand, center);
  gpath_move_to(s_hour_hand_inlay, center);
  gpath_move_to(s_minute_hand, center);
  gpath_move_to(s_minute_hand_inlay, center);

  // Upright numerals follow a circle, like a traditional mechanical dial.
  const int16_t numeral_radius = 96;
  for (int i = 0; i < NUMERAL_COUNT; i++) {
    int32_t angle = TRIG_MAX_ANGLE * i / NUMERAL_COUNT;
    GPoint position = prv_point_for_angle(center, angle, numeral_radius);
    s_numeral_layers[i] = prv_make_text_layer(window_layer,
        GRect(position.x - 21, position.y - 16, 42, 32),
        s_devanagari_font, GTextAlignmentCenter);
    text_layer_set_text(s_numeral_layers[i], s_numerals[i]);
  }

  s_brand_layer = prv_make_text_layer(window_layer,
      GRect(center.x - 32, center.y - 43, 64, 28),
      s_devanagari_font, GTextAlignmentCenter);
  text_layer_set_text(s_brand_layer, "जनता");

  s_date_layer = prv_make_text_layer(window_layer,
      GRect(center.x + 13, center.y + 24, 34, 27),
      s_devanagari_font, GTextAlignmentCenter);
  text_layer_set_background_color(s_date_layer, GColorWhite);

  // Hands sit above all dial text, including the date and numerals.
  s_hand_layer = layer_create(bounds);
  layer_set_update_proc(s_hand_layer, prv_hand_update_proc);
  layer_add_child(window_layer, s_hand_layer);

  // Add last: the seconds hand must remain above every other layer.
  s_second_hand_layer = layer_create(bounds);
  layer_set_update_proc(s_second_hand_layer, prv_second_hand_update_proc);
  layer_add_child(window_layer, s_second_hand_layer);

  prv_update_time();
  prv_apply_theme();
}

static void prv_window_unload(Window *window) {
  for (int i = 0; i < NUMERAL_COUNT; i++) {
    text_layer_destroy(s_numeral_layers[i]);
  }
  text_layer_destroy(s_brand_layer);
  text_layer_destroy(s_date_layer);
  gpath_destroy(s_hour_hand);
  gpath_destroy(s_hour_hand_inlay);
  gpath_destroy(s_minute_hand);
  gpath_destroy(s_minute_hand_inlay);
  layer_destroy(s_second_hand_layer);
  layer_destroy(s_hand_layer);
  layer_destroy(s_dial_layer);
  fonts_unload_custom_font(s_devanagari_font);
}

static void prv_init(void) {
  prv_load_settings();
  s_window = window_create();
  window_set_window_handlers(s_window, (WindowHandlers) {
    .load = prv_window_load,
    .unload = prv_window_unload,
  });
  window_stack_push(s_window, true);
  tick_timer_service_subscribe(SECOND_UNIT, prv_tick_handler);
  app_message_register_inbox_received(prv_inbox_received);
  app_message_open(64, 64);
}

static void prv_deinit(void) {
  tick_timer_service_unsubscribe();
  app_message_deregister_callbacks();
  window_destroy(s_window);
}

int main(void) {
  prv_init();
  app_event_loop();
  prv_deinit();
}
