#pragma once
#include "esphome/core/component.h"
#include "esphome/components/sensor/sensor.h"
#include "esphome/core/hal.h"

// ESP-IDF 5 deprecated the legacy ADC driver (<driver/adc.h>) and newer
// releases removed it, so use the oneshot driver whenever it exists and fall
// back to the legacy one on older toolchains. Do not use Arduino's
// analogRead() here: it shares the oneshot driver's unit and would clash.
#if __has_include(<esp_adc/adc_oneshot.h>)
#define LILYGO_BATT_ONESHOT 1
#include <esp_adc/adc_oneshot.h>
#include <esp_adc/adc_cali.h>
#include <esp_adc/adc_cali_scheme.h>
#else
#define LILYGO_BATT_ONESHOT 0
#include <driver/adc.h>
#include "esp_adc_cal.h"
#endif

#include "epdiy.h"

namespace esphome {
namespace lilygo_t5_47_battery {

class Lilygot547Battery : public PollingComponent {
 public:
  sensor::Sensor *voltage{nullptr};

  void setup() override;
  void update() override;

  void set_voltage_sensor(sensor::Sensor *voltage_sensor) { voltage = voltage_sensor; }

 protected:
  void update_battery_voltage_();
  bool ready_{false};
#if LILYGO_BATT_ONESHOT
  adc_oneshot_unit_handle_t adc_{nullptr};
  adc_cali_handle_t cali_{nullptr};
#else
  int vref_{1100};
  void calibrate_adc_();
#endif
};
}  // namespace lilygo_t5_47_battery
}  // namespace esphome
