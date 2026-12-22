#include "Lilygot547Battery.h"
#include "esphome/core/log.h"
#include "esp_idf_version.h"

namespace esphome {
namespace lilygo_t5_47_battery {

static const char *const TAG = "lilygo_t5_47_battery";

// The battery sits behind a 1:2 divider on GPIO36 (ADC1 channel 0).
static const float DIVIDER = 2.0f;
static const int SAMPLES = 8;

#if LILYGO_BATT_ONESHOT

// ADC_ATTEN_DB_12 replaced ADC_ATTEN_DB_11 in ESP-IDF 5.2 (they are enum
// values, so #ifdef cannot detect them; test the IDF version instead).
#if ESP_IDF_VERSION >= ESP_IDF_VERSION_VAL(5, 2, 0)
static const adc_atten_t ATTEN = ADC_ATTEN_DB_12;
#else
static const adc_atten_t ATTEN = ADC_ATTEN_DB_11;
#endif

void Lilygot547Battery::setup() {
  adc_oneshot_unit_init_cfg_t unit_cfg = {};
  unit_cfg.unit_id = ADC_UNIT_1;
  esp_err_t err = adc_oneshot_new_unit(&unit_cfg, &this->adc_);
  if (err != ESP_OK) {
    ESP_LOGW(TAG, "ADC unit init failed: %s", esp_err_to_name(err));
    return;
  }

  adc_oneshot_chan_cfg_t chan_cfg = {};
  chan_cfg.atten = ATTEN;
  chan_cfg.bitwidth = ADC_BITWIDTH_DEFAULT;
  err = adc_oneshot_config_channel(this->adc_, ADC_CHANNEL_0, &chan_cfg);
  if (err != ESP_OK) {
    ESP_LOGW(TAG, "ADC channel config failed: %s", esp_err_to_name(err));
    return;
  }

#if defined(ADC_CALI_SCHEME_LINE_FITTING_SUPPORTED)
  adc_cali_line_fitting_config_t cali_cfg = {};
  cali_cfg.unit_id = ADC_UNIT_1;
  cali_cfg.atten = ATTEN;
  cali_cfg.bitwidth = ADC_BITWIDTH_DEFAULT;
  if (adc_cali_create_scheme_line_fitting(&cali_cfg, &this->cali_) == ESP_OK) {
    ESP_LOGI(TAG, "ADC calibration: line fitting");
  } else {
    this->cali_ = nullptr;
    ESP_LOGW(TAG, "ADC calibration unavailable, using nominal scaling");
  }
#endif
  this->ready_ = true;
}

void Lilygot547Battery::update() {
  if (!this->ready_) return;
  epd_poweron();
  // Wait for voltage to stabilize
  delay(100);
  this->update_battery_voltage_();
  epd_poweroff();
}

void Lilygot547Battery::update_battery_voltage_() {
  int sum = 0, n = 0;
  for (int i = 0; i < SAMPLES; i++) {
    int raw = 0;
    if (adc_oneshot_read(this->adc_, ADC_CHANNEL_0, &raw) == ESP_OK) {
      sum += raw;
      n++;
    }
  }
  if (n == 0) {
    ESP_LOGW(TAG, "Failed to read ADC");
    return;
  }
  int raw = sum / n;

  float pin_v;
  int mv = 0;
  if (this->cali_ != nullptr && adc_cali_raw_to_voltage(this->cali_, raw, &mv) == ESP_OK) {
    pin_v = mv / 1000.0f;
  } else {
    // Nominal full scale of the 12 dB range with the default 1.1 V reference.
    pin_v = ((float) raw / 4095.0f) * 3.3f * 1.1f;
  }
  if (this->voltage != nullptr) this->voltage->publish_state(pin_v * DIVIDER);
}

#else  // legacy driver (ESP-IDF < 5)

void Lilygot547Battery::setup() {
  adc1_config_width(ADC_WIDTH_BIT_12);
  adc1_config_channel_atten(ADC1_CHANNEL_0, ADC_ATTEN_DB_11);
  this->calibrate_adc_();
  this->ready_ = true;
}

void Lilygot547Battery::update() {
  epd_poweron();
  delay(100);
  this->update_battery_voltage_();
  epd_poweroff();
}

void Lilygot547Battery::update_battery_voltage_() {
  int raw = adc1_get_raw(ADC1_CHANNEL_0);
  if (raw < 0) {
    ESP_LOGW(TAG, "Failed to read ADC");
    return;
  }
  float battery_voltage = ((float) raw / 4095.0f) * DIVIDER * 3.3f * ((float) this->vref_ / 1000.0f);
  if (this->voltage != nullptr) this->voltage->publish_state(battery_voltage);
}

void Lilygot547Battery::calibrate_adc_() {
  esp_adc_cal_characteristics_t adc_chars;
  esp_adc_cal_value_t val_type =
      esp_adc_cal_characterize(ADC_UNIT_1, ADC_ATTEN_DB_11, ADC_WIDTH_BIT_12, 1100, &adc_chars);
  if (val_type == ESP_ADC_CAL_VAL_EFUSE_VREF) {
    this->vref_ = adc_chars.vref;
    ESP_LOGI(TAG, "Using eFuse Vref: %d mV", this->vref_);
  } else {
    ESP_LOGW(TAG, "Using default Vref: %d mV", this->vref_);
  }
}

#endif

}  // namespace lilygo_t5_47_battery
}  // namespace esphome
