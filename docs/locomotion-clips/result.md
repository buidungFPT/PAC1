# Kết quả kiểm chứng Walk/Run mocap — 2026-12-09

## Thay đổi cuối

- `Source/PACI1/JaegerVisualComponent.cpp`: stride warping theo X quanh pelvis **reference**, thay vì pelvis đang dao động theo clip; rút excursion Y quanh vị trí chân reference, giữ bề ngang stance. Sửa trượt ngang khi đi của Ronin/Scorpio. Clip vẫn quyết định dáng chân/thân; IK nhẹ giữ nguyên.
- `Source/PACI1/Tests/JaegerClipTests.cpp`: đo Run trọn ba chu kỳ thay vì 180 frame cố định. Không thay ngưỡng Walk <0.20 / Run <0.25. Bằng chứng sai lệch cửa sổ cũ: Ronin đi từ phase .9781 đến .5533 (1.58 vòng), chỉ chứa một đoạn chân phải trụ; 18/180 mẫu gần đứng yên, percentile index 18 chọn mẫu kế tiếp đã nhấc chân (vX=59.081, vY=4.511 cm/s). Sau đo ba vòng: Ronin Run rest=0.054/0.049, sáu contact.
- `README.md`, mục Điều khiển: mô tả Walk/Run mocap, IK nhẹ, procedural cho idle/turn và chuyển tiếp.
- Không thay pipeline/assets. Các thử nghiệm đo sweep từng chân, thay GroundSpeed, đồng nhất phép đo mesh đã được bỏ vì không giải quyết lỗi. Không đổi `JaegerClip.h`, `JaegerVisualComponent.h` hay logic pure cuối cùng; native test không cần bổ sung. Instrumentation tạm đã bỏ.

## Lệnh và kết quả

Chạy từ `/home/hiepcao/pacific/PACI1`; UE `/home/hiepcao/Applications/Unreal_Engine_5.4.4`.

```bash
flock Saved/ue-tool.lock "$UE/Engine/Binaries/Linux/UnrealEditor-Cmd" "$PWD/PACI1.uproject" "-ExecCmds=Automation RunTests PACI1.Jaegers;Quit" -unattended -nullrhi -nosplash -nop4 -stdout -FullStdOutLogOutput
bash Scripts/build.sh
flock Saved/ue-tool.lock "$UE/Engine/Binaries/Linux/UnrealEditor-Cmd" "$PWD/PACI1.uproject" "-ExecCmds=Automation RunTests PACI1.;Quit" -unattended -nullrhi -nosplash -nop4 -stdout -FullStdOutLogOutput
python3 -m unittest Tests.test_mech_assets
```

- Jaegers ban đầu fail duy nhất LocomotionClips: Ronin Walk .211, Run phải .307; Scorpio Walk .210. Log `/home/hiepcao/pacific/PACI1/Saved/LocomotionVerification/jaegers.log`.
- Build cuối: exit 0; bảy native suites và editor build đạt, 0 warning. Log `/home/hiepcao/pacific/PACI1/Saved/LocomotionVerification/final-build.log`.
- Full automation cuối: **16/16 Success**, `TEST COMPLETE. EXIT CODE: 0`, process exit 0. Bao gồm toàn bộ Jaegers và LocomotionClips. Log `/home/hiepcao/pacific/PACI1/Saved/LocomotionVerification/final-full.log`.
- Python: **9/9 OK**, exit 0. Log `/home/hiepcao/pacific/PACI1/Saved/LocomotionVerification/python-assets.log`.
- Walk rest hai chân (tỷ lệ tốc độ chân/body): Atlas .122/.057, Aether .130/.063, Seraph .111/.047, Ronin .152/.087, Scorpio .157/.153, Titan .147/.079. Run cao nhất .104, đều dưới .25. IK flat=-225.2, raised=-200.2, offsets=25/25 cm.
- Không có test lỗi ngoài locomotion trong lượt đầu hoặc lượt cuối. Runtime warning ngoài scope: CampaignVerification.sav chưa tồn tại trong test campaign; Servo orphaned sound. Đây không phải compiler warning; không sửa campaign/audio. Warning Servo cũng có trong lượt ban đầu trước sửa. Chưa có baseline full suite trước task để kết luận tuyệt đối cho warning campaign.

