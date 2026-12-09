# Kết quả cơ chế cận chiến / tầm xa

## Hành vi
- V hoặc chạm ô SWITCH: đổi qua lại; Z: chọn cận chiến; X: chọn tầm xa. Hoạt động ở sân tập và khi điều khiển Jaeger trong chiến dịch; API Blueprint `SetCombatMode(bool bRanged)` dùng cùng gate.
- Gipsy: GD6 ↔ I-19; Striker: Sting-Blades ↔ tên lửa ngực; Cherno: Tesla Fists ↔ lửa vai; Crimson: saw-claw ↔ I-22 chỉ khi có cấu hình điểm gắn hợp lệ; Coyote: đấm ↔ hai pháo vai đang có trong rig.
- Thu dạng cũ, triển khai dạng mới, sẵn sàng. Cả phát đạn lẫn impact cận chiến bị khóa khi chuyển, kể cả giữ trigger hoặc đảo lựa chọn liên tục. Hủy đòn/năng lượng plasma đang nạp ngay khi đổi lựa chọn. Thả trigger vẫn giữ vũ khí đã chọn triển khai.
- Coyote giữ nguyên hình học/điểm gắn pháo; các pivot cannon gốc xoay ngắm và trở về khi cận chiến. Chu kỳ phát bắn dùng cùng sự kiện triển khai/cooldown, giữ nhịp danh nghĩa .18 giây. Không thêm súng cho model5–7. Crimson thiếu điểm gắn bắt đầu ở cận chiến và từ chối chọn tầm xa.
- HUD hiển thị chế độ được chọn, tên vũ khí, tiến độ thu/triển khai, nạp/bắn/cooldown/sẵn sàng. Nút attack hiện WAIT khi đang chuyển. Gate áp dụng cả nút F/touch melee riêng của chiến dịch; không thay luật sát thương/nhiệm vụ.

## Phạm vi
Source/PACI1/JaegerWeapons.h; phần vũ khí/aim cánh tay, pivot cannon của JaegerVisualComponent.h/.cpp; PacificCharacter.h/.cpp; PacificController.cpp; PacificHUD.cpp; phần weapon input/HUD/gate Melee trong Campaign/CampaignGameMode.cpp; Tests/jaeger_weapons_test.cpp; Source/PACI1/Tests/JaegerWeaponTests.cpp; README và tài liệu task này. Đã đối chiếu diff với snapshot `/tmp/paci1-combat-modes-before/`; không sửa locomotion, body balance, mesh nhập hoặc map. Không commit/push; Git metadata không sử dụng được.

## Kiểm chứng
- Regression native Coyote trước sửa FAIL tại assertion thiếu deployment/phát bắn: `/tmp/paci1-combat-modes-red`.
- Sau triển khai: cả 5 native suite C++17, -Wall -Wextra -Werror -pedantic PASS (control_model, jaeger_motion, jaeger_dynamics, jaeger_attack, jaeger_weapons).
- Build Unreal đầu exit0: `/tmp/paci1-combat-modes-ubt.log`.
- Focused Unreal đầu 2/2 Success: `/tmp/paci1-combat-modes-tests.log`. WeaponDeploymentAndMounts kiểm tra cả 8 model, mode mặc định hợp lệ, Crimson bị khóa/cấu hình hợp lệ, Coyote bắn/đấm và hướng pivot, giữ trigger khi thu/triển khai, đảo chế độ giữa chừng, reset khi chọn robot. ProjectileTravelAndCover giữ regression đạn di chuyển/vật chắn.
- Review độc lập phát hiện charge plasma còn giữ khi đổi hai lần cùng frame. Đã tái hiện FAIL bằng assertion mới trong `/tmp/paci1-combat-charge-red-tests.log`; sửa hủy Charge đồng bộ tại SetMeleeMode. Build cuối sau sửa exit0: `/tmp/paci1-combat-modes-final-ubt.log`. Automation cuối **2/2 Success**, có marker queue complete: `/tmp/paci1-combat-modes-final-tests.log`, bao gồm assertion same-frame reversal vừa tái hiện. Linux editor kết thúc exit1 theo forced TestExit; kết luận dựa trên kết quả từng bài và queue marker, không suy ra từ exit code đó.

## Giới hạn
Không có xác nhận render/gameplay bằng ảnh mới; automation dùng NullRHI nên không chứng minh chất lượng silhouette, clearance hay đúng phim. Hình học/VFX procedural có sẵn vẫn là placeholder. I-22 còn thiếu điểm gắn xác nhận; rocket punch chưa có chế độ chọn riêng. Task này hoàn thiện cơ chế đổi cận/tầm xa, không tuyên bố hoàn tất các model vũ khí trong đặc tả gốc.
Unreal startup có lỗi script auto-reimport `unreal.AutoReimportDirectoryConfig` không tồn tại và UDP socket trong môi trường; hai bài test focused đầu vẫn Success. Không sửa các hệ thống ngoài phạm vi đó.
