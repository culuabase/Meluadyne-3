# Hướng dẫn build MeLửa-dyne v1.1.4 (ARA2 VST3 cho Cubase) trên GitHub

Mỗi bản update sẽ **tự động đổi tên cả thư mục `.vst3` lẫn file `.zip` artifact theo version** (bản này là `MeLuadyne_v1.1.4_ARA2_VST3_Windows_x64.zip` và bên trong là `MeLuadyne_v1.1.4.vst3`), giúp không bị trùng tên hay ghi đè/xóa mất bản cũ.

## Có gì mới ở v1.1.4
- **Sửa lỗi phát lại hơi bị giật trên Cubase**:
  - Fast-bypass hoàn toàn vòng lặp tổng hợp hạt khi phát nốt chưa chỉnh pitch/formant (giảm mạnh tải CPU audio thread).
  - Tăng tốc thuật toán căn pha `findAlignedGrainOffset` gấp 4 lần và bỏ qua khi độ lệch pitch rất nhỏ.
  - Nới ngưỡng reset khi tua (`seekThreshold`) lên `max(2048, numSamples * 4)` để tránh xóa nhầm bộ đệm hạt khi buffer Cubase dao động nhẹ.
  - Chờ chồng cửa sổ Hann đủ độ dày (`nrm > 0.35`) trước khi trộn tín hiệu đã chỉnh pitch để vào nốt mượt hơn.
  - Chỉ vẽ lại giao diện khi playhead/nốt/BPM thay đổi giúp Cubase chạy mượt hơn.
- **Thêm ô xám mục tiêu nốt (Gray Note Box) chuẩn Melodyne** cho công cụ **Pitch** và **Cut/Split** (gradient bạc xám nằm sau blob, viền tối rõ nét căn theo đúng hàng nửa cung).
- **Thêm đường gạch đứng kéo dài trên/dưới cho công cụ Cut/Split** giống hệt Melodyne (có tam giác đánh dấu khi rê chuột; **double-click vào vạch nối** giữa 2 nốt liền kề để gộp lại).
- **Đổi `PLUGIN_CODE` thành `ML15` & `BUNDLE_ID` riêng (`v114`)** để cài song song với các bản trước mà không bị đè.

## Cài đặt vào Cubase
1. Tải artifact **`MeLuadyne_v1.1.4_ARA2_VST3_Windows_x64.zip`** từ GitHub → tab **Actions**.
2. Giải nén sẽ được thư mục `MeLuadyne_v1.1.4_ARA2_VST3_Windows_x64/MeLuadyne_v1.1.4.vst3`.
3. Copy thư mục **`MeLuadyne_v1.1.4.vst3`** vào:
   - **Windows**: `C:\Program Files\Common Files\VST3\`
   - **macOS**: `~/Library/Audio/Plug-Ins/VST3/`
4. Mở Cubase → **Studio → VST Plug-in Manager → Rescan**.
5. Chọn 1 Audio Event vocal → **Audio → Extensions → MeLuadyne_v1.1.4**.
