# Kiểm chứng campaign 2013

Ngày 2026-12-07. Bản giao là blockout chơi thử, không phải nghiệm thu tái hiện hình ảnh phim. Không có Git repository tại thư mục project nên không có diff/commit/branch; đã rà các file trong phạm vi và giữ nguyên MechArena, KaijuDuel, model/rig Jaeger. Một thay đổi tích hợp trong PacificCharacter.cpp cho phép đạn gây generic damage khi hit actor ngoài APacificTarget; nhánh tính điểm sân tập được giữ.

## Bằng chứng đã chạy

| Kiểm tra | Kết quả và giới hạn |
| --- | --- |
| `bash Scripts/build_campaign.sh` | PASS: native control_model, jaeger_motion, campaign_rules; 4 Python scene tests; UBT PACI1Editor Linux Development compile/link. UE 5.4.4, NoHotReload/DisableUnity. Log cuối `/tmp/paci2013-final-build.log`; log UBT bền `/home/hiepcao/pacific rim/PACI1/Saved/Campaign2013/Verification/build.log`. |
| Unreal importer | PASS: tạo/lưu đúng 9 map, không Python error, marker COMPLETE. `/home/hiepcao/pacific rim/PACI1/Saved/Campaign2013/import.log`. Có sửa API fog theo UE5.4; importer kiểm tra log thay vì tin exit0 của editor. |
| Tải lại asset trong Unreal | PASS: 9 map có đúng CampaignGameMode, một PlayerStart, tags/positions marker, số mesh, ownership tags, material và collision profile đã lưu. `/tmp/paci2013-content-validation.log`. |
| Collision trong engine | PASS: 27 capsule sweep trên 9 map; radius105/halfheight280, z300, x=-1000..11000, y=-600/0/+600. Chỉ bỏ qua PlayerStart hỗ trợ editor. Phát hiện và sửa NoCollision không tồn tại qua save/reload bằng cách đặt profile rõ ràng, rồi tạo và kiểm tra lại toàn bộ map. Không thay thế playtest camera/di chuyển tự do ngoài tuyến. |
| UE automation `PACI1.Campaign2013.RuntimeProgression` | PASS trên nguồn hiện tại: human checkpoint hoàn thành; fight/TakeDamage thật; Scunner tồn tại qua Slattern/Sacrifice kể cả save/reload rồi bị loại bởi vụ nổ; gate từ chối khi chưa có dấu sinh học; Slattern chết gắn cơ thể vào pawn; lưu đích Anteverse và nạp lại trạng thái; Mako → reactor → Raleigh; fatal damage chặn thắng; retry reactor và checkpoint Complete. `/tmp/paci2013-runtime-test.log`. World test tách biệt, save `Campaign2013Verification` được xóa sau test. |
| Khởi chạy map thật Breach | PASS headless: Game class CampaignGameMode, CAMPAIGN_READY BreachSeabed stage0, 90 tick rồi engine tự thoát theo benchmark. `/tmp/paci2013-breach-smoke.log`. Đây không phải playtest đồ họa. |
| Shell/Python syntax | PASS cho các script campaign; 4 unittest layout đạt. |

`Scripts/verify_campaign.sh` chạy lại asset validation và UE automation, lưu log bền trong `/home/hiepcao/pacific rim/PACI1/Saved/Campaign2013/Verification/`. Script chỉ báo đạt khi có marker và test success thực tế, không dựa riêng vào exit code UE. Wrapper cuối đã chạy PASS (exit0), có cả `UE campaign content: 9 maps validated` và `UE campaign runtime progression: passed` trong `/tmp/paci2013-final-verification.log`. UE Linux TestExit dùng forced exit status1; wrapper chỉ chấp nhận status0/1 khi có cả test Success, marker queue-empty và không có fatal/fail.

## Bổ sung smoke test map thật

SanFrancisco, HongKongCity và Anteverse cũng khởi chạy `-game -nullrhi`, nhận đúng CAMPAIGN_READY, chạy 90 frame rồi thoát status0. Log bền `/home/hiepcao/pacific rim/PACI1/Saved/Campaign2013/Verification/smoke-<Map>.log`. Slot test tạm đã dọn. Các kiểm tra này không render hình ảnh.

## Rà soát và sửa

Reviewer ghi nhận và root đã sửa: bComplete không khôi phục ở checkpoint cuối; kéo ngón tay từ vùng chơi vào toolbar đổi map ngoài ý muốn; Scunner bị thiếu khi nạp checkpoint Slattern/Sacrifice. Đã thêm kiểm thử thực tế cho complete/reload và hai checkpoint Scunner. Điều khiển campaign độc lập để E tương tác không gọi đổi robot của controller sân tập. Touch reset khi mất focus/background.

## Chưa nghiệm thu

- Chưa xem được phim tại link user đưa, chưa có shot list đầy đủ, chưa đối chiếu hình ảnh từng map với frame phim.
- Chưa có GPU render hoặc screenshot trong môi trường này (`/dev/dri` không có). Không có xác nhận art, góc máy, khả năng đọc HUD trên màn hình thật hoặc chất lượng cảm ứng.
- Không tự nhận 9 map là toàn bộ cảnh thành phố của bản phim cuối. Manila cần reference; Cabo/Vladivostok chưa được xác minh để thêm map.
- Gameplay hiện đơn giản hóa. Cảnh sơ tán không có đám đông/Kaiju đạt hình ảnh phim; EMP, phá hủy công trình, Anchorage damage sequence, Bone Slums riêng, Otachi trên không và các cutscene thoát hiểm chưa hoàn thiện. Kaiju hình học thủ tục; cận chiến là đòn gây damage/hiệu ứng, chưa có animation cinematic.
- Đã thêm cook entries riêng cho các map/material/engine primitives được tạo; chưa cook/package hoặc thử trên Android, chưa đo FPS. Giữ map khởi động hiện tại.
- Test automation kiểm tra state/save ở biên chuyển map bằng cách tạo world mới từ checkpoint. Chưa có playtest thủ công đi xuyên cổng trên cửa sổ game để xác nhận chuyển cảnh nhìn thấy.

## Tiếp tục từ đây

Đọc README.md để chạy; design.md/research.md ghi phạm vi và mức chắc chắn reference. Mã thực thi ở Source/PACI1/Campaign, bộ tạo scene ở Scripts/campaign_scene.py và create_campaign_content.py. Ưu tiên tiếp theo là có frame tham chiếu truy cập được, art pass Breach/Hong Kong kèm screenshot cùng góc và playtest thật. Không thay thế việc này bằng thêm tên map hoặc test logic. Không commit/push/deploy.
