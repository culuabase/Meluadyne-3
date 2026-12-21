# Hướng dẫn build MeLửa-dyne v1.1.7 (ARA2 VST3 cho Cubase) trên GitHub

Mỗi bản update tự động đổi tên **cả thư mục `.vst3` lẫn file `.zip`** theo version để không bị trùng hay ghi đè/xóa mất bản cũ:
- File tải về từ GitHub Actions: `MeLuadyne_v1.1.7_ARA2_VST3_Windows_x64.zip`
- Thư mục plugin bên trong: `MeLuadyne_v1.1.7.vst3`
- Mã `PLUGIN_CODE`: `ML18` (cài song song cùng các bản cũ được!)

## Các bước build trên GitHub
1. Giải nén file ZIP này và push toàn bộ lên repo GitHub (đảm bảo có cả `.github/workflows/build-ara-vst3.yml`).
2. Vào tab **Actions** → chọn workflow đang chạy → chờ dấu tích xanh.
3. Tải artifact **`MeLuadyne_v1.1.7_ARA2_VST3_Windows_x64.zip`**.
4. Copy thư mục **`MeLuadyne_v1.1.7.vst3`** vào:
   - **Windows**: `C:\Program Files\Common Files\VST3\`
   - **macOS**: `~/Library/Audio/Plug-Ins/VST3/`
5. Mở Cubase → **Studio → VST Plug-in Manager → Rescan** → chọn Audio Event vocal → **Audio → Extensions → MeLuadyne_v1.1.7**.
