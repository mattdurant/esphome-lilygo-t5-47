#pragma once
#include "esphome/core/component.h"

#include "esphome/components/display/display_buffer.h"
#include "esphome/components/display/display_color_utils.h"
#include "esphome/core/hal.h"

#include "epdiy.h"
#include "epd_highlevel.h"
#include "epd_board.h"

namespace esphome {
namespace lilygo_t5_47_display {

// LilyGo-EPD47
class LilygoT547Display : public display::DisplayBuffer {
 protected:
  EpdiyHighlevelState hl;
  // ambient temperature around device
  uint8_t *fb;
  enum EpdDrawError err;

 public:
  float get_setup_priority() const override;

  void set_clear_screen(bool clear);
  void set_landscape(bool landscape);
  void set_power_off_delay_enabled(bool power_off_delay_enabled);
  void set_temperature(uint32_t temperature);
  void set_full_clear_on_boot(bool full_clear_on_boot);
  void set_update_mode(uint8_t mode) { this->update_mode_ = mode; }
  void set_column_refresh(bool v) { this->column_refresh_ = v; }
  // Next update uses MODE_EPDIY_WHITE_TO_GL16 (valid only when the panel is
  // currently all white, e.g. right after a white wipe). One-shot.
  void request_white_to_gl16() { this->next_white_to_gl16_ = true; }
  // One-shot: before the next WHITE_TO_GL16 update, re-drive every black pixel.
  void request_black_refresh() { this->next_black_refresh_ = true; }

  int get_width_internal();

  int get_height_internal();

  void setup() override;

  void update() override;

  void full_clear();
  void flush_screen_changes();
  void set_all_white();
  // Fast whole-buffer fill; the base class does it pixel by pixel (~1.2 s).
  void fill(Color color) override;
  void poweron();
  void poweroff();
  void on_shutdown() override;

  display::DisplayType get_display_type() override { return display::DisplayType::DISPLAY_TYPE_GRAYSCALE; }

 protected:
  void HOT draw_absolute_pixel_internal(int x, int y, Color color) override;

  bool clear_;
  bool init_clear_executed_ = false;
  bool full_clear_on_boot_;
  bool full_clear_on_boot_executed_ = false;
  bool just_cleared_ = false;
  uint32_t temperature_;
  bool power_off_delay_enabled_;
  bool landscape_;
  // 0 = GL16 (original behaviour), 1 = GC16, 2 = DU
  uint8_t update_mode_ = 0;
  // Re-drive every pixel in any column that changed (see cpp).
  bool column_refresh_ = false;
  bool next_white_to_gl16_ = false;
  bool next_black_refresh_ = false;
  void refresh_black_pixels_();
  void refresh_changed_columns_();
};

}  // namespace lilygo_t5_47_display
}  // namespace esphome
