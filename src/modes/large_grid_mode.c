#include "input.h"
#include "overlay.h"
#include <linux/input-event-codes.h>
#include <stdbool.h>
#include <stdio.h>

#define ROW_LENGTH 4
#define COLUMN_LENGTH 10

static const char key_rows[ROW_LENGTH][COLUMN_LENGTH + 1] = {
    {"1234567890"}, {"qwertyuiop"}, {"asdfghjkl;"}, {"zxcvbnm,./"}};

int char_to_keycode(char c) {
  static const unsigned int first[] = {KEY_1, KEY_Q, KEY_A, KEY_Z};

  for (unsigned int row = 0; row < ROW_LENGTH; row++) {
    for (unsigned int column = 0; column < COLUMN_LENGTH; column++) {
      if (key_rows[row][column] == c)
        return (int)(first[row] + column);
    }
  }
  return -1;
}

static void create_grid_rect(OverlayRectArray *rects, double min_x_percent,
                             double min_y_percent, double max_x_percent,
                             double max_y_percent) {
  OverlayRectArray_push(rects, (OverlayRect){{min_x_percent, min_y_percent},
                                             max_x_percent - min_x_percent,
                                             max_y_percent - min_y_percent,
                                             {255, 255, 255, 0},
                                             {0, 0, 0, 0}});
}

static void large_grid_create(OverlayLineArray *lines, double min_x_percent,
                              double min_y_percent, double max_x_percent,
                              double max_y_percent) {
  double width = max_x_percent - min_x_percent;
  double height = max_y_percent - min_y_percent;
  double horizontal_cell_width = width / COLUMN_LENGTH;
  double vertical_cell_height = height / ROW_LENGTH;

  for (int column = 1; column < COLUMN_LENGTH; column++) {
    double x = min_x_percent + column * horizontal_cell_width;
    OverlayLineArray_push(lines, (OverlayLine){{x, min_y_percent},
                                               {x, max_y_percent},
                                               1,
                                               {255, 255, 255, 1},
                                               {0, 0, 0, 1}});
  }
  for (int row = 1; row < ROW_LENGTH; row++) {
    double y = min_y_percent + row * vertical_cell_height;
    OverlayLineArray_push(lines, (OverlayLine){{min_x_percent, y},
                                               {max_x_percent, y},
                                               1,
                                               {255, 255, 255, 1},
                                               {0, 0, 0, 1}});
  }
}

static void large_grid_move(OverlayTextArray *texts, double min_x_percent,
                            double min_y_percent, double max_x_percent,
                            double max_y_percent) {
  bool initialized = texts->len > 0;
  double width_percent = max_x_percent - min_x_percent;
  double height_percent = max_y_percent - min_y_percent;
  double horizontal_cell_width_percent = width_percent / COLUMN_LENGTH;
  double vertical_cell_height_percent = height_percent / 4;

  for (int y_ind = 0; y_ind < ROW_LENGTH; y_ind++) {
    for (int x_ind = 0; x_ind < COLUMN_LENGTH; x_ind++) {
      int text_index = y_ind * COLUMN_LENGTH + x_ind;
      double p_x = min_x_percent + x_ind * horizontal_cell_width_percent +
                   horizontal_cell_width_percent / 2;
      double p_y = min_y_percent + y_ind * vertical_cell_height_percent +
                   vertical_cell_height_percent / 2;
      if (!initialized) {
        OverlayTextArray_push(texts,
                              (OverlayText){{p_x, p_y},
                                            (char *)&key_rows[y_ind][x_ind],
                                            1,
                                            15,
                                            {255, 255, 255, 1},
                                            {0, 0, 0, 1}});
      } else {
        texts->data[text_index].text = (char *)&key_rows[y_ind][x_ind];
        texts->data[text_index].p = (struct overlay_point){p_x, p_y};
      }
    }
  }
}

struct focus_cell {
  int x_ind;
  int y_ind;
};

