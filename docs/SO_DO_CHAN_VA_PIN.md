# Sơ đồ chân và đo pin — Mũ bảo hiểm

Cập nhật: 30/11/2026 · Viết cho: Minh · **Không dùng mạch sạc TP4056 nữa** (chốt 30/11)

Ký hiệu trong file:
- ✅ **Đã có code**, đấu là chạy.
- 🆕 **Đề xuất, chưa có code**. Đấu sẵn cũng không sao, chờ Claude viết code.

---

## 0. Đấu để TEST NGAY (toàn điện trở 10k)

Cần: ESP32-C3 Super Mini, pin LiPo, lưỡi gà, **3 điện trở 10k**. Chưa cần tụ.
Lắp lên mũ dùng thật thì đổi **2 điện trở chia áp** (R1, R2) sang 470k + tụ 100nF, xem mục 1.

### 0.1 Sơ đồ mạch

Mạch gồm **2 nửa độc lập**, chỉ chung nhau dây **G** ở dưới cùng:

```
      NỬA TRÁI: nguồn + đo pin              NỬA PHẢI: đọc quai

      Pin + (đỏ)                                 chân 3.3
          │                                         │
          ●────────────── chân 5V                [R3 10k]
          │                                         │
       [R1 10k]                                     ●────────── chân 1  (QUAI)
          │                                         │
          ●────────────── chân 3  (ĐO PIN)       lưỡi gà
          │                                         │
       [R2 10k]                                     │
          │                                         │
      Pin − (đen) ───●──────────────────────────────●────────── chân G
```

Mỗi dấu `●` là **một điểm nối**: các dây gặp nhau ở đó được nối với nhau.

### 0.2 Ai nối với ai (dò từng chân khi cắm)

| Chân ESP32 | Những thứ cắm vào chân đó |
|---|---|
| **5V** | Dây đỏ của pin + một đầu **R1** |
| **3** | Đầu kia của **R1** + một đầu **R2** |
| **G** | Dây đen của pin + đầu kia của **R2** + một chân **lưỡi gà** |
| **1** | Chân kia của **lưỡi gà** + một đầu **R3** |
| **3.3** | Đầu kia của **R3** |

Đếm lại: mỗi linh kiện có **2 đầu**, mỗi đầu xuất hiện **đúng 1 lần** trong bảng trên. Thiếu hay thừa là cắm sai.

Thứ tự chân in trên mạch Super Mini thường là `5V – G – 3.3 – 4 – 3 – 2 – 1 – 0` ở một cạnh, nhưng có thể khác giữa các hãng. **Nhìn chữ in trên mạch** để cắm cho đúng.

### 0.3 Bảng các chân ESP32

| Chữ in trên mạch | GPIO | Nối với | Làm gì | Ghi chú |
|---|---|---|---|---|
| **5V** | — | Pin + (đỏ), R1 | Cấp điện vào | Pin nối thẳng, qua jack 2.54 |
| **G** | — | Pin − (đen), R2, lưỡi gà | Mass chung | Mọi dây "−" về đây |
| **3.3** | — | R3 | Nguồn 3.3 V cho điện trở kéo lên | **Không** cắm pin vào đây |
| **1** | GPIO 1 | Lưỡi gà, R3 | **Đọc quai** (cài = LOW) | Đánh thức chip từ ngủ sâu ✅ có code |
| **3** | GPIO 3 | R1, R2 | **Đo pin** (= ½ điện áp pin) | ✅ có code. Chưa đấu thì đặt `BATTERY_ENABLED 0` |
| 2 | GPIO 2 | — | **Không dùng** | Chân strapping, cắm vào dễ làm chip không khởi động |
| 8 | GPIO 8 | — | **Không dùng** | Strapping + đèn LED xanh trên mạch |
| 9 | GPIO 9 | — | **Không dùng** | Strapping + nút BOOT |
| 0, 4, 5, 6, 7, 10, 20, 21 | — | — | Còn trống | 20, 21 là RX/TX, để trống |

### 0.4 Bảng linh kiện

| Ký hiệu | Linh kiện | Chân 1 | Chân 2 | Có chiều không |
|---|---|---|---|---|
| R1 | Điện trở 10k (nâu – đen – cam) | 5V | 3 | Không |
| R2 | Điện trở 10k | 3 | G | Không |
| R3 | Điện trở 10k | 3.3 | 1 | Không |
| RC | Lưỡi gà | 1 | G | Không |
| Pin | LiPo 503035 | dây đỏ → 5V | dây đen → G | **CÓ**, cắm ngược là hỏng |

