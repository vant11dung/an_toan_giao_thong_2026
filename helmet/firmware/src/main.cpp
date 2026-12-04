// =====================================================================
// main.cpp — chương trình chính của ESP32-C3 trên mũ.
//
// Mỗi lần thức dậy (do cài/tháo quai, hoặc hẹn giờ) làm đúng 4 việc:
//   1. Đọc công tắc quai (có lọc dội) và đo pin
//   2. Phát gói quảng bá ~0.3 giây
//   3. Tính lần thức tiếp theo
//   4. Ngủ sâu
// Pin cạn (< BATTERY_EMPTY_MV): phát báo lần cuối rồi ngủ hẳn, chỉ chạy lại khi rút/cắm lại pin.
// Toàn bộ chạy trong setup(). loop() không bao giờ được chạy tới.
//
// 3 trạng thái (xem docs/KE_HOACH_MU_BAO_HIEM.md mục 4.2):
//   ĐANG CÀI : báo "đã cài" mỗi 10 giây trong 3 phút đầu,
//              sau đó lặp: ngủ 5 phút, rồi báo mỗi 10 giây trong 1 phút
//   VỪA THÁO : báo "chưa cài" ngay, rồi báo lại thêm 3 lần cách nhau 3 giây
//   CHƯA CÀI : ngủ hẳn, chỉ thức khi cài quai
// =====================================================================

#include <Arduino.h>
#include <esp_sleep.h>

#include "battery.h"
#include "ble_beacon.h"
#include "buckle_sensor.h"
#include "config.h"
#include "helmet_protocol.h"
#include "sleep_manager.h"

#if DEBUG_SERIAL
#define LOG(...) Serial.printf(__VA_ARGS__)
#else
#define LOG(...)
#endif

// --- Biến trong bộ nhớ RTC: KHÔNG mất khi ngủ sâu (mất khi rút pin) ---
RTC_DATA_ATTR static uint8_t seq = 0;                // Số thứ tự gói
RTC_DATA_ATTR static bool was_buckled = false;       // Trạng thái quai lần thức trước
RTC_DATA_ATTR static uint8_t fast_wakes_left = 0;    // Còn bao nhiêu lần thức kiểu 10 giây
RTC_DATA_ATTR static uint8_t repeats_left = 0;       // Còn phải báo lại "chưa cài" bao nhiêu lần
RTC_DATA_ATTR static uint8_t empty_count = 0;        // Số lần thức liên tiếp đo thấy pin cạn

// Chữ mô tả lý do thức dậy, chỉ để in Serial
static const char* wake_reason() {
    switch (esp_sleep_get_wakeup_cause()) {
        case ESP_SLEEP_WAKEUP_GPIO:  return "quai doi";
        case ESP_SLEEP_WAKEUP_TIMER: return "hen gio";
        default:                     return "bat nguon";
    }
}

void setup() {
    setCpuFrequencyMhz(80);   // Hạ xung CPU cho đỡ tốn pin. BLE vẫn chạy được ở 80 MHz.

#if DEBUG_SERIAL
    Serial.begin(115200);
    // Lần bật nguồn đầu tiên: chờ 2 giây để kịp mở Serial monitor
    if (esp_sleep_get_wakeup_cause() == ESP_SLEEP_WAKEUP_UNDEFINED) delay(2000);
#endif

#if TEST_MODE
    // Chế độ thử: không chạy phần ngủ bên dưới, nhảy thẳng sang loop()
    Serial.println("=== CHE DO THU: khong ngu, phat BLE lien tuc ===");
    buckle_begin();
    return;
#endif

    // 1. Đọc quai và đo pin (đo pin TRƯỚC khi bật BLE: lúc phát BLE pin bị tụt tạm thời)
    buckle_begin();
    bool buckled = buckle_read_stable();
    uint32_t bat_mv = battery_read_mv();          // 0 = chưa đấu mạch đo pin
    uint8_t bat_pct = battery_percent(bat_mv);    // 255 = chưa đo

    // 2. Phát quảng bá
    LOG("[%s] quai: %s, pin: %lu mV (%u%%), seq=%u\n", wake_reason(),
        buckled ? "DA CAI" : "CHUA CAI", (unsigned long)bat_mv, bat_pct, seq);
    beacon_send(buckled, bat_pct, seq);
    seq++;   // 255 + 1 tự quay về 0

    // Pin cạn: đếm số lần liên tiếp đo thấy cạn. Đủ BATTERY_EMPTY_CONFIRM lần thì ngủ hẳn
    // để pin không xả sâu thêm. bat_mv = 0 (chưa đấu / đấu sai mạch đo) thì không tính.
    if (bat_mv > 0 && bat_mv < BATTERY_EMPTY_MV) {
        empty_count++;
    } else {
        empty_count = 0;
    }
    if (empty_count >= BATTERY_EMPTY_CONFIRM) {
        LOG("PIN CAN -> ngu han. Sac pin roi rut/cam lai jack de chay lai.\n");
#if DEBUG_SERIAL
        Serial.flush();
#endif
        sleep_forever();
    }

    // 3. Tính lần thức tiếp theo
    uint32_t timer_s = 0;                  // Chưa cài, đã báo đủ: không hẹn giờ
    if (buckled && !was_buckled) {
        fast_wakes_left = FAST_WAKES;      // Vừa cài quai: bắt đầu 3 phút gửi dày
    }
    was_buckled = buckled;

    if (buckled) {
        if (fast_wakes_left > 0) {
            fast_wakes_left--;
            timer_s = FAST_PERIOD_S;       // Đang gửi dày: 10 giây/lần
        } else {
            timer_s = SLOW_PERIOD_S;       // Hết đợt gửi dày: ngủ 5 phút
            fast_wakes_left = BURST_WAKES; // Ngủ dậy thì gửi dày 1 phút
        }
        repeats_left = UNBUCKLED_REPEATS;  // Nạp sẵn số lần báo lại, dành cho lúc tháo quai
    } else if (repeats_left > 0) {
        repeats_left--;                    // Vừa tháo: hẹn thức lại để báo thêm lần nữa
        timer_s = UNBUCKLED_PERIOD_S;
    }

    // 4. Ngủ
    if (timer_s > 0) {
        LOG("Ngu %lu giay (hoac toi khi quai doi)\n", (unsigned long)timer_s);
    } else {
        LOG("Ngu han, cho cai quai\n");
    }
#if DEBUG_SERIAL
    Serial.flush();
#endif
    sleep_now(buckled, timer_s);
}

void loop() {
#if TEST_MODE
    // Chế độ thử: mỗi ~0.5 giây đọc quai + đo pin, phát BLE, in ra Serial. Không ngủ, không tự tắt khi pin cạn.
    bool buckled = buckle_read_stable();
    uint32_t bat_mv = battery_read_mv();
    uint8_t bat_pct = battery_percent(bat_mv);
    Serial.printf("[thu] quai: %s, pin: %lu mV (%u%%), seq=%u\n",
                  buckled ? "DA CAI" : "CHUA CAI", (unsigned long)bat_mv, bat_pct, seq);
    beacon_send(buckled, bat_pct, seq);
    seq++;
    delay(200);
#endif
    // Khi TEST_MODE = 0 thì không bao giờ chạy tới đây: setup() luôn kết thúc bằng ngủ sâu.
}
