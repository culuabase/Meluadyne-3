# Hướng dẫn build MeLửa-dyne v1.1.3 (ARA2 VST3 cho Cubase) trên GitHub

Mỗi bản update sẽ **tự động đổi tên cả thư mục `.vst3` lẫn file `.zip` artifact theo version** (bản này là `MeLuadyne_v1.1.3_ARA2_VST3_Windows_x64.zip` và bên trong là `MeLuadyne_v1.1.3.vst3`), giúp không bị trùng tên hay ghi đè/xóa mất bản cũ.

## Có gì mới ở v1.1.3
- **Sửa triệt để lỗi bị rè khi nhấn Stop trong Cubase**: chỉ render vùng vocal khi transport Cubase đang phát (`isPlaying`) hoặc đang export offline; khi nhấn dừng, plugin tự fade-out êm ~2.6ms rồi xóa sạch bộ đệm hạt (`pitchEngine.reset()`) để không lặp lại mẫu 10ms gây tiếng rè.
- **Xóa sạch bộ đệm khi tua/nhảy thanh playhead**: nhảy tới vị trí mới không còn tiếng bụp/nhiễu từ đoạn trước, trong khi thanh playhead cam vẫn cập nhật mượt cả khi dừng.
- **Chống spike & chống clipping đầu ra**: làm mượt đoạn kết của tính năng nghe thử (audition/preview), thêm kiểm tra giá trị hữu hạn và giới hạn biên độ an toàn trong `PitchEngine`.
- **Hoàn thiện đường pitch đỏ**: ngắt đoạn tự nhiên ở các bước nhảy quãng rộng (> 6 nửa cung) để đường pitch gọn đẹp hơn trong blob.
- **Đổi `PLUGIN_CODE` thành `ML14` & `BUNDLE_ID` riêng (`v113`)** để cài song song với các bản trước mà không bị đè.

## Cài đặt vào Cubase
1. Tải artifact **`MeLuadyne_v1.1.3_ARA2_VST3_Windows_x64.zip`** từ GitHub → tab **Actions**.
2. Giải nén sẽ được thư mục `MeLuadyne_v1.1.3_ARA2_VST3_Windows_x64/MeLuadyne_v1.1.3.vst3`.
3. Copy thư mục **`MeLuadyne_v1.1.3.vst3`** vào:
   - **Windows**: `C:\Program Files\Common Files\VST3\`
   - **macOS**: `~/Library/Audio/Plug-Ins/VST3/`
4. Mở Cubase → **Studio → VST Plug-in Manager → Rescan**.
5. Chọn 1 Audio Event vocal → **Audio → Extensions → MeLuadyne_v1.1.3**.
