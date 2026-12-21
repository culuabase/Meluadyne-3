# Hướng dẫn build MeLửa-dyne v1.1.0 (ARA2 VST3 cho Cubase) trên GitHub

Mỗi bản update sẽ **tự động đổi tên cả thư mục `.vst3` lẫn file `.zip` artifact theo version** (ví dụ bản này là `MeLuadyne_v1.1.0_ARA2_VST3_Windows_x64.zip` và bên trong là `MeLuadyne_v1.1.0.vst3`), giúp không bị trùng tên hay ghi đè/xóa mất bản cũ.

## Có gì mới ở v1.1.0
- Làm lại toàn bộ giao diện VST3 theo đúng giao diện web MeLửa-dyne Studio (hỗ trợ cả **Classic Light** & **Dark Studio** trong menu `Options`).
- Thanh Menu phẳng, thanh Toolbar responsive **không bị cắt nút `Fit`** ở Cubase Lower Zone, cụm 3 nút mode (Tuned / Bypass / `#`), thanh 7 công cụ vector chuẩn + bảng chuột phải 14 công cụ giống hệt bản web.
- Thước `Key/Scale` 3 cột (`440 | Key/Scale | Oct`) có mũi tên căn nốt + thước thời gian `Bar.Beat` đồng bộ **BPM trực tiếp từ Cubase**.
- Vẽ blob hữu cơ mượt bằng đường cong Bézier + mép cắt phẳng giữa 2 nốt liền kề + đổ bóng + gradient nhiệt 9 điểm (nốt đúng scale / lệch scale xanh dương / âm gió gạch chéo / bypass).
- Sửa lỗi **đường pitch đỏ bị văng khỏi blob**, nối thành 1 đường liền mượt có viền trắng nổi; sửa dây cung vàng chuyển nốt mượt hơn.
- Sửa triệt để lỗi **data race / crash / cấp phát bộ nhớ trên audio thread** (dùng snapshot bất biến an toàn), sửa lỗi méo tiếng ở khoảng nghỉ giữa các chữ, và lưu/khôi phục dữ liệu ARA2 khi save project Cubase.

## Cài đặt vào Cubase
1. Tải artifact **`MeLuadyne_v1.1.0_ARA2_VST3_Windows_x64.zip`** từ GitHub → tab **Actions**.
2. Giải nén sẽ được thư mục `MeLuadyne_v1.1.0_ARA2_VST3_Windows_x64/MeLuadyne_v1.1.0.vst3`.
3. Copy thư mục **`MeLuadyne_v1.1.0.vst3`** vào:
   - **Windows**: `C:\Program Files\Common Files\VST3\`
   - **macOS**: `~/Library/Audio/Plug-Ins/VST3/`
4. Mở Cubase → **Studio → VST Plug-in Manager → Rescan**.
5. Chọn 1 Audio Event vocal → **Audio → Extensions → MeLuadyne_v1.1.0**.

*(Bản v1.1.0 có `PLUGIN_CODE` là `ML11` và `BUNDLE_ID` riêng nên có thể cài song song cùng v1.0.0 mà không bị đè).*