### 0.5 Kiểm tra bằng đồng hồ (V DC, cắm pin, rút USB)

| Đo giữa | Phải ra | Sai thì |
|---|---|---|
| 5V ↔ G | Điện áp pin, ví dụ 3.90 V | 0 V: pin hết hoặc jack lỏng |
| **3 ↔ G** | **Đúng nửa** điện áp pin, ví dụ 1.95 V | 0 V hoặc bằng điện áp pin: R1/R2 cắm sai hàng |
| 1 ↔ G, **không** nam châm | ~3.3 V | 0 V: R3 chưa nối lên 3.3 |
| 1 ↔ G, **có** nam châm | 0 V | Vẫn 3.3 V: lưỡi gà không đóng, thử xoay nam châm |

### 0.6 Lưu ý khi test với USB

Cắm USB (để xem Serial) thì **phải rút pin**. Khi đó chân 5V lấy điện từ USB (~5 V), nên chân 3 ra ~2.5 V.
ESP32 sẽ báo **"pin" khoảng 4.8–5.0 V**, tức là đang đo điện USB chứ không phải pin. Như vậy là **bình thường**: nó chứng tỏ mạch đo chạy đúng.

Muốn xem đo **pin thật** thì rút USB, cắm pin, rồi xem **byte 6** (% pin) trên nRF Connect hoặc trên Pi (`ble_scanner.py`).

---

## 1. Mũ: chỉ còn pin + ESP32 + điện trở + lưỡi gà

### 1.1 Bảng đấu dây

| Linh kiện | Chân linh kiện | Nối vào ESP32-C3 Super Mini | Trạng thái |
|---|---|---|---|
| **Pin LiPo 503035** | dây đỏ (+) | **5V** (qua jack 2.54 để rút ra được) | ✅ |
| | dây đen (−) | **GND** (qua jack 2.54) | ✅ |
| Công tắc lưỡi gà | chân 1 | **GPIO 1** | ✅ |
| | chân 2 | **GND** | ✅ |
| Điện trở **10 kΩ** (bắt buộc) | đầu 1 | **GPIO 1** | ✅ |
| | đầu 2 | **3V3** | ✅ |
| Điện trở **470 kΩ** (R1, đo pin) | đầu 1 | **5V** (= cực + của pin) | 🆕 |
| | đầu 2 | **GPIO 3** | 🆕 |
| Điện trở **470 kΩ** (R2, đo pin) | đầu 1 | **GPIO 3** | 🆕 |
| | đầu 2 | **GND** | 🆕 |
| Tụ **100 nF** (in số `104`) | chân 1 | **GPIO 3** | 🆕 |
| | chân 2 | **GND** | 🆕 |

### 1.2 Sơ đồ

```
                         ESP32-C3 SUPER MINI
                       ┌─────────────────────┐
   Pin + (đỏ) ──jack───┤ 5V                  │
                  │    │                     │
               [470k] R1                     │
                  │    │                     │
                  ├────┤ GPIO 3   (đo pin)  🆕
                  │    │                     │
               [470k] R2   ═╪═ 100nF         │
                  │         │                │
   Pin − (đen) ──jack──┴────┴──┬─────────────┤ GND
                               │             │
            ┌───── [10k] ──────┼─────────────┤ 3V3
            │                  │             │
            ├──────────────────┼─────────────┤ GPIO 1   (quai) ✅
            │                  │             │
            └── lưỡi gà ───────┘             │
                       └─────────────────────┘
```

Hiểu nhanh:
- **Pin:** `+` vào chân **5V**, `−` vào **GND**.
  - Mạch ESP32 có sẵn IC ổn áp, hạ 3.0–4.2 V của pin xuống 3.3 V cho chip.
- **GPIO 1 (quai):** điện trở 10k kéo lên 3V3, lưỡi gà kéo xuống GND.
- **GPIO 3 (đo pin):** nằm **giữa** 2 điện trở 470k nối từ cực `+` pin xuống GND. Tụ 100nF đặt song song với R2.

### 1.3 ⚠️ 3 điều cấm khi cắm pin thẳng vào ESP32

