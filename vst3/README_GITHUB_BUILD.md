# Hướng dẫn build MeLửa-dyne v1.1.6 (ARA2 VST3 cho Cubase) trên GitHub

Mỗi bản update sẽ **tự động đổi tên cả thư mục `.vst3` lẫn file `.zip` artifact theo version** (bản này là `MeLuadyne_v1.1.6_ARA2_VST3_Windows_x64.zip` và bên trong là `MeLuadyne_v1.1.6.vst3`), giúp không bị trùng tên hay ghi đè/xóa mất bản cũ.

## Có gì mới ở v1.1.6
- **Sửa triệt để lỗi giật âm thanh do nốt rời / khoảng hở giữa các nốt**:
  - Tự động **nối liền các nốt nhạc cùng câu hát** (khoảng hở ≤ 160ms hoặc bị chồng mép) sát cạnh nhau như Melodyne, đồng thời giữ lại cả các nốt nối ngắn (từ 60ms).
  - **Đồng bộ hoàn toàn độ trễ giữa tín hiệu gốc (dry) và tín hiệu chỉnh pitch (wet)**: trước đây khi playhead đi qua ranh giới nốt rời, engine trộn tín hiệu gốc chưa trễ với tín hiệu đã qua bộ hạt (~44ms), gây tiếng giật/nhảy cục ở mỗi đầu nốt.
  - **Nội suy mượt cao độ / formant / âm lượng qua các khoảng nghỉ ngắn** (lên tới 420ms) bằng sub-block 128 mẫu (~2.6ms) thay vì ngắt về `0` đột ngột giữa 2 nốt.
  - Tự động nối liền cả dữ liệu nốt cũ khi khôi phục từ project ARA2 đã lưu.
- **Đổi `PLUGIN_CODE` thành `ML17` & `BUNDLE_ID` riêng (`v116`)** để cài song song với các bản trước mà không bị đè.

## Cài đặt vào Cubase
1. Tải artifact **`MeLuadyne_v1.1.6_ARA2_VST3_Windows_x64.zip`** từ GitHub → tab **Actions**.
2. Giải nén sẽ được thư mục `MeLuadyne_v1.1.6_ARA2_VST3_Windows_x64/MeLuadyne_v1.1.6.vst3`.
3. Copy thư mục **`MeLuadyne_v1.1.6.vst3`** vào:
   - **Windows**: `C:\Program Files\Common Files\VST3\`
   - **macOS**: `~/Library/Audio/Plug-Ins/VST3/`
4. Mở Cubase → **Studio → VST Plug-in Manager → Rescan**.
5. Chọn 1 Audio Event vocal → **Audio → Extensions → MeLuadyne_v1.1.6**.
