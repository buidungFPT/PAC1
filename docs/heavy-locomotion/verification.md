# Chuyển động robot nặng — PACI1

Ngày 2026-12-07. Bản sửa theo yêu cầu trực tiếp của user: robot khổng lồ có trọng lượng, chuyển động chậm và có lực/quán tính, không dùng dáng chạy chu kỳ như nhân vật nhẹ. Giữ project PACI1 và các model đang có. Không sửa Kaiju, controller/HUD, bản đồ hoặc pipeline asset.

## Đã thay đổi

- `JaegerDynamics.h` và `JaegerMovementComponent.*`: tích phân lực/khối lượng; giới hạn lực theo ma sát; actuator lên lực dần; phanh ngược chiều động lượng; tốc độ hành trình theo cùng giới hạn động năng; mô-men xoay qua mô-men quán tính. Giữ collision sweep, floor/step/slide và falling của CharacterMovement.
- `PacificCharacter.*`: dùng movement component mới, cấu hình mass theo Jaeger; cập nhật pose sau chuyển động vật lý, không giải chân trước rồi kéo cả thân đi. Tiếng bước/camera nhún theo tiếp xúc chân, bỏ bob chu kỳ theo tốc độ.
- `JaegerMotion.h`, `JaegerVisualComponent.*`: chuyển tải trước nhấc chân, một chân swing mỗi lần, giữ vị trí và hướng chân trụ trong world space, dự đoán điểm đặt theo vận tốc và hướng quay, sửa dự đoán sớm khi phanh/tăng tốc, giữ nguyên chiều dài đùi/cẳng chân, pole gối theo rig, hạ pelvis chỉ khi cần tầm với. Bỏ việc teleport anchor khi quá stride.
- Tay/ngắm có độ trễ, chuyển vào/ra tư thế bắn có blend; không đổi pose tay ngay tức thì theo nút bắn.
- Có nhánh thả điểm tựa trong falling, tái đặt khi grounded. Gait tiêu thụ đủ delta; giữ đúng chân của sự kiện khi một frame đi qua cả touchdown và settle.
- Harness development và script capture chỉ chạy khi gọi chủ động; không tự chạy trong gameplay bình thường.

## Thông số vật lý và cách hiểu

Đây là **mô hình điều khiển có cơ sở vật lý kết hợp animation/IK**, không phải rigid-body simulation của toàn bộ từng chi tiết robot. Model trong sân tập cao 540 cm đại diện robot khoảng 80 m; hệ số trình bày `540/8000`, vận tốc SI đổi sang world cm/s bằng `6.75`. Không phóng to cả map hoặc giả robot hiện tại thật sự cao 80 m trong collision scene.

Các khối lượng dưới đây là giả định hiệu chỉnh cho game, **không phải thông số phim chính thức**. Tốc độ không tự suy ra chỉ từ khối lượng: ở đây dùng giới hạn động năng chung, `v_max = 100 × sqrt(2.4e6 / massKg)` cm/s. Lực drive 10 MN, phanh tối đa 18 MN, ma sát 0.7, g=9.81 m/s², actuator time constant 0.65 s. Gia tốc drive danh nghĩa của Gipsy là 4.17 m/s² ở hệ SI, tương đương 28.125 cm/s² ở tỉ lệ sân tập. Có giới hạn lực kéo `F ≤ μmg`.

Mô-men quán tính xoay dùng xấp xỉ `I=m r²`, r=10 m; torque tối đa 144 MN·m, vận tốc góc mục tiêu tối đa khoảng 25.8°/s. Đây là bộ điều khiển có giảm chấn để không xoay tức thì, chưa phải phân bố tensor inertia từ geometry. Chọn model đang chuyển động bảo toàn động lượng tuyến tính/góc theo profile; vận tốc có thể tạm lớn hơn governor của model mới và được motor/phanh điều chỉnh dần.

Kết quả mô phỏng dynamics độc lập, bước thời gian 1 ms; thời gian tăng tốc tới 95%, phanh từ hành trình tới <0.01 cm/s:

