# Mũ bảo hiểm ATGT: ghi chú cho Claude Code

File này để Claude Code trên máy nào (laptop Windows, Orange Pi) cũng nắm được dự án.
Đổi quyết định hay xong bước nào thì sửa file này và `docs/LUONG_HOAT_DONG.md`.

## Làm việc với Minh

- Minh phụ trách phần mũ bảo hiểm. Trả lời bằng **tiếng Việt, đơn giản**, giải thích từ kỹ thuật.
- Chú thích trong code bằng tiếng Việt.
- Minh **tự build và nạp** firmware ESP32. Đưa từng bước, không tự chạy `pio`, trừ khi Minh bảo.
- Đấu dây do Minh làm. Không đoán số chân: hỏi Minh cắm chân nào, rồi đối chiếu với `gpioinfo`.

## Hệ thống

Mở chìa mà chưa cài quai mũ thì xe kêu còi và hiện cảnh báo.

- `firmware/`: ESP32-C3 trên mũ. Đọc công tắc từ, phát quảng bá BLE (không kết nối), ngủ sâu.
- `pi/`: Orange Pi 4 Pro trên xe. Nghe BLE, điều khiển còi và màn ST7789.
- `ble_test/`: bản thử cũ, Pi không đọc được. Không dùng cho sản phẩm.

Trong `pi/`: `ble_scanner.py` nhận gói → `helmet_monitor.py` quyết định → `buzzer.py`, `display.py`.
Mọi thứ cần chỉnh nằm ở `pi/config.py`.

## Đã chốt (04/12/2026)

- Vừa cài quai: gửi mỗi 10 giây trong 3 phút. Sau đó lặp: ngủ 5 phút, gửi mỗi 10 giây trong 1 phút.
- Tháo quai: báo ngay, nhắc lại 3 lần cách 3 giây, rồi ngủ tới khi cài lại.
- Pi chờ mũ 15 giây lúc khởi động. Đang cài mà im quá 7 phút (`LOST_AFTER_S = 420`) thì báo mất tín hiệu.
- Pin mũ dưới 20%: màn hiện "PIN MŨ YẾU", không kêu còi.
- Đã biết và chấp nhận: cài quai hơn ~2 phút rồi mới mở chìa thì còi có thể kêu oan tối đa ~5 phút.

Đổi nhịp ở `firmware/include/config.h` thì phải xem lại `WAIT_FIRST_S`, `LOST_AFTER_S` ở `pi/config.py`.
Đổi gói tin thì sửa cả `helmet_protocol.h`, `ble_scanner.py` và `docs/giao_tiep/mu_bao_hiem_ble.md`.

## Hiện trạng

Code đã có đủ, **chưa phần nào được xác nhận chạy trên phần cứng**. Firmware đang để `TEST_MODE 1` (không ngủ, phát liên tục).

Việc tiếp theo trên Pi:
1. Cài thư viện (`README.md` mục 2), chạy `sudo python3 ble_scanner.py`, chép MAC vào `HELMET_MAC`.
2. **Còi:** code đã có trong `pi/buzzer.py`, không cần viết lại. Còn thiếu: loại còi (code cần còi **chủ động**) và chân cắm. Tìm số line, điền `BUZZER_LINE`, thử `sudo python3 buzzer.py`.
3. Màn ST7789: bật SPI, điền `LCD_DC_LINE`, `LCD_RST_LINE`, `DISPLAY_ENABLED = True`, thử `sudo python3 display.py`.
4. Chạy `sudo python3 helmet_monitor.py`, ổn rồi mới cài `helmet-monitor.service` (kiểm tra `WorkingDirectory`).

## Tài liệu

- `../docs/LUONG_HOAT_DONG.md`: đọc trước. Luồng hoạt động, hiện trạng, các bước.
- `../docs/SO_DO_CHAN_VA_PIN.md`: đấu dây mũ và Pi (còi ở mục 2.2), đo pin.
- `../docs/KE_HOACH_MU_BAO_HIEM.md`: lý do chọn, tính pin.
- `README.md`: cài đặt và chạy thử.

## Git

Nhánh làm việc: `mu-bao-hiem-quang-ba`. Không đẩy thẳng vào `main`, repo này cả nhóm dùng chung.
Làm trên 2 máy: `git pull` trước khi sửa, sửa xong thì commit và push khi Minh đồng ý.