static int focus_split_action(struct input_state *state, void *ctx) {
  const struct focus_cell *cell = ctx;
  int x_ind = cell->x_ind;
  int y_ind = cell->y_ind;
  printf("THing happend x-%d,y-%d\n", x_ind, y_ind);

  OverlayRect last_rect =
      state->overlay->rects->data[state->overlay->rects->len - 1];
  double min_x_percent = last_rect.p.x_percent;
  double min_y_percent = last_rect.p.y_percent;
  double max_x_percent = last_rect.p.x_percent + last_rect.width_percent;
  double max_y_percent = last_rect.p.y_percent + last_rect.height_percent;
  double width_percent = max_x_percent - min_x_percent;
  double height_percent = max_y_percent - min_y_percent;
  double horizontal_cell_width_percent = width_percent / COLUMN_LENGTH;
  double vertical_cell_height_percent = height_percent / ROW_LENGTH;

  double new_min_x = min_x_percent + x_ind * horizontal_cell_width_percent;
  double new_min_y = min_y_percent + y_ind * vertical_cell_height_percent;
  double new_max_x =
      min_x_percent + (x_ind + 1) * horizontal_cell_width_percent;
  double new_max_y = min_y_percent + (y_ind + 1) * vertical_cell_height_percent;

  printf("x - min: %f, max: %f; y - min: %f, max: %f\n", new_min_x, new_max_x,
         new_min_y, new_max_y);

  pthread_mutex_lock(&state->overlay->scene_mutex);
  create_grid_rect(state->overlay->rects, new_min_x, new_min_y, new_max_x,
                   new_max_y);
  large_grid_create(state->overlay->lines, new_min_x, new_min_y, new_max_x,
                    new_max_y);
  large_grid_move(state->overlay->texts, new_min_x, new_min_y, new_max_x,
                  new_max_y);
  pthread_mutex_unlock(&state->overlay->scene_mutex);

  double center_x_percent = middle(new_min_x, new_max_x);
  double center_y_percent = middle(new_min_y, new_max_y);
  overlay_redraw();
  if (pointer_input_move_to_overlay_percent(center_x_percent,
                                            center_y_percent) < 0)
    fprintf(stderr, "Could not move pointer to the focused split\n");
  return 0;
}

static void revert_split(struct overlay_state *overlay) {
  if (overlay->rects->len <= 1) {
    return;
  }

  size_t split_line_count = (COLUMN_LENGTH - 1) + (ROW_LENGTH - 1);

  pthread_mutex_lock(&overlay->scene_mutex);
  overlay->rects->len--;
  if (overlay->lines->len >= split_line_count)
    overlay->lines->len -= split_line_count;
  else
    overlay->lines->len = 0;
  OverlayRect last_rect = overlay->rects->data[overlay->rects->len - 1];

  double min_x_percent = last_rect.p.x_percent;
  double min_y_percent = last_rect.p.y_percent;
  double max_x_percent = min_x_percent + last_rect.width_percent;
  double max_y_percent = min_y_percent + last_rect.height_percent;

  large_grid_move(overlay->texts, min_x_percent, min_y_percent, max_x_percent,
                  max_y_percent);
  pthread_mutex_unlock(&overlay->scene_mutex);
  overlay_redraw();

  double center_x_percent = middle(min_x_percent, max_x_percent);
  double center_y_percent = middle(min_y_percent, max_y_percent);
  if (pointer_input_move_to_overlay_percent(center_x_percent,
                                            center_y_percent) < 0)
    fprintf(stderr, "Could not move pointer to the focused split\n");
}

static int large_grid_macro_setup(MacroEventArray *macros) {
  static struct focus_cell cells[ROW_LENGTH][COLUMN_LENGTH];

  for (int y_ind = 0; y_ind < ROW_LENGTH; y_ind++) {
    for (int x_ind = 0; x_ind < COLUMN_LENGTH; x_ind++) {
      unsigned int keycode = char_to_keycode(key_rows[y_ind][x_ind]);
      cells[y_ind][x_ind] = (struct focus_cell){x_ind, y_ind};
      if (!MacroEventArray_push(macros,
                                (MacroEvent){keycode, 1, focus_split_action,
                                             &cells[y_ind][x_ind]}))
        return -1;
    }
  }
  return 0;
}

static const ButtonEvent buttons[] = {
    {KEY_SPACE, BTN_LEFT},
};

static int revert_split_action(struct input_state *state, void *ctx) {
  (void)ctx;
  revert_split(state->overlay);
  return 0;
}

static int setup_grid_mode(struct input_state *state) {
  static const MacroEvent macros[] = {
      {KEY_CAPSLOCK, 1, input_stop_action, NULL},
      {KEY_ESC, 1, input_stop_action, NULL},
      {KEY_BACKSPACE, 1, revert_split_action, NULL},
  };

  for (size_t i = 0; i < sizeof macros / sizeof macros[0]; i++)
    if (!MacroEventArray_push(state->events->macro_events, macros[i]))
      return -1;
  for (size_t i = 0; i < sizeof buttons / sizeof buttons[0]; i++)
    ButtonEventArray_push(state->events->button_events, buttons[i]);
  if (large_grid_macro_setup(state->events->macro_events) < 0)
    return -1;

  state->overlay->base_background_color = (struct rgba){0.0, 0.0, 0.0, 0.5};
  state->overlay->is_color_secondary = false;
  create_grid_rect(state->overlay->rects, 0, 0, 100, 100);
  large_grid_create(state->overlay->lines, 0, 0, 100, 100);
  large_grid_move(state->overlay->texts, 0, 0, 100, 100);
  return 0;
}

int mode_grid_large(void) { return run_mode(setup_grid_mode, NULL, true); }
