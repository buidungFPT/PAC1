# Báo cáo sửa vũ khí Jaeger 2013

Sửa mới nhất theo lỗi kiếm vẫn nguyên: xem `source-sword-retraction.md`. Đã phát hiện hai kiếm gốc tích hợp trong mesh Gipsy không chịu điều khiển của placeholder; tách chính hình học đó thành các đoạn thu/triển khai riêng, ẩn bản gắn cứng. Build exit0,3/3focused đạt; render vẫn bị SDL chặn.

Đợt hiệu ứng chuyển dạng mới nhất: xem `visible-switch-result.md` (cơ khí/idle pose/FX, 3 bài focused đạt; render bị chặn, chưa xác nhận bằng mắt).

Cập nhật mới nhất: cơ chế chuyển cận/tầm xa đã mở rộng cho Coyote, thêm Z/X, HUD trạng thái và gate cả hai bước chuyển. Crimson chưa cấu hình điểm gắn nay bắt đầu ở cận chiến, từ chối chọn tầm xa. Xem `combat-modes-result.md` cho hành vi và kiểm chứng hiện tại; các lượt kiểm tra bên dưới ghi lại các đợt trước.

## Phạm vi và thay đổi
Chỉ bốn Jaeger trong đặc tả `/home/hiepcao/Downloads/PACIFIC_RIM_JAEGER_WEAPON_SPEC_FOR_CODEX.md`. Giữ rig nhập và damage hiện có; thêm thao tác đổi chế độ vũ khí riêng. Các giá trị thời gian/khoảng cách là tuning game, không phải số liệu phim. Phiên khác đang sửa locomotion cùng thư mục (user xác nhận); các thay đổi đó được giữ nguyên, không thuộc bàn giao này.

| Jaeger | Hệ thống được triển khai | Điểm gắn |
|---|---|---|
| Gipsy Danger | Hai I-19, hai GD6 thu/triển khai; rocket punch chưa có chế độ chọn/animation đúng; không súng ngực | `hand_l/r`/trục cẳng tay, `lowerarm_r` cho boost |
| Striker Eureka | WMB2x90 AKM, hai Sting-Blades, knuckles; cửa khoang mở trước khi phát tên lửa | `spine` giữa ngực, hai cẳng tay/bàn tay |
| Cherno Alpha | Tesla Fists, hai Incinerator Turbines; lửa ngắn tầm, điện chỉ ở tiếp xúc | hai bàn tay, vùng vai `upperarm_l/r` |
| Crimson Typhoon | Hai saw-claw, giữ ba tay; I-22 có cấu hình nhưng mặc định khóa | hai tay chính; I-22 chưa xác nhận bone, không tự chọn phía |

Inventory có ID/tên/loại/số lượng/mount/deployability trong JaegerWeapons.h. Trạng thái deploy, charge, fire, cooldown và retract; plasma phải charge trước mỗi lần bắn. Melee giữ chu kỳ lấy đà/impact/recovery hiện có. Nhấn V hoặc nút SWITCH MELEE / RANGED trong sân tập/chiến dịch để chọn cận chiến hoặc tầm xa. Không tự đổi theo khoảng cách. Thu vũ khí cũ hoàn toàn rồi đổi chế độ và triển khai vũ khí mới. Khóa tấn công lúc thu; triển khai xong mới tấn công. Vũ khí giữ triển khai khi thả trigger, tránh kiếm thu giữa đòn. Hai kiếm Gipsy cùng dùng đường chém, không tự đổi đòn phải thành rocket punch. Vũ khí cũ model 4–7 tiếp tục nhịp/dispatch cũ.

Plasma và tên lửa là actor hiệu ứng di chuyển với sweep từng đoạn; chỉ gây damage tại va chạm, vật cản mới xuất hiện có thể chặn. Lửa giới hạn 1100 đơn vị và trace chắn; arc Tesla chỉ tại va chạm. Các VFX procedural dùng material sẵn có; không dùng tiếng súng đạn thường cho bốn Jaeger mới vì thiếu âm thanh phù hợp.

## Model, animation và hình tham chiếu còn thiếu
Tất cả hình học mới tên `PLACEHOLDER_*`, tạo từ engine primitives; **không phải model đúng phim**, không thể xác nhận silhouette, kích thước hay clearance chỉ bằng test logic. Đã bổ sung mũi kiếm, cạnh GD6 phân đoạn, màu nhiệt Sting-Blade, thân/nòng súng, cụm ống phóng giữa ngực và răng cưa Crimson bằng primitives. Vẫn thiếu toàn bộ mesh/rig vũ khí đúng phim, khoang ngực rigged, knuckle/Tesla, turbine, I-22 và cơ cấu rocket elbow chuẩn. Số ống/chi tiết của placeholder không phải xác nhận theo phim. Chưa xác định được asset vũ khí có thể triển khai độc lập từ body mesh. Không sửa trực tiếp uasset/generated mesh.