## Hình ảnh

Lượt cuối dùng binary đã pass 16/16. Harness `HeavyLocomotionAudit` có sẵn, `-RunLocomotionAudit -UseFixedTimeStep -FPS=24 -Jaeger=0`, render 960×720, chụp 12 fps. Lệnh:

```bash
flock Saved/ue-tool.lock "$UE/Engine/Binaries/Linux/UnrealEditor" "$PWD/PACI1.uproject" /Game/Maps/MechArena -game -windowed -ResX=960 -ResY=720 -unattended -nosplash -nop4 -nosound -UseFixedTimeStep -FPS=24 -Jaeger=0 -RunLocomotionAudit '-ExecCmds=sg.TextureQuality 0,r.Streaming.PoolSize 128,sg.ShadowQuality 0,sg.EffectsQuality 0,HeavyLocomotionAudit' "-LocomotionOutput=$PWD/Saved/LocomotionVerification/Delivery" -stdout -FullStdOutLogOutput
ffmpeg -v error -framerate 12 -i Saved/LocomotionVerification/Delivery/Atlas09/frame-%05d.png -frames:v 144 -c:v libx264 -pix_fmt yuv420p -crf 20 Saved/LocomotionVerification/Delivery/Atlas09/walk-run.mp4
```

Đã xem contact sheet và frame Run cỡ đầy đủ: Atlas có bước nâng chân/gối, thân ngả và tay đánh theo clip, không còn dáng procedural cũ trong đoạn di chuyển. Không thấy lê chân liên tục hoặc xuyên nền rõ rệt ở góc quay này. Giữ `WalkMinRate=.65`, `RunMinRate=.55`: stride Walk ~.71, Run ~.33; Run vẫn nâng chân rõ, không thành kéo bàn chân sát đất. Test định lượng xác nhận bàn chân có đoạn gần đứng yên; không chứng minh không trượt ở mọi thời điểm hay không xuyên nhẹ ở mũi/gót.

- Ảnh chuỗi: `/home/hiepcao/pacific/PACI1/Saved/LocomotionVerification/delivery-sheet.jpg`.
- Walk: `/home/hiepcao/pacific/PACI1/Saved/LocomotionVerification/Delivery/Atlas09/frame-00054.png`.
- Run: `/home/hiepcao/pacific/PACI1/Saved/LocomotionVerification/Delivery/Atlas09/frame-00120.png`.
- Clip mới: `/home/hiepcao/pacific/PACI1/Saved/LocomotionVerification/Delivery/Atlas09/walk-run.mp4` (144 frame, 960×720, 12 fps, 12 giây).
- Log: `/home/hiepcao/pacific/PACI1/Saved/LocomotionVerification/delivery.log`.

Lượt cuối cửa sổ đóng ở frame engine 360 (`ViewportClosed`), exit 0; đã ghi đủ 144 ảnh gồm Walk và Run, nhưng **chưa hoàn tất harness 28 giây**, nên không có telemetry.csv cuối lượt. Không dùng exit 0 này để khẳng định harness hoàn tất. Lượt đầu thử binary cuối hết VRAM trước capture (4 GB GPU dùng gần hết khi có editor dự án khác); chỉ dừng process mình tạo, rồi render lại chất lượng thấp. Không thay config dự án. Các thư mục Capture/FinalCapture/VerifiedCapture là lượt trung gian, không dùng làm bằng chứng binary cuối.

## Giới hạn

Chưa kiểm tra Android, input cảm ứng thật, địa hình dốc phức tạp hoặc visual toàn bộ sáu model. Không commit, không xóa file người khác; mọi Unreal launch của task dùng chung flock. Không khẳng định triệt tiêu mọi trượt chân chỉ từ percentile test.
