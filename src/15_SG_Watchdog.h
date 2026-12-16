#pragma once
/*
  15_SG_Watchdog.h
  Hardware Watchdog สำหรับป้องกัน loop/main task ค้าง
*/

// ค่าเริ่มต้น: เปิดใช้งานและ timeout 5 วินาที (ถ้า 00_SG_Config.h กำหนดไว้จะใช้ค่านั้น)
#ifndef SG_WATCHDOG_ENABLE
#define SG_WATCHDOG_ENABLE 1
#endif

#ifndef SG_WATCHDOG_TIMEOUT_SEC
#define SG_WATCHDOG_TIMEOUT_SEC 5
#endif

#if SG_WATCHDOG_ENABLE
  #include <esp_task_wdt.h>
#endif

void sgWatchdogBegin() {
#if SG_WATCHDOG_ENABLE
  esp_task_wdt_config_t twdt_config = {};
  twdt_config.timeout_ms = (uint32_t)SG_WATCHDOG_TIMEOUT_SEC * 1000U;
  twdt_config.idle_core_mask = (1U << portNUM_PROCESSORS) - 1U;
  twdt_config.trigger_panic = true;

  esp_err_t wdtErr = esp_task_wdt_init(&twdt_config);
  if (wdtErr == ESP_ERR_INVALID_STATE) {
    // IDF/Arduino core อาจเริ่ม TWDT แล้ว: ต้อง reconfigure ไม่ใช่ init ซ้ำ
    wdtErr = esp_task_wdt_reconfigure(&twdt_config);
  }
  if (wdtErr != ESP_OK) {
    SG_PRINT("[WDT] init/reconfigure failed err="); SG_PRINT((int)wdtErr); SG_PRINTLN("");
    return;
  }

  // สมัคร task ปัจจุบัน (loop task) ถ้ายังไม่ถูกสมัคร
  if (esp_task_wdt_status(NULL) != ESP_OK) {
    if (esp_task_wdt_add(NULL) != ESP_OK) {
      SG_PRINTLN("[WDT] add loop task failed");
      return;
    }
  }
  if (esp_task_wdt_status(NULL) != ESP_OK) {
    SG_PRINTLN("[WDT] loop task not subscribed");
    return;
  }

  esp_task_wdt_reset();  // เริ่มนับไทเมอร์ทันที
  SG_PRINT("[WDT] enabled timeout="); SG_PRINT(SG_WATCHDOG_TIMEOUT_SEC); SG_PRINTLN("s");
#endif
}

void sgWatchdogReset() {
#if SG_WATCHDOG_ENABLE
  esp_task_wdt_reset();
#endif
}
