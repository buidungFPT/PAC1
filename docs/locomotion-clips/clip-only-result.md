# Thay dáng procedural cũ bằng clip mới — 2026-12-09

Đã sửa luồng hiển thị mặc định cho cả sáu mecha: clip Walk/Run quyết định dáng toàn thân cả khi đi chậm, bắt đầu/dừng và xoay. Không còn blend chân/pelvis lên dáng procedural cũ. Đứng yên về tư thế tiếp đất của Walk (không phải clip Idle riêng); xoay dùng Walk, không có asset Turn riêng. Giữ stride warping, IK bám nền và ưu tiên combat. Bộ contact planner cũ còn phục vụ thời điểm hỗ trợ quay của physics và test fallback; không còn cấp dáng hiển thị mặc định khi clip hợp lệ. Chưa thay vật lý hoặc input điều khiển.

## File sửa

- /home/hiepcao/pacific/PACI1/Source/PACI1/JaegerVisualComponent.cpp: giữ clip weight=1 ở tốc độ thấp/rest/turn; pha theo chuyển động và xoay; base pose dựng từ clip, chỉ ghép overlay combat trước IK.
- /home/hiepcao/pacific/PACI1/Source/PACI1/JaegerVisualComponent.h: mô tả weight mới.
- /home/hiepcao/pacific/PACI1/Source/PACI1/Tests/JaegerClipTests.cpp: kiểm tra rest, đi chậm, xoay, dừng và rotation spine thực tế so với clip ở tốc độ thấp.
- /home/hiepcao/pacific/PACI1/Source/PACI1/PacificCharacter.cpp: WITH_DEV_AUTOMATION_TESTS đọc verification trigger tại nơi pose tiêu thụ; controller input không còn ghi đè trigger giả lập giữa Tick và OnMovementUpdated.
- /home/hiepcao/pacific/PACI1/Source/PACI1/Tests/JaegerVisualAudit.cpp: thêm run Atlas/Titan. Danh sách gốc thực tế là 6×6+2=38, thêm hai ảnh run đạt đúng 40.
- /home/hiepcao/pacific/PACI1/README.md: cập nhật hành vi locomotion.

## Kiểm chứng

- RED: test mở rộng thất bại trên cả sáu mẫu trước sửa, đúng ở rest/slow start/turn/stop. /home/hiepcao/pacific/PACI1/Saved/Verification/ClipOnlyLocomotion/red-test.log
- Build cuối exit 0; bảy native suites và editor build đạt. /home/hiepcao/pacific/PACI1/Saved/Verification/ClipOnlyLocomotion/build-final.log
- Full PACI1. cuối: 16 Success, 0 Fail, process exit 0, TEST COMPLETE EXIT CODE 0 (suite hiện tại đã tăng từ 15 lên 16). /home/hiepcao/pacific/PACI1/Saved/Verification/ClipOnlyLocomotion/full-test-final.log
- Audit cuối exit 0: JAEGER_VISUAL_AUDIT_COMPLETE models=6 captures=40 mismatches=0. Đã xác nhận đúng manifest 40 PNG 1280×720, tất cả file đọc được. /home/hiepcao/pacific/PACI1/Saved/Verification/ClipOnlyLocomotion/audit-final.log
- Đã xem đủ 40 ảnh trong sáu sheet: HUD tên khớp, có dáng đi/chạy, melee hoạt động và death nằm xuống nền. HitChest/HitHead thay đổi nhẹ từ góc sau; không coi ảnh góc này là chứng minh phản ứng đủ nổi bật ở mọi góc. Scorpio tail xuyên nền lúc death là vấn đề đã biết. Không sửa asset hoặc animation reaction ngoài phạm vi locomotion.

## Ảnh và video

Ảnh gốc: /home/hiepcao/pacific/PACI1/Saved/Verification/Mechs/

Contact sheets:
- /home/hiepcao/pacific/PACI1/Saved/Verification/ClipOnlyLocomotion/Atlas09-sheet.jpg
- /home/hiepcao/pacific/PACI1/Saved/Verification/ClipOnlyLocomotion/Aether02-sheet.jpg
- /home/hiepcao/pacific/PACI1/Saved/Verification/ClipOnlyLocomotion/Seraph03-sheet.jpg
- /home/hiepcao/pacific/PACI1/Saved/Verification/ClipOnlyLocomotion/Ronin04-sheet.jpg
- /home/hiepcao/pacific/PACI1/Saved/Verification/ClipOnlyLocomotion/Scorpio05-sheet.jpg
- /home/hiepcao/pacific/PACI1/Saved/Verification/ClipOnlyLocomotion/Titan06-sheet.jpg

Video minh họa dáng locomotion đã sửa: /home/hiepcao/pacific/PACI1/Saved/Verification/ClipOnlyLocomotion/walk-run.mp4 (92 frame, 12fps). Chuỗi này chụp trước sửa thêm trigger dev và harness hai ảnh run; code locomotion giống bản cuối. Harness video bị dừng nên không chứng minh hoàn tất 28 giây/turn/stop. Sheet: /home/hiepcao/pacific/PACI1/Saved/Verification/ClipOnlyLocomotion/movement-sheet.jpg

## Giới hạn

Lượt cửa sổ thật bị đóng (ViewportClosed) sau Atlas; lượt movement nhận SIGTERM. Bộ 40 ảnh cuối render GPU thật bằng -RenderOffscreen, không phải nullrhi, nhưng không đáp ứng đầy đủ điều kiện cửa sổ thật của bàn giao ban đầu. Chưa kiểm chứng trọn chuỗi video 28 giây, Android/cảm ứng và địa hình phức tạp. Không commit. Cần mở lại game/editor đang chạy để nạp module mới.

Backup trước sửa và diff kiểm tra: /home/hiepcao/pacific/PACI1/Saved/Verification/ClipOnlyLocomotion/Before/ và *.diff cùng thư mục cha.