| Cấm | Vì sao |
|---|---|
| **Cắm pin vào chân 3V3** | Pin đầy là 4.2 V. Chân 3V3 chịu tối đa 3.6 V → **cháy chip**. Phải cắm vào **5V** |
| **Cắm USB khi pin đang nối** | USB đẩy 5 V ngược vào pin → **pin phồng, có thể cháy**. Luôn **rút jack pin trước**, rồi mới cắm USB nạp code |
| **Sạc pin bằng cách cắm USB vào ESP32** | ESP32 **không có mạch sạc**. Xem cách sạc ở mục 1.5 |

Vì vậy **vẫn nên giữ jack 2.54** giữa pin và ESP32. Rút jack ra là tách được pin để nạp code và để sạc.

### 1.4 Mất TP4056 thì mất gì

TP4056 đang làm 2 việc. Bỏ nó đi thì phải tự lo:

| Việc TP4056 làm | Bây giờ |
|---|---|
| **Sạc pin** | Sạc ngoài, xem mục 1.5 |
| **Chống xả cạn pin** (chip DW01 tự ngắt khi pin xuống ~2.5 V) | Còn hay không là tuỳ **pin có mạch bảo vệ riêng không**, xem dưới. Ngoài ra **firmware nên tự đo pin** (mục 3.2) để dừng trước khi pin cạn |

**Kiểm tra pin có mạch bảo vệ không:** bóc nhẹ lớp băng keo vàng ở đầu pin, chỗ 2 dây đi ra.
- Thấy **một mạch nhỏ xíu** (dài ~1–2 cm, có 1–2 con chip) → pin **có bảo vệ** ✅.
- Dây hàn **thẳng vào lá kim loại** của pin → **không có bảo vệ** ⚠️. Pin xả xuống dưới ~3.0 V là hỏng vĩnh viễn, nên bắt buộc phải làm mục 3.2.

### 1.5 Sạc pin thế nào

Rút jack ra khỏi ESP32, rồi chọn 1 trong các cách:

| Cách | Ghi chú |
|---|---|
| **Bộ sạc LiPo 1 cell rời** (loại cắm USB, có đèn báo đầy) | Đơn giản nhất. Chọn loại dòng sạc ≤ **0.5 A** cho pin 500 mAh |
| **Dùng lại module TP4056 làm "đế sạc" riêng** | Không gắn trên mũ: chỉ cắm pin vào lúc sạc, sạc xong rút ra cắm lại vào mũ |
| ❌ Cắm pin thẳng vào cục sạc điện thoại / chân 5V USB | **Không bao giờ.** LiPo sạc sai cách là phồng, cháy |

Sạc tới khi đèn báo đầy, hoặc đo bằng đồng hồ được **4.20 V**.

### 1.6 Vì sao chọn các chân này

| Chân | Lý do |
|---|---|
| GPIO 1 | C3 chỉ cho **GPIO 0–5** đánh thức chip từ ngủ sâu |
| GPIO 3 | Là chân **ADC1** (đọc được điện áp), còn trống. Không dùng GPIO 5 vì nó là ADC2, đọc kém tin cậy |
| **Tránh** GPIO 2, 8, 9 | Chân "strapping": chip đọc lúc khởi động, cắm linh kiện vào dễ làm chip không lên |
| **Tránh** GPIO 18, 19 | Dây USB, dùng để nạp code và Serial |

**Gỡ đèn đỏ báo nguồn** trên mạch ESP32 khi dùng thật. Nó ăn ~2 mA suốt ngày, pin chỉ trụ được khoảng 8 ngày.

---

## 2. Xe: Orange Pi 4 Pro (header 40 chân)

Số chân bên dưới là **số chân vật lý** (1–40) trên header, xếp theo kiểu Raspberry Pi: chân 1 ở góc có ô vuông.
Phần lớn Orange Pi xếp chân SPI giống Raspberry Pi. **Kiểm tra lại với manual Orange Pi 4 Pro** trước khi cắm.

### 2.1 Màn ST7789 1.54" (SPI)

| Chân màn | Chân Pi (vật lý) | Tên trên Pi | Ghi vào `config.py` |
|---|---|---|---|
| GND | **6** | GND | — |
| VCC | **1** | 3.3V | — |
| SCL | **23** | SPI CLK | — |
| SDA | **19** | SPI MOSI | — |
| CS | **24** | SPI CS0 | `SPI_DEVICE = 0` |
| DC | **18** (gợi ý) | GPIO bất kỳ | `LCD_DC_LINE = <số line>` |
| RST | **22** (gợi ý) | GPIO bất kỳ | `LCD_RST_LINE = <số line>` |
| BL | **17** | 3.3V | — (đèn nền luôn sáng) |

