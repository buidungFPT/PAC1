# Sân thử mobile mech trong PACI1

Project: `/home/hiepcao/pacific rim/PACI1/PACI1.uproject`.
Thiết kế: `/home/hiepcao/pacific rim/docs/superpowers/specs/2026-12-07-mobile-mech-design.md`.
Engine: `/home/hiepcao/Applications/Unreal_Engine_5.4.4` (UE 5.4.4).

## Mở và chạy

```bash
cd '/home/hiepcao/pacific rim/PACI1'
bash Scripts/build.sh
bash Scripts/play.sh
```

Sau khi build C++, đóng/mở lại editor đang chạy để nạp module mới. Hoặc mở project bằng UnrealEditor, mở `/Game/Maps/MechArena`, bấm Play. Map có game mode `PacificGameMode`; arena/robot/targets/lighting được tạo bởi C++ khi Play. Có 5 SoundWave và 5 material được lưu trong Content/Audio và Content/Materials, map được lưu trong Content/Maps/MechArena.umap.

Nếu cần tái tạo asset sau khi thay source sinh:

```bash
'/home/hiepcao/Applications/Unreal_Engine_5.4.4/Engine/Binaries/Linux/UnrealEditor-Cmd' \
  '/home/hiepcao/pacific rim/PACI1/PACI1.uproject' /Engine/Maps/Entry \
  '-ExecutePythonScript=/home/hiepcao/pacific rim/PACI1/Scripts/create_content.py' \
  -unattended -NullRHI -nosound
```

Dấu hiệu thành công: `MECH_CONTENT_COMPLETE`. Script tạo âm thanh gốc bằng Python standard library, import vào Unreal, tạo material và lưu map. Không lấy asset từ game tham chiếu.

## Điều khiển

- PC: WASD di chuyển theo hướng camera; chuột ngắm; giữ chuột trái bắn; Escape thoát cửa sổ game độc lập.
- Mobile ngang: kéo vùng trái dùng joystick; vuốt vùng phải ngắm; giữ vòng FIRE bắn. Ba ngón giữ vai độc lập; nhả ngón nào dừng tác vụ đó. Deadzone 10%, joystick giới hạn vòng tròn.
- Robot tăng tốc/phanh có quán tính, thân quay trễ, phần súng theo hướng ngắm; spring arm tránh vật cản. Mục tiêu có 240 HP, mỗi phát 24 damage, hồi sinh sau 5 giây. HUD hiển thị máu mục tiêu đang ngắm, khoảng cách, số phát và số lần hạ mục tiêu.
- Nhịp bắn 0,18 giây, bỏ phát bị lỡ khi stall dài để tránh dồn burst. Có flash/tracer/sparks/explosion, rung camera và âm thanh bước/servo/súng/va đạn/nổ.
- Mất focus/background xóa input đang giữ. Thử giữ di chuyển/bắn rồi chuyển cửa sổ, quay lại phải không bị kẹt điều khiển.

## Kiểm chứng

Test C++ thuần:

```bash
g++ -std=c++17 -Wall -Wextra -Werror -pedantic Tests/control_model_test.cpp -o /tmp/paci1-controls
/tmp/paci1-controls
```

Test Unreal:

```bash
'/home/hiepcao/Applications/Unreal_Engine_5.4.4/Engine/Binaries/Linux/UnrealEditor-Cmd' \
  '/home/hiepcao/pacific rim/PACI1/PACI1.uproject' /Engine/Maps/Entry \
  '-ExecCmds=Automation RunTests PACI1.Mech;Quit' \
  -SessionId=ABA13195A3CA4D8AA1F40BC0E3117AC8 -unattended -NullRHI -nosound
```

Kiểm tra bằng tay: di chuyển chéo/phanh, quay thân và súng riêng; tiến sát cover kiểm tra camera; ngắm mục tiêu giữ bắn 10 phát để hạ, chờ 5 giây hồi sinh; ngắm qua mép cover kiểm tra nòng bị chắn; thử ba ngón và nhả từng ngón trên thiết bị thật.

## Android

Cấu hình Landscape, arm64, map/material/audio đưa vào cook. Chưa đóng APK/chạy điện thoại. Máy kiểm tra chưa có adb/sdkmanager trong PATH; cần cài bộ SDK/NDK/JDK tương thích hướng dẫn Android của UE 5.4, cấu hình Platforms > Android, chạy Android SDK validation rồi Package Project > Android. Kiểm tra lại cảm ứng ba ngón, background/resume, âm thanh, tỷ lệ màn hình và FPS trên điện thoại. Kết quả Linux không thay cho xác nhận thiết bị thật.

Không có multiplayer, cửa hàng, tài khoản hay mode chiến đấu mới trong phạm vi sân thử này. KaijuDuel là công việc riêng trong cùng project; task này không sửa source KaijuDuel.
