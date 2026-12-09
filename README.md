# PACI1 — mobile mech prototype (IRONTIDE)

## Trò chơi

Bối cảnh và cốt truyện gốc: Bulwark Corps vận hành các mech hai phi công để chặn "Brood" — đàn quái vật trồi lên từ
Tidegate, một cổng sống dưới đáy rãnh biển. Chiến dịch 9 màn: First Tide (Lisbon, đi bộ sơ tán) → Aftermath (Lagos) →
The Archive (Busan, ký ức của hoa tiêu) → Tromso (Spearback) → Seawall (Valparaiso) → Singapore Port → Singapore City →
Operation Lantern: Tidegate (Sparkjaw, Tuskhound, Thornmother; tàu hộ tống Anvil tự quá tải lò phản ứng, lấy core sample
để mở cổng) → Operation Lantern: Undervault (sơ tán hoa tiêu Okoye, nạp lò phản ứng, phi công Whitlock phóng ra và niêm phong
Tidegate). Tên mech, quái vật, nhân vật và địa danh đều do dự án tự đặt; không dùng tên hay cốt truyện của phim/IP khác.

Mech chơi được (sáu khung CC0 của Ramon Linares, từ gói atlas-09; ghi công không bắt buộc):
ATLAS-09, AETHER-02, SERAPH-03, RONIN-04, SCORPIO-05, TITAN-06. Giấy phép: `AssetSources/Mechs/` (CC0).
Animation Walk/Run bổ sung từ [Game Animation Sample của Epic Games](https://www.fab.com/listings/880e319a-a59e-4ed2-b268-b32dac7fa016), bản UE 5.4; đây là nguồn riêng với bộ mecha CC0. Clip retarget nằm trong `Content/Mechs/<Id>/GASP`, quy trình tại `docs/game-animation-sample/context.md`.
Quái vật Brood là hình khối dựng bằng code từ shape cơ bản của engine với material `M_Creature` (`Source/PACI1/KaijuVisual.h`);
các asset model quái vật cũ trong `Content/Characters` không còn được tham chiếu và có thể xóa.

Project chính theo lựa chọn của user: `/home/hiepcao/pacific rim/PACI1/PACI1.uproject`.
UE 5.4.4; sân thử điều khiển/đạn/hiệu ứng/âm thanh, màn hình ngang hướng tới Android.
Project `PacificRim.uproject` ở thư mục cha là scaffold cũ. Không dùng bản đó để kiểm chứng PACI1.

## Trạng thái build

Bản sửa chuyển động nặng đã build/link Linux thành công; native tests và bốn bài
Unreal automation PACI1 đạt. Lỗi quái vật ghi ở bản báo cáo cũ không còn chặn bản build
hiện tại; đợt sửa chuyển động này không thay đổi source quái vật.

Chi tiết chuyển động, thông số vật lý và clip kiểm chứng:
`/home/hiepcao/pacific rim/PACI1/docs/heavy-locomotion/verification.md`.

## Build, tạo content, chạy

Chạy trong terminal (đường dẫn có khoảng trắng nên cần dấu nháy):

```bash
cd '/home/hiepcao/pacific rim/PACI1'
bash Scripts/build.sh
# Sau khi build toàn module thành công:
bash Scripts/create_content.sh
bash Scripts/play.sh
```

Mặc định engine ở `/home/hiepcao/Applications/Unreal_Engine_5.4.4`.
Có thể đặt `UE_ROOT` để dùng vị trí engine khác. Script build chạy native tests trước Unreal.
Map mặc định `/Game/Maps/MechArena`; GameMode `/Script/PACI1.PacificGameMode`.
Content generation tạo/cập nhật đúng năm SoundWave, năm material và map MechArena;
WAV tự tổng hợp trong `Scripts/Generated`, không dùng tài nguyên game thương mại.
Nên lưu scene đang sửa trước khi chạy importer (nó mở map MechArena trong process editor riêng).
Editor đang mở trước build cần mở lại để nạp module mới.

## Điều khiển

- PC: WASD chọn hướng di chuyển theo camera; robot xoay thân về hướng đó rồi tiến, áp dụng cho cả đi bộ và chạy. Giữ Shift để chạy; đổi hướng gắt sẽ phanh rồi xoay. Chuột ngắm, giữ chuột trái tấn công, Esc thoát.
- Cảm ứng: chạm nút RUN phía trên/bên phải joystick để bật/tắt chạy; nhấc ngón di chuyển hoặc mất focus sẽ hủy yêu cầu chạy.
- Cả sáu mecha lấy dáng Walk/Run trực tiếp từ Game Animation Sample của Epic, retarget riêng theo skeleton. Chỉ đổi thời gian phát theo vận tốc; đã bỏ procedural gait, stride warping, IK chân, contact planner và servo tạo dáng cũ. Bắt đầu/dừng blend giữa clip Idle mới và Walk/Run; xoay dùng Walk. Clip Idle Epic được retarget riêng, không giữ chân ở giữa một bước đi. Thiếu clip mới giữ reference pose, không quay lại animation cũ. Địa hình do capsule motor xử lý, không uốn chân theo nền.
- Chạy đạt tối đa 2.2 lần tốc độ đi bộ tùy robot; nhả Shift/RUN phanh dần về đi bộ. Melee/hit dùng clip thân trên, death dùng clip toàn thân; bắn giữ pose clip và ngắm thân trên, không có clip Fire riêng. Chân tiếp tục theo clip di chuyển.
- Cảm ứng: joystick trái, vuốt phải xoay camera, giữ FIRE/MELEE bằng ngón thứ ba.
- Vai của ngón được giữ đến khi nhả; không chuyển vai khi kéo qua vùng khác.
- Joystick cố định tại 14% chiều rộng / 78% chiều cao, deadzone 10%, giới hạn biên.
- Di chuyển theo lực/khối lượng, lực kéo giới hạn bởi ma sát; actuator tăng lực dần.
  Tăng tốc khoảng 3–5 giây tùy robot, nhả điều khiển vẫn cần quãng phanh; đổi chiều
  triệt tiêu đà trước. Thân quay theo mô-men/quán tính, phần ngắm có độ trễ.
- Khi di chuyển, sự kiện đặt chân theo pha tiếp đất của clip điều khiển âm thanh bước và camera nhún; khi xoay tại chỗ cũng dùng pha của clip; khi đứng yên phát clip Idle mới.
- Các giá trị mass/force là hiệu chỉnh cho game; chưa phải mô phỏng rigid-body toàn robot.
- Vũ khí/chế độ đánh theo từng mech (xem `docs/jaeger-mocap/result-runtime.md`). Nhấn **V** hoặc chạm ô **V / TAP: SWITCH** để đổi chế độ;
  **Z** chọn cận chiến, **X** chọn tầm xa; sân tập và chiến dịch đều hỗ trợ. Không tự đổi theo khoảng cách.
  Cận chiến bằng nút tấn công chính gây 48 damage tại thời điểm ra đòn (0.35 giây), một lần mỗi chu kỳ khoảng 1 giây;
  trace theo vai–bàn tay, có kiểm tra vật cản. Mech trúng đòn phát clip phản ứng (ngực/đầu luân phiên); hạ máu về 0 phát clip gục.
- Mục tiêu có 240 máu, mỗi phát bắn 24 damage, hồi sinh sau 5 giây. Mỗi vũ khí tầm xa giữ nhịp bắn danh nghĩa riêng;
  khung hình quá chậm bỏ các phát lỡ, không bắn loạt bù. Trace từ camera chọn điểm ngắm,
  trace thân–nòng và nòng–điểm ngắm kiểm tra vật cản trước khi gây damage.

## Kiểm tra thủ công tiếp

1. Build, import lại, mở game bằng script trên; kiểm tra robot/scene/HUD/material và âm thanh.
2. Giữ ba ngón đồng thời, nhả từng ngón, kéo ra ngoài vùng; không kẹt input sau background/mất focus.
3. Đi thẳng/lùi/ngang/chuyển hướng rồi nhả: robot tăng tốc/phanh, súng vẫn theo camera.
4. Đưa camera và nòng cạnh tường: camera không xuyên, nòng bị chắn không gây damage xuyên vật cản.
5. Giữ bắn mục tiêu: chết một lần, không nhận damage khi chết, hồi sinh đầy máu sau 5 giây.
6. Nghe bước chân, servo lúc bắt đầu đi sau khi đứng yên, súng, impact và explosion.

## Android

Đã đặt landscape/ARM64 và khai báo map/audio/material trong cook settings.
Chưa có SDK/NDK/adb được phát hiện, chưa tạo APK hoặc chạy thiết bị thật.
Cần cài toolchain tương thích UE 5.4, xác nhận Android trong Platforms/SDK Management,
đóng gói Development cho thiết bị ARM64, rồi kiểm tra ba ngón, audio và hiệu năng trực tiếp.
Không suy ra khả năng chạy Android từ ảnh Linux.

Bằng chứng/giới hạn chi tiết: `/home/hiepcao/pacific rim/docs/prototype/verification.md`.