### 2.2 Còi

| Chân còi | Chân Pi (vật lý) | Ghi vào `config.py` |
|---|---|---|
| `+` / `I/O` / `S` | **16** (gợi ý) | `BUZZER_LINE = <số line>` |
| `−` / `GND` | **14** | — |
| `VCC` (nếu có) | **2** (5V) hoặc **1** (3.3V) | — |

Còi hút dòng lớn (> 20 mA) thì không cắm thẳng vào chân GPIO được, phải qua transistor. Phần lớn module còi bán sẵn đã có transistor trên mạch.

### 2.3 Sơ đồ header (nhìn từ trên xuống, chân 1 ở trên bên trái)

```
              3.3V  (1) ● ● (2)  5V    ← VCC còi (nếu cần 5V)
   VCC màn ──┘          ● ● (4)  5V
                        ● ● (6)  GND   ── GND màn
                        ● ● (8)
                   (9)  ● ● (10)
                        ● ● (12)
                        ● ● (14) GND   ── − còi
                        ● ● (16) GPIO  ── + còi       (gợi ý)
   BL màn ──  3.3V (17) ● ● (18) GPIO  ── DC màn      (gợi ý)
   SDA màn ── MOSI (19) ● ● (20) GND
                   (21) ● ● (22) GPIO  ── RST màn     (gợi ý)
   SCL màn ── CLK  (23) ● ● (24) CS0   ── CS màn
                        ● ● ...
```

### 2.4 Tìm "số line" để ghi vào `config.py`

`config.py` cần **số line** của chân, **không phải** số chân vật lý. Cách tìm trên Pi:

1. Xem manual Orange Pi 4 Pro, mục "40-pin": chân vật lý 16 có tên dạng `P<chữ><số>`, ví dụ `PC7`.
2. Đổi tên ra số line: (thứ tự chữ, A=0, B=1, C=2, …) × 32 + số.
   `PC7` → 2 × 32 + 7 = **71**.
3. Kiểm tra: chạy `gpioinfo` trên Pi, tìm line 71 xem có đúng tên `PC7` không.

Không chắc thì gửi Claude **ảnh bảng chân trong manual** hoặc kết quả `gpioinfo`.

Trước khi dùng màn còn phải **bật SPI**: `sudo orangepi-config` → System → Hardware → bật mục có chữ `spi` → khởi động lại. Kiểm tra bằng `ls /dev/spidev*`.

---

## 3. Đo pin mũ

Có 3 việc khác nhau, đừng nhầm:

| Việc | Để làm gì | Cần gì |
|---|---|---|
| **3.1 Đo điện áp bằng đồng hồ** | Biết ngay pin còn bao nhiêu % | Đồng hồ vạn năng. **Làm được ngay** |
| **3.2 ESP32 tự đo pin** | Màn trên xe báo "pin mũ yếu". **Không có TP4056 thì đây là cách duy nhất chống xả cạn** | 2 điện trở 470k + tụ 100nF + code 🆕 |
| **3.3 Đo dòng lúc ngủ** | Tính pin dùng được bao nhiêu ngày | Đồng hồ có thang µA |

### 3.1 Đo điện áp bằng đồng hồ (làm ngay)

1. Vặn đồng hồ sang **V DC**, thang **20 V**.
2. Que đỏ chạm **dây đỏ (+)**, que đen chạm **dây đen (−)** của pin. Đo ở chân jack là tiện nhất.
3. Đọc số rồi tra bảng:

| Điện áp | Pin còn khoảng | Ghi chú |
|---|---|---|
| 4.20 V | 100% | Vừa sạc đầy |
| 4.10 V | 90% | |
| 4.00 V | 80% | |
| 3.90 V | 65% | |
| 3.80 V | 45% | |
| 3.75 V | 30% | |
| 3.70 V | 15% | **Nên sạc** |
| 3.60 V | 5% | |
| 3.40 V | 0% | **Sạc ngay.** Xả sâu hơn làm pin LiPo nhanh hỏng |

Pin LiPo **không tụt đều**: từ 4.2 V xuống 3.8 V tụt nhanh, quanh 3.7–3.8 V đứng lâu, dưới 3.7 V lại tụt nhanh. Vì vậy phải tra bảng, không chia đều được.

**Đo lúc ESP32 đang ngủ** hoặc rút jack ra. Đo lúc ESP32 đang phát BLE thì điện áp bị tụt xuống tạm thời, đọc ra thấp hơn thật.

