# Cập nhật asset khi Editor đang mở

Project dùng native Auto Reimport của UE 5.4. `Content/Python/init_unreal.py`
tự chạy `Scripts/enable_live_assets.py` khi Editor khởi động. Trong phiên đang
mở, chạy tại ô Cmd: `py "/home/hiepcao/pacific/PACI1/Scripts/enable_live_assets.py"`.

- Theo dõi file nguồn trong Content, WAV trong Scripts/Generated (đích /Game/Audio),
  và nguồn model/texture đã import trong AssetSources. Debounce 2 giây.
- Giữ các thư mục theo dõi có sẵn, không tự xóa asset, không nhập hàng loạt
  các model tải về chưa được chọn trong AssetSources.
- File nguồn thay đổi mới kích hoạt reimport. Với asset đã cũ trước lúc bật,
  dùng Reimport hoặc chạy script import trong chính Editor. Ví dụ âm bước chân:
  `py "/home/hiepcao/pacific/PACI1/Scripts/import_step_audio.py"`.
- Dừng Play trước khi import/chỉnh map; Play lại để dựng lại actor đang chạy.
  Không ghi asset đang dùng từ một UnrealEditor-Cmd khác rồi kỳ vọng bộ nhớ
  trong Editor tự cập nhật. File .uasset/.umap đã nạp không phải file nguồn
  được Auto Reimport hỗ trợ. Map mới được Asset Registry phát hiện/quét lại.
- C++ Linux không có Windows Live Coding; thay đổi native có thể cần restart.

Kiểm chứng 2026-12-07: chạy thật UE 5.4 startup và script; xác nhận thiết lập,
hai source watches, bật lặp không nhân đôi, tìm thấy HongKongCity. Log:
`/tmp/paci-live-assets-verify.log`, marker `PACI_LIVE_ASSETS_VERIFIED`.
Chưa xác nhận thao tác tự reimport qua giao diện Editor đang mở của user.
