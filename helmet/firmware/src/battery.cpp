// =====================================================================
// battery.cpp — đo điện áp pin và đổi ra %.
//
// ESP32 chỉ đọc được điện áp tới ~2.5 V, pin đầy là 4.2 V. Nên dùng 2 điện
// trở bằng nhau chia đôi: chân GPIO 3 thấy 1/2 điện áp pin, đọc xong nhân 2.
// =====================================================================

#include "battery.h"

#include <Arduino.h>

#include "config.h"
#include "helmet_protocol.h"

uint32_t battery_read_mv() {
#if BATTERY_ENABLED
    // 11 dB: cho phép đọc tới ~2.5 V (mặc định của Arduino, đặt lại cho chắc)
    analogSetPinAttenuation(BATTERY_PIN, ADC_11db);

    uint32_t sum = 0;
    for (int i = 0; i < BATTERY_SAMPLES; i++) {
        // analogReadMilliVolts dùng số hiệu chỉnh ghi sẵn trong chip -> ra mV chuẩn hơn analogRead
        sum += analogReadMilliVolts(BATTERY_PIN);
    }
    uint32_t pin_mv = sum / BATTERY_SAMPLES;                               // Điện áp ở chân 3
    uint32_t bat_mv = (uint32_t)(pin_mv * BATTERY_DIVIDER * BATTERY_CAL);  // Điện áp pin

    if (bat_mv < BATTERY_MIN_VALID_MV) return 0;   // Chưa đấu mạch đo pin
    return bat_mv;
#else
    return 0;   // Tắt đo pin trong config.h -> coi như chưa đo
#endif
}

// Bảng xả pin LiPo: (mV, %). Pin LiPo không tụt đều nên phải tra bảng.
// Giống bảng trong docs/SO_DO_CHAN_VA_PIN.md mục 3.1.
static const uint16_t TABLE_MV[]  = {4200, 4100, 4000, 3900, 3800, 3750, 3700, 3600, 3400};
static const uint8_t  TABLE_PCT[] = { 100,   90,   80,   65,   45,   30,   15,    5,    0};
static const int TABLE_LEN = sizeof(TABLE_MV) / sizeof(TABLE_MV[0]);

uint8_t battery_percent(uint32_t mv) {
    if (mv == 0) return HELMET_BATTERY_UNKNOWN;
    if (mv >= TABLE_MV[0]) return 100;              // Đầy (hoặc đang cắm USB ~5 V)
    if (mv <= TABLE_MV[TABLE_LEN - 1]) return 0;    // Cạn

    // Tìm 2 mốc kẹp mv ở giữa, rồi chia tỉ lệ (nội suy tuyến tính)
    for (int i = 1; i < TABLE_LEN; i++) {
        if (mv >= TABLE_MV[i]) {
            uint32_t hi_mv = TABLE_MV[i - 1], lo_mv = TABLE_MV[i];
            uint32_t hi_pct = TABLE_PCT[i - 1], lo_pct = TABLE_PCT[i];
            return (uint8_t)(lo_pct + (mv - lo_mv) * (hi_pct - lo_pct) / (hi_mv - lo_mv));
        }
    }
    return 0;
}
