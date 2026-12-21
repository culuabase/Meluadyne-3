# Hướng dẫn build MeLửa-dyne v1.1.5 (ARA2 VST3 cho Cubase) trên GitHub

Mỗi bản update sẽ **tự động đổi tên cả thư mục `.vst3` lẫn file `.zip` artifact theo version** (bản này là `MeLuadyne_v1.1.5_ARA2_VST3_Windows_x64.zip` và bên trong là `MeLuadyne_v1.1.5.vst3`), giúp không bị trùng tên hay ghi đè/xóa mất bản cũ.

## Có gì mới ở v1.1.5
- **Con trỏ chuột đổi theo hình icon của tool đang chọn** (cả bản VST3 Cubase lẫn bản web):
  - Khi chuyển tool trên thanh công cụ, bảng tool chuột phải, hoặc phím tắt (`1–7`, `M`, `D`, `S`, `A`, `F`, `H`, `Z`), con trỏ chuột lập tức đổi thành đúng biểu tượng của tool đó với viền trắng sắc nét (hiển thị rõ trên cả nền sáng và tối).
- **Khung tool nổi kiểu Vovious khi rê chuột vào nốt nhạc** (trên plugin VST3 Cubase):
  - Khung góc bo tròn ôm sát nốt với đầy đủ tay kéo nhanh: **Drift / Gain / Formant** (hàng trên), **Trim Start / End** (2 cạnh bên), **Smooth / Modulation (chấm tròn) / Fade** (hàng dưới).
  - **2 nút tròn nhỏ ngay dưới nốt**: **Tai nghe** (nghe thử nhanh nốt đó) và **Mũi tên xoay** (reset nốt về nguyên bản).
- **Đổi `PLUGIN_CODE` thành `ML16` & `BUNDLE_ID` riêng (`v115`)** để cài song song với các bản trước mà không bị đè.

## Cài đặt vào Cubase
1. Tải artifact **`MeLuadyne_v1.1.5_ARA2_VST3_Windows_x64.zip`** từ GitHub → tab **Actions**.
2. Giải nén sẽ được thư mục `MeLuadyne_v1.1.5_ARA2_VST3_Windows_x64/MeLuadyne_v1.1.5.vst3`.
3. Copy thư mục **`MeLuadyne_v1.1.5.vst3`** vào:
   - **Windows**: `C:\Program Files\Common Files\VST3\`
   - **macOS**: `~/Library/Audio/Plug-Ins/VST3/`
4. Mở Cubase → **Studio → VST Plug-in Manager → Rescan**.
5. Chọn 1 Audio Event vocal → **Audio → Extensions → MeLuadyne_v1.1.5**.
