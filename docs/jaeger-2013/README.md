# Jaeger 2013 trong sân tập

Tích hợp tám gói robot do user tải, dùng mesh/texture thật trong `/Game/Jaegers`: Gipsy Danger, Striker Eureka, Cherno Alpha, Crimson Typhoon, Coyote Tango, Tacit Ronin, Romeo Blue, Horizon Brave. Kích thước được đồng bộ 540cm theo capsule sân tập hiện tại. Đây không phải tỷ lệ chiều cao ngoài phim.

## Chạy và điều khiển

Từ thư mục `/home/hiepcao/pacific rim/PACI1`:

```bash
bash Scripts/build.sh -NoHotReloadFromIDE
bash Scripts/play.sh
# Chọn sẵn robot theo chỉ số 0–7:
bash Scripts/play.sh -Jaeger=3
```

- `WASD`: đi bộ; giữ `Shift`: chạy, rẽ theo thân, phanh trước khi đổi hướng gắt; chuột: ngắm; giữ chuột trái: tấn công. Cảm ứng có nút `RUN`, tắt khi nhả joystick/mất focus.
- `Q` / `E`: robot trước / sau; `1`–`8`: chọn trực tiếp theo thứ tự trên.
- Cảm ứng: chạm hai mũi tên cạnh tên robot để đổi; joystick, vùng kéo ngắm và nút bắn giữ cơ chế hiện có.
- `Escape`: thoát.

Đã thay hình khối robot bằng skeletal mesh thật. Runtime điều khiển hông, đùi, gối, cổ chân, tay, thân và đầu; chân có pha tiếp đất/vung chân và IK, thân có chuyển trọng lượng, tay chuyển tư thế khi bắn. Crimson giữ cánh tay thứ ba. Độ dài bước được giới hạn theo tầm với bộ chân; góc xoay thân và ngắm có giới hạn. Âm bước chân theo tiếp đất, đầu nòng lấy từ bàn tay; gameplay truy vết bắn vẫn dùng sân tập hiện có. Một phiên riêng đang tích hợp động lực chuyển động nặng (JaegerMovementComponent/JaegerDynamics); báo cáo phần đó ở `docs/heavy-locomotion`.

## Kiểm chứng và giới hạn

Build bao gồm test điều khiển và test toán chuyển động. Automation `PACI1.Jaegers.ImportedRigsAndSelection` kiểm tra cả tám asset, skeleton đã lưu, khớp/hierarchy, material, đổi robot và pose hữu hạn. Bản tích hợp ban đầu đã tái hiện rồi sửa lỗi trượt chân chạy thẳng (test RED/GREEN được lưu). Sau đó phiên chỉnh chuyển động nặng đã thay thuật toán và mở rộng test sang bắt đầu/dừng/lùi/xoay; kết quả mới phải đọc riêng, không dùng kết quả cũ để kết luận bản chuyển động mới đạt. Xem `Saved/Verification/Jaegers/verification.json`.

`Scripts/validate_jaegers.py` kiểm tra asset trong editor world với component đã đăng ký, khớp có tọa độ thật và chiều dài chân khác 0. Texture enumeration rỗng ở NullRHI được ghi là chưa xác nhận; không dùng kết quả đó để kết luận thiếu texture.

Chạy kiểm tra hình ảnh lặp lại bằng engine (chỉ development/editor build):

```bash
bash Scripts/play.sh -nosound -unattended -ExecCmds=JaegerVisualAudit
```

Lệnh `JaegerVisualAudit` tự đổi tám robot, đi và bắn, chụp viewport trực tiếp rồi thoát. Ảnh ở `/home/hiepcao/pacific rim/PACI1/Saved/Verification/Jaegers/<ModelId>-{idle,walk,fire}.png`; không chụp màn hình desktop.

**Chưa đạt yêu cầu chuyển động mọi chi tiết giống hệt phim.** Cả tám gói không có animation clip. Sáu model giữ rig nguồn; Cherno Alpha và Striker Eureka dùng rig cứng gần đúng vì nguồn không có rig. Chi tiết hàn chung có thể chuyển động thành một cụm. Chưa xây bộ animation điện ảnh riêng cho piston, ngón tay, cơ cấu giáp hoặc vũ khí theo từng robot. Chưa có LOD giảm tải và kiểm tra FPS/memory trên Android; Crimson khoảng 240 nghìn vertex là model nặng nhất. Chưa kiểm chứng bản đóng gói/cook.

## Nguồn và file liên quan

- Gói gốc: `/home/hiepcao/Downloads`; bản giải nén: `/home/hiepcao/pacific rim/PACI1/AssetSources/Jaegers2013`.
- Hash gói: `downloaded-packages.json`. Credit đọc từ chính metadata gói: `imported-credits.json`; danh sách ứng viên cũ `sources.md` không thay cho credit gói thực tế.
- Gipsy gói thực tế ghi tác giả photon (that one larry); Coyote ghi normalcroc83; Tacit và Horizon ghi saltmecha; đều ghi CC-BY-4.0. Các gói còn lại chưa có credit metadata đi kèm được xác nhận. License Gipsy gốc được giữ nguyên trong AssetSources.
- Thay đổi với model: chuẩn hóa đơn vị/trục/tỷ lệ, chuẩn tên khớp, phục hồi material/texture, điều khiển pose bằng code; Cherno/Striker thêm rig gần đúng. Không thay gói tải gốc.
- Chi tiết chuyển đổi: `asset-result.md`; review: `runtime-review.md`; kế hoạch: `plan.md`.

Không sửa source KaijuDuel, không commit/push. Thay tên ba biến cục bộ trong PacificHUD để tránh xung đột tên khi Unreal gộp Unity build với HUD khác.

Cherno đã được sửa 36 cụm gán xương sai, gồm ngón tay trước đây gán nhầm vào đùi. Giữ nguyên 29.089 vertices; fresh editor validation đạt8/8 sau sửa.

## Bản sửa dáng đi cứng cáp

Bản mới theo yêu cầu sửa dáng đi mềm: bỏ sway/roll thân, hông ngang tối đa2cm, bước thấp và ngắn, tay giữ pose gốc với servo hướng segment. Build và5/5 automation đã đạt; báo cáo hiện tại ở `/home/hiepcao/pacific rim/PACI1/docs/rigid-locomotion/verification.md`. Thay thế trạng thái lỗi chuyển động của bản trước trong ghi chú lịch sử bên trên. Cần mở lại game đã nạp module cũ.

## Chạy cơ khí toàn thân

Sau khi user chấp nhận đi chậm, đã thêm dáng chạy theo tốc độ thực với thân ngả trước, tay co và đánh nhịp theo chân, bước cao hơn và pha chuyển tải ngắn. Motor chạy2.2×, tăng đà/phanh theo lực bám; chạy tiến theo hướng thân thay vì chạy ngang độc lập với thân trên. Bản này thay quy tắc giữ bất động thân/tay của chỉnh rigid ban đầu, giữ nguyên tham số đi chậm. Kiểm chứng hiện tại và clip8robot ở `docs/jaeger-running/verification.md`.
