# Hướng dẫn build MeLửa-dyne v1.1.2 (ARA2 VST3 cho Cubase) trên GitHub

Mỗi bản update sẽ **tự động đổi tên cả thư mục `.vst3` lẫn file `.zip` artifact theo version** (bản này là `MeLuadyne_v1.1.2_ARA2_VST3_Windows_x64.zip` và bên trong là `MeLuadyne_v1.1.2.vst3`), giúp không bị trùng tên hay ghi đè/xóa mất bản cũ.

## Có gì mới ở v1.1.2
- **Sửa lỗi không play được voice trong Cubase**: cache toàn bộ audio vocal (tối đa 5 phút, hỗ trợ mono/stereo) trực tiếp trong RAM theo cơ chế bất biến không khóa (`SpinLock` snapshot), không gọi `ARAAudioSourceReader` trên audio thread nữa để tránh mất tiếng/silence trên Cubase; thêm fallback đọc `timeInSeconds` & quy đổi chênh lệch sample rate.
- **Thêm nghe thử trực tiếp (Audition & nút Play/Stop ▶/■)**: click/kéo nốt hoặc double-click để nghe thử đúng giọng vocal ở cao độ mới, và nút Play/Stop cạnh BPM để nghe cả câu vocal ngay cả khi transport Cubase đang dừng.
- **Sửa lỗi mất tên nốt trên thước `Key/Scale`**: hiển thị rõ tên nốt (`C`, `D`, `E`...) và số quãng tám ngay cả khi Lower Zone của Cubase thấp; tự động căn dọc gọn hơn để blob và phím đàn dễ nhìn.
- **Làm mượt hơn đường pitch đỏ & dây cung vàng**: giữ đường cong gọn trong blob, tránh đường nối văng qua khoảng nghỉ/bước nhảy lớn, loại bỏ nốt nhiễu quá ngắn và làm mượt nét vẽ tay `Draw` (bấm `Delete` để xóa đường vẽ tay trên nốt đang chọn).
- **Đổi `PLUGIN_CODE` thành `ML13` & `BUNDLE_ID` riêng (`v112`)** để cài song song với `v1.1.1` / `v1.1.0` mà không đè nhau.

## Cài đặt vào Cubase
1. Tải artifact **`MeLuadyne_v1.1.2_ARA2_VST3_Windows_x64.zip`** từ GitHub → tab **Actions**.
2. Giải nén sẽ được thư mục `MeLuadyne_v1.1.2_ARA2_VST3_Windows_x64/MeLuadyne_v1.1.2.vst3`.
3. Copy thư mục **`MeLuadyne_v1.1.2.vst3`** vào:
   - **Windows**: `C:\Program Files\Common Files\VST3\`
   - **macOS**: `~/Library/Audio/Plug-Ins/VST3/`
4. Mở Cubase → **Studio → VST Plug-in Manager → Rescan**.
5. Chọn 1 Audio Event vocal → **Audio → Extensions → MeLuadyne_v1.1.2**.