### 3.2 ESP32 tự đo pin 🆕 (nên làm, vì không còn TP4056)

**Nguyên lý:** ESP32 chỉ đọc được điện áp tới khoảng 2.5 V. Pin đầy là 4.2 V, nên phải **chia đôi** bằng 2 điện trở bằng nhau:

```
  Pin + 4.2 V ──[470k]──┬──[470k]── GND
                        │
                     GPIO 3  ← đọc được 4.2 / 2 = 2.1 V  ✔ (dưới 2.5 V)
```

ESP32 đọc ra 2.1 V, **nhân 2** ra 4.2 V, tra bảng ở 3.1 ra **100%**.

**Vì sao 470k mà không dùng 10k cho dễ mua?** 2 điện trở này nối **suốt ngày** từ pin xuống GND, nên luôn có dòng rò:

| Cặp điện trở | Dòng rò | Tốn mỗi ngày | So với tổng ~2.6 mAh/ngày của mũ |
|---|---|---|---|
| 2 × 10 kΩ | 210 µA | 5 mAh | **Gấp gần 3 lần mức tốn**, pin chỉ còn ~7 tuần ❌ |
| 2 × 100 kΩ | 21 µA | 0.5 mAh | +19% |
| **2 × 470 kΩ** | **4.5 µA** | **0.1 mAh** | **+4%, không đáng kể** ✅ |

**Tụ 100 nF để làm gì?** Điện trở lớn quá thì ESP32 đọc bị chập chờn. Tụ giữ điện áp ổn định đúng lúc chip đọc.

**Code sẽ làm gì** (Claude viết khi Minh đồng ý):
1. Mỗi lần thức dậy, **trước khi bật BLE** (lúc pin chưa bị tụt), đọc GPIO 3 tám lần rồi lấy trung bình.
2. Nhân 2 ra điện áp pin, tra bảng ở 3.1 ra %.
3. Ghi % vào **byte 6** của gói tin. Byte này đã có chỗ sẵn, hiện đang gửi 255 = "chưa đo".
4. **Pin dưới 3.40 V (0%)**: gửi lần cuối báo pin cạn, rồi **ngủ hẳn, không thức dậy nữa**. Như vậy ESP32 gần như không xả pin thêm. Pi sẽ báo "không thấy mũ" và bạn biết phải sạc.
5. Phía Pi: pin dưới **20%** thì màn "ĐÃ CÀI" hiện thêm dòng **"PIN MŨ YẾU: xx%"** (đã viết 04/12).

Gói tin và `ble_scanner.py` trên Pi **không phải đổi gì**, vì byte 6 đã có sẵn chỗ.

Muốn hiệu chỉnh cho chuẩn: đo pin bằng đồng hồ (3.1) rồi so với số ESP32 in ra Serial. Lệch đều một khoảng thì chỉnh hệ số trong `config.h`.

### 3.3 Đo dòng lúc ngủ (để tính pin dùng bao lâu)

Đây là bước 12 trong [LUONG_HOAT_DONG.md](LUONG_HOAT_DONG.md).

1. Nạp firmware với **`TEST_MODE 0`** và **`DEBUG_SERIAL 0`**. Rút USB ra.
2. Vặn đồng hồ sang thang **mA**. Cắm que đỏ vào lỗ **mA**, không phải lỗ V.
3. **Mắc nối tiếp**: rút dây đỏ (+) của pin ra khỏi jack. Que đỏ chạm dây đỏ của pin, que đen chạm chân 5V của ESP32.
   (Đồng hồ nằm "chắn giữa" đường điện, dòng đi qua đồng hồ.)
4. Không có nam châm thì ESP32 ngủ hẳn. Chờ vài giây rồi đọc số.
   - Số quá nhỏ, hiện `0.00` thì chuyển sang thang **µA**.
   - Khi ESP32 thức dậy phát BLE, dòng nhảy lên ~30–100 mA trong tích tắc. Thang µA có thể báo quá tải, bình thường.
5. Gửi Claude 2 số đo: **trước** và **sau** khi gỡ đèn nguồn.

Cách đọc kết quả:

| Dòng lúc ngủ | Pin 500 mAh dùng được khoảng |
|---|---|
| ~2 mA (còn đèn nguồn) | 8 ngày |
| ~100 µA | khoảng 3.5 tháng |
| ~50 µA | khoảng 5 tháng |

(Đã tính cả các lần thức dậy và điện trở 10k, đi 2 tiếng/ngày, dùng 80% pin.)