| Robot | Khối lượng giả định (triệu kg) | Vận tốc sân tập (cm/s) | Tăng tốc 95% (s) | Phanh (s) | Quãng phanh sân tập (cm) |
|---|---:|---:|---:|---:|---:|
| Gipsy Danger | 2.4 | 100.00 | 4.026 | 2.379 | 127.62 |
| Striker Eureka | 2.1 | 106.90 | 3.808 | 2.430 | 135.62 |
| Cherno Alpha | 2.9 | 90.97 | 4.362 | 2.525 | 124.65 |
| Crimson Typhoon | 2.2 | 104.45 | 3.882 | 2.405 | 132.27 |
| Coyote Tango | 2.6 | 96.08 | 4.165 | 2.408 | 125.74 |
| Tacit Ronin | 2.3 | 102.15 | 3.955 | 2.387 | 129.61 |
| Romeo Blue | 2.7 | 94.28 | 4.232 | 2.448 | 125.36 |
| Horizon Brave | 2.8 | 92.58 | 4.298 | 2.487 | 124.99 |

Nguồn số đo: `/home/hiepcao/pacific rim/PACI1/Saved/Verification/HeavyLocomotion/Final/dynamics-summary.csv`. Kết quả này khác với thời điểm nhả trong clip: clip nhả ở giây 7, ghi lại phanh tới khoảng giây 10.

## Kiểm chứng bằng công cụ

- `bash Scripts/build.sh`: ba executable native PASS (controls, gait, dynamics), UnrealEditor Linux Development compile/link PASS. Log `/home/hiepcao/pacific rim/PACI1/Saved/Verification/heavy-build.log`.
- `Automation RunTests PACI1.`: cả bốn test Success, exit code 0: Campaign2013.RuntimeProgression, Jaegers.ImportedRigsAndSelection, KaijuDuel.MatchLifecycle, Mech.TargetLifecycleAndCover. Chỉ chạy kiểm tra các mode có sẵn, không sửa chúng. Log cuối `/home/hiepcao/pacific rim/PACI1/Saved/Verification/heavy-final-tests.log`.
- Native dynamics: F/m, traction, động lượng/inertia, actuator ramp, 3–5 s tăng tốc cả tám profile, phanh, đổi chiều không snap, lực ngang không vượt motor governor, giữ external overspeed, frame subdivision, dt không hợp lệ và không crawl khi nhả hết input. Đã quan sát regression RED→GREEN cho residual actuator creep.
- Gait native: transfer/swing/settle, luân phiên chân, đường nâng/đặt có vận tốc đầu/cuối bằng 0, sự kiện LandSide không đổi theo chân kế tiếp khi frame khựng.
- UE rigs: khởi động/đi/phanh/lùi/quay 16 giây mỗi model; chân trụ lệch <2 cm; không kéo dài segment; không cả hai chân swing; không nhảy chân >12 cm/frame ở 60 Hz; tay theo yaw ngắm; thêm frame 250 ms và thả/tái đặt điểm tựa falling. Test trước sửa từng bắt lỗi overreach và touchdown đặt nhầm chân, test hiện tại đạt.
- Review độc lập: `/home/hiepcao/pacific rim/PACI1/docs/heavy-locomotion/review-result.md`; hai P2 về delta và falling đã đóng bằng code review + test/log.

## Clip và quan sát thực tế

Trạng thái capture: **đã ghi đủ tám model**, 2.688 frame gốc; FFprobe xác nhận mỗi MP4 960×720, 12 fps, 336 frame và 28 giây. Kết quả cuối được lưu tại `Final/results.json`, kiểm tra tại `Final/clip-validation.json`, marker `Final/capture-complete.json`. Vận tốc đỉnh từng model khớp profile; telemetry xác nhận dừng hẳn tại giây 10 và 17 ở cả tám clip. Không có dòng runtime Error/Assertion/Critical trong tám log capture. Không dùng clip cũ hoặc lượt synthetic-key không di chuyển làm bằng chứng. Trong lúc capture có sửa thứ tự ghi log/clear timer của harness để tránh đọc capture sau khi callback bị hủy; không đổi movement/pose trong các clip.

Thư mục: `/home/hiepcao/pacific rim/PACI1/Saved/Verification/HeavyLocomotion/Final/`.

Đã xem các chuỗi ảnh trích từ cả tám clip (contact sheets) và chuỗi bước dày hơn của Cherno; không đánh đồng xem ảnh với nghiệm thu đầy đủ nhịp chuyển động phim. Trong ảnh có lần lượt nhấc/đặt chân và đổi góc thân, không thay nguyên robot bằng rung cả khối. Những giới hạn rig/phụ kiện nhập vẫn còn; ví dụ Gipsy có chi tiết dài ngang vai từ asset cũ, không coi đó là cơ cấu đã khớp phim.

