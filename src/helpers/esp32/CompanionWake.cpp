#if COMPANION_EVENT_IDLE_MS
#include "CompanionWake.h"

#include <Arduino.h>
#include <driver/gpio.h>
#include <esp_sleep.h>
#include <freertos/semphr.h>
#include <hal/gpio_ll.h>

namespace CompanionWake {
static StaticSemaphore_t storage;
static SemaphoreHandle_t pending;
static bool gpioWake;
static constexpr gpio_num_t dio = (gpio_num_t)P_LORA_DIO_1;
static constexpr gpio_num_t button = (gpio_num_t)PIN_USER_BTN;

static void IRAM_ATTR wakeFromISR(gpio_num_t pin, gpio_int_type_t edge) {
  // Restore edge triggering before a held level can retrigger the ISR.
  gpio_ll_set_intr_type(&GPIO, pin, edge);
  BaseType_t reschedule = pdFALSE;
  xSemaphoreGiveFromISR(pending, &reschedule);
  if (reschedule) portYIELD_FROM_ISR();
}

void IRAM_ATTR radioInterrupt() {
  wakeFromISR(dio, GPIO_INTR_POSEDGE);
}

static void IRAM_ATTR buttonInterrupt() {
  wakeFromISR(button, GPIO_INTR_ANYEDGE);
}

void begin() {
  pending = xSemaphoreCreateBinaryStatic(&storage);
  gpioWake = esp_sleep_enable_gpio_wakeup() == ESP_OK;
  attachInterrupt(PIN_USER_BTN, buttonInterrupt, CHANGE);
}

void signal() {
  xSemaphoreGive(pending);
}

void wait(uint32_t delayMs) {
  if (!delayMs) return;

  // Keep signals that arrived before the wait. Only arm inactive pins.
  if (!gpioWake || gpio_get_level(dio) || !gpio_get_level(button)) {
    xSemaphoreTake(pending, pdMS_TO_TICKS(min(delayMs, 10U)));
    return;
  }
  gpioWake = gpio_wakeup_enable(dio, GPIO_INTR_HIGH_LEVEL) == ESP_OK &&
             gpio_wakeup_enable(button, GPIO_INTR_LOW_LEVEL) == ESP_OK;
  xSemaphoreTake(pending, pdMS_TO_TICKS(gpioWake ? delayMs : min(delayMs, 10U)));
  gpio_wakeup_disable(dio);
  gpio_set_intr_type(dio, GPIO_INTR_POSEDGE);
  gpio_wakeup_disable(button);
  gpio_set_intr_type(button, GPIO_INTR_ANYEDGE);
}
}
#endif
