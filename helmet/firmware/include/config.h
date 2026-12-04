#pragma once

// =====================================================================
// config.h — mọi con số có thể chỉnh của firmware mũ nằm ở đây.
// =====================================================================

// ---------- Phần cứng ----------
// Chân đọc công tắc quai. ESP32-C3 chỉ đánh thức từ ngủ sâu được bằng GPIO 0–5.
// Đấu dây:  GPIO 1 ── công tắc từ ── GND
//           GPIO 1 ── điện trở 10 kΩ ── 3V3   (BẮT BUỘC, xem giải thích bên dưới)
// Cài quai = công tắc đóng = chân về LOW.
//
// Vì sao bắt buộc điện trở 10 kΩ?
//   Lúc ngủ sâu mà quai đang cài, thư viện ESP tự bật điện trở kéo XUỐNG ~45 kΩ
//   bên trong chip. Tháo quai ra thì chân vẫn bị kéo về LOW -> chip không thức.
//   Điện trở ngoài 10 kΩ kéo LÊN mạnh hơn hẳn 45 kΩ -> chân lên HIGH -> chip thức.
//   Nếu test tháo quai mà mũ không báo ngay thì đổi sang 4.7 kΩ.
#define BUCKLE_PIN 1

// Đọc lại chân cho tới khi giá trị đứng yên đủ chừng này ms (lọc dội)
#define BUCKLE_STABLE_MS 50
// Đọc lâu nhất chừng này ms, quá thì lấy giá trị cuối (phòng công tắc rung mãi)
#define BUCKLE_READ_TIMEOUT_MS 500

// ---------- Đo pin ----------
// CÔNG TẮC ĐO PIN:
//   1 = đã đấu 2 điện trở vào GPIO 3 -> đo pin, pin cạn thì tự ngủ hẳn.
//   0 = chưa đấu / tháo mạch đo pin  -> không đo, gửi 255 "chưa đo", không bao giờ ngủ hẳn vì pin.
// Chưa đấu thì PHẢI để 0: chân để trống đọc ra số lung tung, mũ có thể tưởng pin cạn rồi ngủ luôn.
#define BATTERY_ENABLED 1

// Đấu dây:  Pin + (chân 5V) ── R1 ── GPIO 3 ── R2 ── GND
//   Test: R1 = R2 = 10 kΩ.  Dùng thật: R1 = R2 = 470 kΩ + tụ 100 nF từ GPIO 3 xuống GND.
//   Chỉ cần R1 = R2 thì chân 3 luôn bằng đúng 1/2 điện áp pin -> nhân 2 là ra điện áp pin.
// Chi tiết: docs/SO_DO_CHAN_VA_PIN.md
#define BATTERY_PIN 3
#define BATTERY_DIVIDER 2.0f    // (R1 + R2) / R2. Hai điện trở bằng nhau -> 2
#define BATTERY_CAL 1.00f       // Hiệu chỉnh: = (số đồng hồ đo) / (số ESP32 in ra). Lệch 3% thì sửa 1.03
#define BATTERY_SAMPLES 8       // Đọc 8 lần lấy trung bình cho đỡ nhiễu
// Dưới mức này coi là pin cạn: gửi báo lần cuối rồi ngủ hẳn, không thức nữa (giữ pin khỏi hỏng)
#define BATTERY_EMPTY_MV 3400
// Phải đo thấy cạn chừng này lần thức LIÊN TIẾP mới ngủ hẳn (tránh 1 lần đọc nhiễu làm mũ "chết")
#define BATTERY_EMPTY_CONFIRM 3
// Đọc ra thấp hơn mức này = chưa đấu / đấu sai mạch đo pin (pin thật dưới 3.0 V thì chip đã không chạy nổi).
// Khi đó gửi 255 "chưa đo" và KHÔNG ngủ hẳn.
#define BATTERY_MIN_VALID_MV 3000

// ---------- BLE quảng bá ----------
// Tên mũ, hiện trong app nRF Connect. Pi lọc theo MAC chứ không theo tên.
#define HELMET_NAME "ATGT-HELMET-01"

// Mỗi lần thức dậy phát trong bao lâu (ms)
#define ADV_BURST_MS 300
// Khoảng cách giữa 2 gói, đơn vị 0.625 ms. 48 x 0.625 = 30 ms -> ~10 gói trong 300 ms
#define ADV_INTERVAL_UNITS 48

// ---------- Nhịp thức dậy ----------
// Đang cài quai, 3 phút đầu: thức mỗi 10 giây, để mở chìa là Pi nghe thấy ngay.
// (3 phút = khoảng 2 phút để mở chìa + 20–40 giây Pi khởi động)
// Đổi FAST_PERIOD_S thì xem lại WAIT_FIRST_S trong helmet/pi/config.py (phải lớn hơn số này).
#define FAST_PERIOD_S 10
#define FAST_WAKES 18       // 18 lần x 10 giây = 3 phút
// Sau đó lặp mãi: ngủ 5 phút -> gửi dày 1 phút (10 giây/lần) -> ngủ 5 phút -> ...
// Đổi 2 số này thì sửa cả LOST_AFTER_S trong helmet/pi/config.py
// (phải lớn hơn 5 phút ngủ + 1 phút gửi dày, cộng thêm ít nhất 30 giây).
#define SLOW_PERIOD_S 300
#define BURST_WAKES 6       // 6 lần x 10 giây = 1 phút
// Tháo quai: báo ngay 1 lần, rồi báo lại thêm 3 lần cách nhau 3 giây (phòng Pi lỡ), sau đó ngủ hẳn.
#define UNBUCKLED_REPEATS 3
#define UNBUCKLED_PERIOD_S 3

// ---------- Gỡ lỗi ----------
// 1 = in Serial để xem trên laptop. Khi chạy bằng pin thật thì đặt 0 cho đỡ tốn.
#define DEBUG_SERIAL 1

// 1 = CHẾ ĐỘ THỬ: không ngủ, phát BLE liên tục, in Serial mỗi giây.
//     Dùng để kiểm tra bằng điện thoại (nRF Connect) và Serial monitor.
// 0 = chạy thật: ngủ sâu, tiết kiệm pin. NHỚ đổi về 0 trước khi lắp lên mũ.
#define TEST_MODE 1
