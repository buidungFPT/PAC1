> Đã ngừng sử dụng theo yêu cầu user: bốn slot đầu đã chuyển lại model gốc trong /Game/Jaegers. Nội dung dưới là lịch sử thử nghiệm.

# Kết quả

- Blender: bốn FBX + blend, khoảng 5–7 nghìn vertex/model; mọi vertex được gán một joint rigid.
- Unreal import: đủ bốn mesh mới trong /Game/JaegersRedesign, không ghi đè mesh cũ.
- Editor validation: đủ joint tay/chân, hierarchy chân và material hợp lệ cho cả bốn.
- Scripts/build.sh: native control/motion/dynamics/attack PASS, module Linux build thành công.
- Unreal automation PACI1.Jaegers: ImportedRigsAndSelection và RunningSteering đều Success. TestExit Linux trả 1 theo cơ chế forced exit; log có hai Success và Queue Empty, không có Result Fail.
- Preview: Scripts/Generated/RobotRedesign/lineup.png (render Blender).
- Log: Saved/Verification/RobotRedesign/.

## Giới hạn

Bản 3D hình khối giản lược từ ảnh, chưa có texture hao mòn hoặc chi tiết cơ khí như concept. Rig rigid, không phải skin mềm. Chỉ thay ngoại hình, vũ khí là phụ kiện; giữ gameplay hiện có. Đã kiểm tra asset/pose qua Unreal NullRHI; chưa xác nhận trực quan trong cửa sổ game hoặc trên Android.
