# Tích hợp Game Animation Sample — 2026-12-09

## Trạng thái

Đã tích hợp **Walk/Run của Epic cho sáu mecha vào PACI1**, không thay project. Chưa chốt kiểm chứng trên source mới nhất vì có phiên khác sửa đồng thời runtime/test locomotion. Đã hỏi user cách phối hợp; không hoàn tác hoặc ghi đè các thay đổi đó.

## Phần task này đã làm

- Nguồn UE 5.4: `/home/hiepcao/pacific/GameAnimationSample`. Chọn `M_Neutral_Walk_Loop_F` và `M_Neutral_Run_Loop_F`; chưa tích hợp toàn bộ thư viện 500+ animation hoặc Motion Matching.
- 12 clip retarget riêng theo skeleton: `/home/hiepcao/pacific/PACI1/Content/Mechs/<Id>/GASP/A_<Id>_{Walk,Run}.uasset`. Walk 29 frame/.967 giây, Run 19 frame/.633 giây ở 30 fps, có frame kết thúc bằng frame đầu.
- `/home/hiepcao/pacific/PACI1/Content/GASP`: source chuẩn hóa và IK Rig/Retargeter để tái tạo. Hướng +Y của clip Epic đổi sang +X ở cả animation và source retarget pose; loại planar root travel, giữ nhún thân; đồng bộ pha theo cực đại chân trái. Không sửa `Scripts/MechImport` hay animation CC0 gốc.
- `/home/hiepcao/pacific/PACI1/Scripts/GameAnimationSample/import_locomotion.{sh,py}`: copy nguồn cần thiết, kiểm tra UE 5.4 và collision, retarget/bake bằng API UE cài trên máy; dùng khóa `Saved/ue-tool.lock`, kiểm tra marker hoàn tất. Các bản copy nguồn trong PACI1 bỏ tham chiếu sample-only bị thiếu (notify/modifier và post-process/physics); project nguồn không bị sửa.
- `JaegerVisualComponent.cpp`: ưu tiên GASP cho Walk/Run, dùng asset Anims gốc nếu GASP chưa có. Không chủ động thay gait/IK/stride runtime trong task này.
- `JaegerVisualComponent.h`, `Tests/JaegerClipTests.cpp`: thêm test `PACI1.Jaegers.GameAnimationSample`, kiểm tra đúng đường dẫn runtime, skeleton đích, loop seam và giữ melee gốc.
- README bổ sung nguồn Epic, mô tả Walk/Run mới và fallback; không nhận animation Epic là CC0.

## Lệnh và bằng chứng

Chạy từ `/home/hiepcao/pacific/PACI1`.

```bash
bash Scripts/GameAnimationSample/import_locomotion.sh
bash Scripts/build.sh
flock Saved/ue-tool.lock /home/hiepcao/Applications/Unreal_Engine_5.4.4/Engine/Binaries/Linux/UnrealEditor-Cmd "$PWD/PACI1.uproject" '-ExecCmds=Automation RunTests PACI1.Jaegers;Quit' -unattended -nullrhi -nosplash -nop4 -stdout -FullStdOutLogOutput
flock Saved/ue-tool.lock /home/hiepcao/Applications/Unreal_Engine_5.4.4/Engine/Binaries/Linux/UnrealEditor-Cmd "$PWD/PACI1.uproject" '-ExecCmds=Automation RunTests PACI1.;Quit' -unattended -nullrhi -nosplash -nop4 -stdout -FullStdOutLogOutput
python3 -m unittest Tests.test_mech_assets
python3 -m py_compile Scripts/GameAnimationSample/import_locomotion.py
bash -n Scripts/GameAnimationSample/import_locomotion.sh
```