Cả bốn model có 0 animation clip trong metadata. Thiếu clip thu/triển khai, mở khoang, biến đổi cannon, rocket punch, saw-claw, cùng VFX/audio chuẩn. Hoạt ảnh procedural hiện tại chỉ là preview hành vi.

Crimson I-22 thiếu bằng chứng tay/phía/socket nên bị khóa mặc định; chỉ cấu hình sau khi kiểm chứng reference. Offset ngực/vai/cẳng tay hiện là approximation theo bone, cần kiểm tra rendered và chỉnh socket khi có asset chuẩn. Reactor Gipsy, wings Striker và Six Shooter không được thêm vào inventory vũ khí độc lập.

Bốn URL ảnh đã thử mở/tải nhưng không xem được: lỗi truy cập/DNS hoặc trang ảnh không có nội dung nhìn được trong công cụ. Không tuyên bố đã đối chiếu trực quan các poster. Chi tiết bằng chứng tại `assets.md`.

## Tệp thuộc thay đổi vũ khí
- Source/PACI1/JaegerWeapons.h (mới)
- Source/PACI1/JaegerVisualComponent.h/.cpp (chỉ phần vũ khí; file cũng đang được phiên locomotion chỉnh)
- Source/PACI1/PacificCharacter.h/.cpp
- Source/PACI1/PacificEffects.h/.cpp
- Tests/jaeger_weapons_test.cpp (mới)
- Source/PACI1/Tests/JaegerWeaponTests.cpp (mới)
- Source/PACI1/Tests/JaegerWeaponEffectsTests.cpp (mới)
- Scripts/build.sh: thêm native weapon test
- README.md: cập nhật hành vi vũ khí
- docs/jaeger-weapons-2013/: handoff, audit, kết quả và báo cáo này

## Kiểm chứng
- Native C++17 với `-Wall -Wextra -Werror -pedantic`: 5/5 suite đạt (control_model, jaeger_motion, jaeger_dynamics, jaeger_attack, jaeger_weapons), chạy lại sau patch cuối.
- Unreal compile/link cuối: PASS, exit 0; log `/tmp/paci1-weapons-2013-final-ubt.log`.
- Wrapper `bash Scripts/build.sh` chạy native thành công rồi bị chặn `chmod` trên engine read-only. Đã dùng bundled dotnet/UnrealBuildTool trực tiếp với XML cache có sẵn để hoàn tất build, không chỉnh quyền/cấu hình engine.
- Lượt toàn bộ PACI1 đầu: 8/9 bài đạt; ImportedRigsAndSelection lỗi 10 assertion locomotion. Log `/tmp/paci1-weapons-2013-automation.log`. User xác nhận phiên khác đang sửa chuyển động; không sửa/che các lỗi này.
- Lượt focused trước patch cuối: WeaponDeploymentAndMounts và ProjectileTravelAndCover đều Success; log `/tmp/paci1-weapons-2013-focused.log`. Lượt cuối sau patch cũng **2/2 Success**, log `/tmp/paci1-weapons-2013-final-tests.log`; đã xác nhận marker queue complete. Exit 1 là forced TestExit của Linux, không phải kết luận test fail.
- Test chạy NullRHI nên chỉ xác nhận logic/asset load/bone transforms, không xác nhận chất lượng hình ảnh.
- Không có Git metadata khả dụng để tạo diff chuẩn; đã so sánh các file chạm vào với snapshot `/tmp/paci1-weapons-before/`, đối chiếu các string edit và giữ thay đổi locomotion của phiên kia. Không commit/push.

## Giới hạn render
Đã thử khởi chạy audit screenshot sẵn có. Lần đầu lỗi HTTP event loop; thêm `-useeventloop=false` vượt lỗi đó, nhưng SDL offscreen crash khi init dummy driver. Lần thử Xvfb với `SDL_VIDEODRIVER=x11` báo `x11 not available`, không tạo application. Không có screenshot mới hoặc xác nhận không clip/floating trong game. Log `/tmp/paci1-weapons-2013-render-final.log`.

## Đợt sửa chuyển chế độ theo phản hồi user
- Bổ sung PacificController.cpp, PacificHUD.cpp và phần input/HUD Jaeger trong CampaignGameMode.cpp; không sửa movement hay luật nhiệm vụ.
- Native 5/5 suite PASS. Build Unreal exit0 `/tmp/paci1-weapon-mode-ubt.log`; build cuối sau sửa HUD chiến dịch cũng exit0 `/tmp/paci1-weapon-mode-ubt-final.log`. Focused automation 2/2 Success `/tmp/paci1-weapon-mode-tests.log`, gồm retract nhiều frame khi giữ trigger, chặn đạn/impact lúc chuyển, kiếm ẩn trước cannon, chọn melee không phát đạn và giữ triển khai sau thả nút.
- Chưa xác nhận bằng render; hình học mới vẫn là approximation. Rocket punch chưa có thao tác chọn riêng; Crimson I22 vẫn khóa mặc định. Không khẳng định hoàn tất toàn bộ đặc tả gốc.
