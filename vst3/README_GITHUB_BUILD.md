# Hướng dẫn build MeLửa-dyne v1.1.7 (ARA2 VST3 cho Cubase) trên GitHub

Mỗi bản update sẽ **tự động đổi tên cả thư mục `.vst3` lẫn file `.zip` artifact theo version** (bản này là `MeLuadyne_v1.1.7_ARA2_VST3_Windows_x64.zip` và bên trong là `MeLuadyne_v1.1.7.vst3`), giúp không bị trùng tên hay ghi đè/xóa mất bản cũ.

## Có gì mới ở v1.1.7
- **Nâng cấp mạnh cơ chế nhận diện nốt nhạc (YIN)**:
  - Lọc bỏ DC offset & tiếng ù trầm dưới 65 Hz trước khi phân tích để không bị bắt nhầm.
  - Tính YIN **độ phân giải đầy đủ** + chọn đáy hài sâu nhất thay vì vồ nhầm đáy phụ.
  - **Ngưỡng RMS thích ứng (adaptive noise floor)** giúp bắt đủ cả đoạn hát nhỏ/đuôi nốt nhẹ lẫn đoạn cao trào mạnh.
  - **Tự sửa lỗi nhảy quãng tám (±12 nửa cung)** và xác nhận 2 frame liên tiếp khi tách bước nửa cung (`0.85 st`) để tách chính xác nốt luyến liền kề.
- **Kích hoạt & hoàn thiện các cơ chế gốc còn thiếu**:
  - **Attack Speed** & **Fade / Transition** giờ thực sự tạo đường bao âm thanh trực tiếp khi phát lại.
  - **Chọn đúng Audio Event đang active trong Cubase** (`getEffectiveSelection`) khi có nhiều clip vocal.
  - **Tự động thử phân tích lại** nếu Cubase chưa cấp quyền đọc audio ngay lúc vừa mở editor.
  - **Menu Algorithm** (`Melodic` / `Universal` / `Percussive`) đã được nối logic chọn, lưu trạng thái và phân tích lại.
- **Đổi công cụ Draw Line thành hình cây cọ nhọn** (cả icon thanh công cụ lẫn con trỏ chuột trên plugin VST3 và bản web), đặt điểm vẽ chính xác ngay **đầu nhọn của cọ**.
- **Đổi `PLUGIN_CODE` thành `ML18` & `BUNDLE_ID` riêng (`v117`)** để cài song song với các bản trước mà không bị đè.

## Cài đặt vào Cubase
1. Tải artifact **`MeLuadyne_v1.1.7_ARA2_VST3_Windows_x64.zip`** từ GitHub → tab **Actions**.
2. Giải nén sẽ được thư mục `MeLuadyne_v1.1.7_ARA2_VST3_Windows_x64/MeLuadyne_v1.1.7.vst3`.
3. Copy thư mục **`MeLuadyne_v1.1.7.vst3`** vào:
   - **Windows**: `C:\Program Files\Common Files\VST3\`
   - **macOS**: `~/Library/Audio/Plug-Ins/VST3/`
4. Mở Cubase → **Studio → VST Plug-in Manager → Rescan**.
5. Chọn 1 Audio Event vocal → **Audio → Extensions → MeLuadyne_v1.1.7**.