Tên video: `GipsyDanger.mp4`, `StrikerEureka.mp4`, `ChernoAlpha.mp4`, `CrimsonTyphoon.mp4`, `CoyoteTango.mp4`, `TacitRonin.mp4`, `RomeoBlue.mp4`, `HorizonBrave.mp4`.
Mỗi model có MP4 960×720, 28 giây, **12 fps thực**, frame gốc PNG và telemetry.csv. Simulation 24 Hz; screenshot mỗi hai frame. Audio bị tắt; không tuyên bố kiểm tra nghe. Đây là clip kiểm tra dáng, không phải đo FPS game hoặc hiệu năng Android.

Timeline: 0–2 s idle; 2–7 s khởi động/đi tiến; 7–10 s phanh; 10–14 s bước ngang/đổi hướng; 14–17 s phanh; 17–21 s lùi/đổi hướng; 21–24 s dừng; 24–28 s quay theo hướng ngắm. Camera cố định theo vị trí root để thấy chân/toàn thân, hai góc nhìn chuyển ở giây 14. Harness inject intent trong development, đi qua movement solver thật; không phải mô phỏng thao tác bàn phím/ba ngón bằng tay.

Ảnh shoulder camera của gameplay bình thường sau sửa (không kích hoạt harness):
`/home/hiepcao/pacific rim/PACI1/Saved/Verification/HeavyLocomotion/Final/shoulder-final.png`.
Startup log xác nhận PacificGameMode/Gipsy; frame có HUD/tâm ngắm/sân tập. Đây là kiểm tra scene/camera,
không thay cho thao tác PC/ba ngón bằng tay.

## Mức độ giống phim và giới hạn

Mục tiêu là cơ chế chịu tải và cảm giác nặng của Pacific Rim 2013. Tham khảo cách ILM mô tả khối lớn chuyển động trơn, phối với cơ cấu nhỏ trong [phỏng vấn Hal Hickel](https://www.artofvfx.com/pacific-rim-hal-hickel-animation-supervisor-ilm/) và nguồn [Behind the Magic: Building Jaegers](https://www.youtube.com/watch?v=l2yoTMUzBLY). Đợt này không trích xuất hoặc retarget animation phim gốc; không có clip phim được user cung cấp để frame-match.

Không tuyên bố “y hệt phim” chỉ từ test đạt. Các rig nhập có chất lượng và bind pose khác nhau; vật liệu, phụ kiện/giáp theo asset cũ vẫn có giới hạn. Chưa tái dựng đầy đủ piston/giáp trượt hoặc choreography riêng từng Jaeger. Cần đánh giá clip trực tiếp về phong cách và đối chiếu phim; không thể suy ra từ công thức lực rằng animation đã đúng nghệ thuật.

Falling/250ms hitches được kiểm tra ở mức rig/source; chưa ghi clip thả từ bục hoặc thử dốc/địa hình bậc phức tạp. Input đa điểm, nghe audio, Android, cook/package và hiệu năng trên điện thoại chưa được xác nhận trong lượt này. Không commit/push; không sửa phần Kaiju theo yêu cầu giữ nguyên.

## Chạy lại

```bash
cd '/home/hiepcao/pacific rim/PACI1'
bash Scripts/build.sh
bash Scripts/play.sh
# Chỉ capture Gipsy, hoặc bỏ --models 0 để ghi đủ tám:
python3 Scripts/capture_heavy_locomotion.py --models 0
```

Đóng rồi mở lại phiên game/editor đã nạp module cũ để dùng binary mới. Script capture tạo instance riêng và chỉ dừng instance do nó tạo khi timeout.

## Điều chỉnh phong cách cứng cáp tiếp theo

Theo phản hồi dáng đi còn mềm, bản tiếp theo bỏ gait roll/acceleration lean và arm sway, hạ độ dịch hông/bước, thêm servo hướng segment. Xem `docs/rigid-locomotion/verification.md` cho thông số,5/5 automation và clip mới. Các số/capture trong tài liệu heavy-locomotion này mô tả bản trước điều chỉnh phong cách.
