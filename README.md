# Hệ thống Đèn Giao Thông 2 Tuyến Đường trên XNUCLEO-F103RB (CO3009)

## 1. Giới thiệu
Dự án hiện thực hệ thống điều khiển đèn giao thông cho ngã tư 2 tuyến đường trên mạch **XNUCLEO-F103RB** (`STM32F103RB`), sử dụng bộ lập lịch hợp tác (Cooperative Scheduler) với `SCH_Update` đạt độ phức tạp $O(1)$ (cài đặt bằng danh sách liên kết trên pool tĩnh) và hỗ trợ tác vụ one-shot.

### Các chức năng chính
- **Chế độ Tự động (AUTO):** Luân phiên 4 pha đèn giữa 2 tuyến kèm đếm ngược thời gian trên LCD 16x2.
- **Chế độ Bằng tay (MANUAL):** Cho phép người dùng chuyển trực tiếp pha đèn giữa 2 tuyến bằng nút nhấn.
- **Chế độ Chỉnh thời gian (TUNING):** Tùy chỉnh thời gian đèn Đỏ, Vàng, Xanh (1–99s), đèn đang chỉnh nhấp nháy 1 Hz, tự động ràng buộc $T_{\text{Đỏ}} = T_{\text{Xanh}} + T_{\text{Vàng}}$.
- **Giám sát môi trường (DHT20 + LCD I2C):** Đọc nhiệt độ và độ ẩm qua I2C1 và cập nhật định kỳ lên LCD.

## 2. Thông tin nhóm
- **Nhóm:** `[XX]` – Lớp `[L0x]`
- Thành viên 1: `[Họ và tên]` – MSSV: `[MSSV]`
- Thành viên 2: `[Họ và tên]` – MSSV: `[MSSV]`
- Thành viên 3: `[Họ và tên]` – MSSV: `[MSSV]`

## 3. Cấu trúc mã nguồn
```
TrafficLight/
├── Core/
│   ├── Inc/
│   │   ├── scheduler.h        # Bộ lập lịch O(1) (static-pool linked list)
│   │   ├── software_timer.h   # Bộ định thời phần mềm
│   │   ├── button.h           # Driver nút nhấn (shift-register debounce)
│   │   ├── traffic_light.h    # Driver đèn giao thông (LUT 2-bit)
│   │   ├── dht20.h            # Driver cảm biến DHT20 (I2C1)
│   │   ├── lcd.h              # Driver LCD 16x2 I2C (HD44780 4-bit)
│   │   ├── global.h           # Ngữ cảnh hệ thống (SystemContext_t) & giao diện LCD
│   │   ├── fsm_automatic.h    # Máy trạng thái chế độ Tự động (table-driven)
│   │   ├── fsm_manual.h       # Máy trạng thái chế độ Bằng tay
│   │   └── fsm_tuning.h       # Máy trạng thái chế độ Chỉnh thời gian
│   └── Src/                   # Các file cài đặt .c tương ứng và main.c
├── BTL_TrafficLight.ioc       # Cấu hình chân và ngoại vi STM32CubeMX
└── README.md
```

## 4. Hướng dẫn Build và Nạp chương trình
1. Clone repository về máy:
   ```bash
   git clone https://github.com/<tai-khoan>/<ten-repo>.git
   ```
2. Mở **STM32CubeIDE** → `File` → `Open Projects from File System...` → chọn thư mục `TrafficLight`.
3. Kiểm tra cấu hình trong `BTL_TrafficLight.ioc`: board **NUCLEO-F103RB**, `SYS → Debug: Serial Wire`.
4. Nhấn `Ctrl + B` để Build và `Run` để nạp chương trình xuống mạch qua ST-LINK (SWD).

## 5. Hướng dẫn vận hành
- **`BTN_0` (D7 / PA8 – `BTN_MODE`):** Chuyển chế độ tuần tự `AUTO` → `MANUAL` → `TUNING` → `AUTO`.
- **`BTN_1` (D8 / PA9 – `BTN_NEXT`):**
  - Trong `MANUAL`: đảo pha đèn giữa `(Đỏ 1 – Xanh 2)` và `(Xanh 1 – Đỏ 2)`.
  - Trong `TUNING`: lưu tạm và chuyển đèn cần chỉnh `RED` → `AMBER` → `GREEN` → `RED`.
- **`BTN_2` (D9 / PC7 – `BTN_INC`):** Tăng thời gian đèn đang chỉnh thêm 1 giây (trong `TUNING`).
- **`BTN_3` (D10 / PB6 – `BTN_DEC`):** Giảm thời gian đèn đang chỉnh đi 1 giây (trong `TUNING`).
