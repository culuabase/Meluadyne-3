# Hướng dẫn build MeLửa-dyne v1.1.9 (ARA2 VST3 cho Cubase) trên GitHub

Mỗi bản update sẽ **tự động đổi tên cả thư mục `.vst3` lẫn file `.zip` artifact theo version** (bản này là `MeLuadyne_v1.1.9_ARA2_VST3_Windows_x64.zip` và bên trong là `MeLuadyne_v1.1.9.vst3`), giúp không bị trùng tên hay ghi đè/xóa mất bản cũ.

## Có gì mới ở v1.1.9
- **Nhấp chuột 2 lần vào khoảng trống để Play/Stop riêng vocal** (không phát chung nhạc nền Cubase):
  - Double-click vào chỗ trống sẽ phát ngay vocal tại vị trí vừa bấm.
  - Double-click lần nữa để dừng ngay.
- **Đưa mặc định chuyển nốt đường line vàng về mức bình thường (`20%` thay vì `50%`)**:
  - Giảm độ kéo rộng, độ dày và độ cong luyến mặc định để đường chuyển nốt gọn, tự nhiên hơn như Melodyne.
- **Phân tích đủ cả các khoảng âm thanh nhỏ / hơi thở / phụ âm bị cắt trước đó**:
  - Hạ ngưỡng RMS & độ tin cậy YIN để bắt cả đoạn hát nhẹ, nhỏ.
  - Giảm độ dài tối thiểu xuống 40ms và giữ lại các vùng phụ âm / âm gió / hơi thở (`sibilant`) thành các nốt chỉnh sửa được thay vì cắt bỏ.
- **Sửa lỗi công cụ Brush Draw (cọ nhọn)**:
  - Tắt lớp phủ handle kiểu Vovious khi chọn công cụ cọ vẽ để không bị cướp thao tác kéo.
  - Cho phép **vẽ tự do cả ra ngoài nốt lẫn kéo xuyên qua nhiều nốt**, tự động áp đường vẽ lên tất cả các nốt nằm trong vùng vừa vẽ (`±6` nửa cung).
- **Đổi `PLUGIN_CODE` thành `ML20` & `BUNDLE_ID` riêng (`v119`)** để cài song song với các bản trước mà không bị đè.

## Cài đặt vào Cubase
1. Tải artifact **`MeLuadyne_v1.1.9_ARA2_VST3_Windows_x64.zip`** từ GitHub → tab **Actions**.
2. Giải nén sẽ được thư mục `MeLuadyne_v1.1.9_ARA2_VST3_Windows_x64/MeLuadyne_v1.1.9.vst3`.
3. Copy thư mục **`MeLuadyne_v1.1.9.vst3`** vào:
   - **Windows**: `C:\Program Files\Common Files\VST3\`
   - **macOS**: `~/Library/Audio/Plug-Ins/VST3/`
4. Mở Cubase → **Studio → VST Plug-in Manager → Rescan**.
5. Chọn 1 Audio Event vocal → **Audio → Extensions → MeLuadyne_v1.1.9**.
