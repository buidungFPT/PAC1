# Bản thử nghiệm Jaeger đấu Knifehead

Cập nhật hình ảnh: Knifehead đã dùng skeletal mesh gốc và animation Idle; phần mô tả hình khối bên dưới là trạng thái trước tích hợp. Xem `visual-integration.md` để biết phạm vi và kết quả kiểm chứng.

Bản đấu đơn trong PACI1, Unreal Engine 5.4.4. Nhân vật và đấu trường dùng hình khối tạm; chưa phải mô hình hoàn thiện theo phim. Knifehead Category III lấy cảm hứng từ đòn đâm đầu ở hồ sơ K03. HP, sát thương, tầm đánh, tốc độ và hồi chiêu là thông số tự thiết kế cho bản thử nghiệm.

## Chạy trên Linux

```bash
"/home/hiepcao/pacific rim/PACI1/Scripts/play_kaiju_duel.sh"
```

Script mở game riêng bằng bản Editor đã build. Có thể đổi vị trí engine bằng PACI1_ENGINE_ROOT. Nếu muốn chơi trong Editor, mở `/Game/KaijuPrototype/Maps/KaijuArena` và bấm Play; cần khởi động lại Editor nếu phiên hiện tại được mở trước khi thêm các lớp C++ mới. Map đã lưu game mode riêng; không đổi default MechArena do tác vụ khác đang làm.

- WASD hoặc phím mũi tên: di chuyển theo góc camera.
- Chuột trái hoặc Space: đấm; cần áp sát trong tầm.
- R hoặc nút RESTART: bắt đầu lại, kể cả giữa trận.
- Nút W/A/S/D và PUNCH trên giao diện: điều khiển chuột/cảm ứng. Gamepad: cần trái để đi, nút dưới để đấm.
- Khi có HEAD STRIKE INCOMING, rút lui hoặc đi sang bên trước khi thanh cảnh báo đầy.

Jaeger 250 HP, đấm 28 sát thương, hồi 0,65 giây. Knifehead 300 HP, đâm đầu 34 sát thương, báo trước 0,85 giây, hồi 2,2 giây. Cả hai ngừng chiến đấu khi có kết quả. Chơi lại khôi phục vị trí/máu/hồi chiêu và hủy đòn đang chờ.

## Kiểm chứng

- Build PACI1Editor Linux Development bằng Build.sh cài trên máy: đạt.
- Test C++ `Tests/KaijuCombatTests.cpp` với g++ C++17: đạt (máu, hồi chiêu, cự ly/hướng đánh, kết quả, reset).
- Unreal Automation `PACI1.KaijuDuel.MatchLifecycle`: đạt, exit 0. Chạy world thật để kiểm tra possession, di chuyển, đuổi theo, đấm hụt, chống bỏ qua hồi chiêu, báo trước đòn, tránh đòn, sát thương AI, thắng/thua, khóa sát thương sau kết quả và reset khi đang chuẩn bị đánh.
- Đã chạy game Vulkan trên Linux và xem ảnh render có HUD cùng hai mô hình. Ảnh: `/home/hiepcao/pacific rim/PACI1/Saved/Verification/KaijuDuel/arena.png`.
- Log build/automation/asset nằm trong `/home/hiepcao/pacific rim/PACI1/Saved/Verification/KaijuDuel/`.
- Rà soát độc lập phát hiện thiếu controller của Knifehead: đã thêm controller và regression test đuổi theo, test từ Fail sang Success.

Chưa xác nhận thao tác phím/chuột đầu-cuối bằng công cụ tự động. Bộ test điều khiển trực tiếp pawn và kiểm tra luật chiến đấu trong world; không thay thế kiểm tra input vật lý. Nút cảm ứng đã có mã xử lý nhiều ngón nhưng chưa thử trên thiết bị Android, chưa đóng gói APK, chưa đo hiệu năng mobile. Không có mạng nhiều người, chọn phe, model/animation hoàn thiện hoặc toàn bộ danh mục 11 Kaiju trong phạm vi bản thử nghiệm này.

## Sinh lại asset khi cần

`Scripts/create_kaiju_arena.py` là nguồn sinh material/map. Chạy bằng UnrealEditor-Cmd với `-run=pythonscript`, `-EnablePlugins=PythonScriptPlugin`, `-script=<đường dẫn script>`. Script chỉ tạo asset còn thiếu, sau đó gán game mode cho map KaijuArena do chính task này quản lý. Cần build module trước khi gán game mode.