- Test mới trước nối runtime: fail đúng vì 12 asset runtime vẫn ở `Anims`; log `/home/hiepcao/pacific/PACI1/Saved/GameAnimationSample/red-test.log`.
- Import cuối exit 0, marker `GASP_IMPORT_COMPLETE`, đủ 12 clip; log `/home/hiepcao/pacific/PACI1/Saved/GameAnimationSample/import-final.log`, report `/home/hiepcao/pacific/PACI1/Saved/GameAnimationSample/import-report.json`. Lượt này có warning khi lần đầu load mesh source còn tham chiếu post-process/physics; sau save, xác nhận hai tên package đó không còn trong uasset. Những lượt thử trước có lỗi API/ensure compression; không dùng chúng làm bằng chứng đạt.
- Build exit 0: bảy native suites đạt, editor build/link đạt và lần cuối up-to-date, không compiler warning. Log `/home/hiepcao/pacific/PACI1/Saved/GameAnimationSample/build.log` và `/home/hiepcao/pacific/PACI1/Saved/GameAnimationSample/build-final.log`. **Source/binary sau đó bị phiên khác sửa/build tiếp**, nên kết quả này không xác nhận snapshot hiện tại.
- Jaegers sau tích hợp: **9/9 đạt**, exit 0; log `/home/hiepcao/pacific/PACI1/Saved/GameAnimationSample/jaegers.log`. Walk sole/body ratios .019–.132, Run .088–.184; dưới ngưỡng gốc .20/.25. IK nâng nền 25cm cho offsets 25/25. Không nới ngưỡng.
- Python asset tests **9/9 đạt**, exit 0; syntax Python/shell đạt. Log `/home/hiepcao/pacific/PACI1/Saved/GameAnimationSample/python-assets.log`.
- Full suite mới nhất **16/17 đạt, exit 255**; `LocomotionClips` fail exact leg-pose comparisons trên cả sáu mecha. Log `/home/hiepcao/pacific/PACI1/Saved/GameAnimationSample/full-automation.log`. Trong lúc chạy, source có thay đổi đồng thời (runtime 18:16:41, test 18:17:41, binary rebuild 18:17:57); chưa thể quy kết lỗi cho snapshot cuối ổn định. Test GameAnimationSample vẫn đạt. Warning Servo đã có ở lượt Jaegers; không sửa audio/campaign ngoài scope.

## Hình ảnh trong game

```bash
flock Saved/ue-tool.lock /home/hiepcao/Applications/Unreal_Engine_5.4.4/Engine/Binaries/Linux/UnrealEditor "$PWD/PACI1.uproject" /Game/Maps/MechArena -game -windowed -ResX=960 -ResY=720 -unattended -nosplash -nop4 -nosound -UseFixedTimeStep -FPS=24 -Jaeger=0 -RunLocomotionAudit '-ExecCmds=sg.TextureQuality 0,r.Streaming.PoolSize 128,sg.ShadowQuality 0,sg.EffectsQuality 0,HeavyLocomotionAudit' "-LocomotionOutput=$PWD/Saved/GameAnimationSample/Capture" -stdout -FullStdOutLogOutput
ffmpeg -v error -framerate 12 -i Saved/GameAnimationSample/Capture/Atlas09/frame-%05d.png -frames:v 144 -c:v libx264 -pix_fmt yuv420p -crf 20 Saved/GameAnimationSample/walk-run.mp4
```

- `/home/hiepcao/pacific/PACI1/Saved/GameAnimationSample/walk-run.mp4`: ffprobe xác nhận 960×720, 12fps, 144 frame, 12 giây, gồm Walk và Run.
- `/home/hiepcao/pacific/PACI1/Saved/GameAnimationSample/contact-sheet.jpg`: đã xem chuỗi bước 2.5–8.5 giây.
- Walk: `/home/hiepcao/pacific/PACI1/Saved/GameAnimationSample/Capture/Atlas09/frame-00042.png`.
- Run: `/home/hiepcao/pacific/PACI1/Saved/GameAnimationSample/Capture/Atlas09/frame-00090.png`.
- Log `/home/hiepcao/pacific/PACI1/Saved/GameAnimationSample/capture.log`: 289 ảnh, khoảng 24 giây; process nhận dừng (exit 143) trước harness 28 giây, chưa có telemetry.csv. Không coi là lượt harness hoàn tất.

Atlas có chuyển động tay/thân, nâng gối và bước từ clip Epic. Ở góc quay này không thấy lê chân liên tục; chưa xác nhận triệt tiêu mọi trượt/xuyên nhẹ hoặc va chạm giáp. Chỉ xem Atlas, chưa visual toàn bộ sáu mecha, dốc phức tạp hoặc Android. Capture có trước thay đổi runtime đồng thời; phải kiểm tra lại nếu phiên kia đổi cơ chế phát clip.

## Việc còn lại

1. Chờ user xác định phiên sửa locomotion còn lại đã dừng/hoàn tất; không tự ghi đè những sửa đổi đó.
2. Build trên source ổn định, xử lý fail `LocomotionClips` theo hành vi user đã chốt giữa hai phiên, rồi chạy lại full suite và capture nếu runtime thay đổi.

Không commit. Không xóa file người khác. Asset thử/raw do task này tạo được giữ ngoài Content trong `/home/hiepcao/pacific/PACI1/Saved/GameAnimationSample/DevelopmentAssets`.
