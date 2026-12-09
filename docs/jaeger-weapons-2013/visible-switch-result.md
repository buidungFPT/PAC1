# Hiệu ứng và cơ cấu chuyển vũ khí nhìn thấy được

## Sửa tiếp: kiếm còn hiển thị trong chế độ tầm xa
- Phát hiện sau phản hồi đấu tập: blade/tip/chain/thermal vẫn luôn bật visibility sau khi trượt vào vỏ mở hai đầu. Kiểm tra vị trí trong vỏ trước đó không bảo đảm phần kiếm đã ngừng render.
- Gipsy và Striker giờ giữ nguyên chuyển động/kích thước lúc thu, tắt render toàn bộ cụm lưỡi khi melee deployment bằng0; hiện trở lại khi triển khai cận chiến. Vỏ cố định và cơ cấu súng không thay đổi; không sửa locomotion.
- Regression `VisibleTransformation` xác nhận kiếm còn hiện trong lúc thu, cả hai kiếm và chi tiết không còn render khi ranged-ready, quay lại cận chiến hiện kiếm. Trước sửa thất bại đúng assertion visibility: `/tmp/paci1-blade-red-tests.log`.
- Build sau sửa exit0: `/tmp/paci1-blade-green-build.log`. Automation3/3 Success, queue hoàn tất: `/tmp/paci1-blade-green-tests.log` (WeaponDeploymentAndMounts, ProjectileTravelAndCover, VisibleTransformation). Chưa xác nhận trực quan trên viewport; vẫn áp dụng giới hạn X11/SDL bên dưới.

## Nguyên nhân xác nhận
- Source trước đợt này chỉ đổi logic, phần lớn cannon/saw bật-tắt visibility; kiếm bị scale theo deployment. Không có WeaponTransform VFX/audio được gọi khi chọn mode.
- Tư thế idle cận/tầm xa gần như giống nhau: FireBlend chỉ chạy khi giữ trigger. Các test cũ kiểm tra phát đạn, mount và cooldown, không chứng minh có hiệu ứng chuyển dạng.
- Regression mới `PACI1.Weapons.VisibleTransformation` chạy trên binary trước sửa thất bại vì không có hiệu ứng, không đổi idle stance, thiếu chuyển động cơ khí ở Cherno: `/tmp/paci1-visible-red-tests.log`.

## Đã sửa trong code
- Gipsy: GD6 giữ kích thước nguyên và trượt vào vỏ bốn tấm có lòng rỗng/miệng mở trên cẳng tay; cả mũi/cạnh cùng trượt. Nòng I19 thu/duỗi, các shutter gauntlet trượt và xoay mở. Rút ngắn tip để không còn nhô ra khi đã thu.
- Striker: cửa khoang ngực trượt + xoay trong60% đầu, sau đó rack/tubes tiến ra trong40% còn lại; thu theo thứ tự ngược để cửa không đóng lên rack. Sting-Blades trượt nguyên lưỡi, cạnh nhiệt amber lộ dần theo lưỡi. Knuckles giữ gắn vào tay.
- Cherno: fist/turbine không biến mất khi đổi mode; ba slat/shutter turbine mỗi bên xoay mở/đóng. Không thêm súng/rocket mới.
- Crimson: saw-claw hai tay chính gập90độ + trượt, răng theo disk; cannon chỉ thu/duỗi khi có mount hợp lệ. Chưa có bằng chứng điểm gắn nên mặc định không tạo cannon/không tự đoán tay.
- Coyote: giữ cannon mesh/pivot đã có; FX chuyển trạng thái gắn vào đúng cannon endpoints, không gắn vào tay đang đấm.
- Tư thế sẵn sàng đổi ngay khi chọn cận/tầm xa, kể cả thả trigger. Servo cánh tay nội suy giữa guard và bracing. Không sửa bàn chân, bộ gait hoặc physics di chuyển.
- Thêm `APacificEffect::WeaponTransform`: activation seams nhỏ màu phù hợp, ngắn hạn, gắn theo đúng bone, không collision và không đi vào projectile/damage path. Phát tại bắt đầu thu/triển khai và khi latch ready, không phát liên tục mỗi frame. Dùng âm thanh servo sẵn có, không tiếng nổ/súng khi đổi.
- Chuyển cơ khí mặc định .55giây mỗi bước (.65 Striker) để nhìn thấy được; khóa attack giữ nguyên đến khi ready. V/Z/X và touch như trước.

## Tệp liên quan
Source/PACI1/JaegerVisualComponent.h/.cpp (chỉ weapon state/presentation/arm-ready), JaegerWeapons.h (thời gian), PacificEffects.h/.cpp (effect), Tests/JaegerWeaponTests.cpp (đổi assertion từ visibility sang blade ở trong sheath), Tests/JaegerWeaponTransformationTests.cpp (mới), Tests/JaegerWeaponVisualAudit.cpp (mới), Scripts/capture_weapon_switch.py (mới). Báo cáo chi tiết: visible-geometry-result.md, visible-render-result.md, visible-review.md. Không commit/push, không sửa hệ chuyển động của phiên khác.

## Kiểm chứng
- Cả5 native suites PASS với C++17 -Wall -Wextra -Werror -pedantic.
- Build/link UE exit0 `/tmp/paci1-visible-complete-ubt.log`.
- Automation trước review cuối: **3/3 Success + queue complete** `/tmp/paci1-visible-complete-tests.log`: WeaponDeploymentAndMounts, ProjectileTravelAndCover, VisibleTransformation. Test mới so chuyển động tương đối với bone (không lấy chuyển tay thay cho chuyển cơ khí), slide vs scale, idle mode khác nhau, hiệu ứng mới theo stage, attachment theo actor, lifetime hữu hạn, không phát đạn.
- Review độc lập phát hiện effect Coyote theo upperarm thay cannon. Đã sửa về endpoint và hướng pivot; thêm regression socket của cả2 cannon. Build cuối sau review **exit0** `/tmp/paci1-visible-reviewed-final-ubt.log`; automation cuối **3/3 Success + queue complete** `/tmp/paci1-visible-reviewed-final-tests.log`, gồm regression effect gắn đúng hai cannon endpoints của Coyote. Editor Linux kết thúc exit1 theo forced TestExit; kết luận test dựa trên từng Result và queue marker. Helper capture Python compile/--help PASS.

## Render thực tế bị chặn
Đã thử màn hình thật và offscreen Vulkan/lavapipe, không phải NullRHI: X11 sockets bị sandbox trả EPERM; offscreen không khởi tạo SDL/UDEV. Không có PNG/MP4 mới, không khẳng định đã soi bằng mắt, không xác nhận clearance toàn bộ hay giống phim. Chi tiết/lệnh capture thật ở visible-render-result.md. Helper tự xác nhận đủ120ảnh và telemetry trước encode, không tạo bằng chứng giả.
Model/cơ cấu mới vẫn dùng engine primitives, chưa phải asset weapon/animation chuẩn phim. Không thể coi toàn bộ đặc tả2013 đã hoàn tất chỉ từ các check trên.

## Xác nhận project và giới hạn bàn giao
User xác nhận đang mở `/home/hiepcao/pacific/PACI1`. Không coi đường dẫn README cũ là nguyên nhân lỗi đã báo. Bản module mới đã build tại workspace này; cần khởi động lại game/editor đang mở để nạp thư viện mới, chưa tự đóng phiên của user/phiên locomotion. Chưa có xác nhận runtime trực quan; không ghi tình trạng Đạt cho chất lượng hình ảnh hay đúng phim.
