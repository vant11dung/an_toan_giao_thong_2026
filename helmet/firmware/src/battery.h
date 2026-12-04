#pragma once
#include <stdint.h>

// Đọc điện áp pin (mV) qua cầu chia áp ở BATTERY_PIN.
// Trả về 0 (= chưa đo) nếu BATTERY_ENABLED = 0, hoặc đọc ra quá thấp (đấu sai mạch).
// Gọi TRƯỚC khi bật BLE: lúc phát BLE pin bị tụt tạm thời, đọc sẽ thấp hơn thật.
uint32_t battery_read_mv();

// Đổi điện áp pin LiPo ra % (0–100) theo bảng xả của pin LiPo.
// mv = 0 (chưa đo) -> trả HELMET_BATTERY_UNKNOWN (255).
uint8_t battery_percent(uint32_t mv);
