# Chuyển động máy cứng cáp

Cập nhật 2026-12-07: đã sửa riêng lỗi chân khụy từ bind pose; xem `upright-fix.md`. Góc gối đứng mới 7.25–9.58° trên tám robot. Các số đo bên dưới là lịch sử trước sửa này.

Yêu cầu: sửa dáng đi mềm/ẻo lả thành chuyển động máy móc chắc chắn. Đợt này chỉnh pose/gait trong JaegerVisualComponent, không sửa model, Kaiju, HUD, controller, lực/khối lượng hoặc cơ chế bắn.

## Thay đổi

- Giữ thân thẳng: bỏ roll theo bước và nghiêng theo gia tốc. Chuyển tải hông ngang tối đa2cm thay vì10cm; hạ hông cơ bản2.5cm +1.5% chiều dài chân, thay cho5.5%; nén tiếp đất0.8cm.
- Bước ngắn và thấp: chuyển tải0.10–0.14s, swing0.32–0.44s, giữ tải sau chạm0.12s; độ nâng7cm cho Cherno,10cm cho các robot khác. Đường tiến chân có đoạn tăng tốc15%, hành trình đều70%, giảm tốc15%; không tăng tốc mạnh giữa bước như ease curve cũ.
- Giữ tư thế tay từ rig gốc khi đi. Hướng đoạn cánh tay chuyển bằng quaternion servo, upper40deg/s và forearm60deg/s trong component space; ngắm yaw35deg/s, pitch25deg/s. Không lấy vị trí chân làm nguồn đung đưa tay. Các giá trị là hiệu chỉnh phong cách, không phải giới hạn motor vật lý local hoặc số liệu phim.
- Giữ world-space contact/sole orientation, fixed limb lengths, nhánh falling và xử lý hitch đã có; giữ động lực mass/force/brake của phiên heavy-locomotion.

## Kiểm chứng

`Saved/Verification/RigidLocomotion/build.log`: build UE thành công; native control, motion và dynamics đều đạt. `tests.log`:5/5 automation đạt, exit0 (Campaign2013, Jaegers, KaijuDuel, Mech, Visuals).

Regression mới đã chạy RED trên code cũ: hông ngang9.94cm, roll1.19deg, forearm trái109–137deg/s lúc bắn. Sau sửa,8/8 rig đạt: hông1.99cm, roll0, hạ hông5.44–6.77cm, chân trụ trong sai số2cm qua đi/dừng/lùi/xoay, chân không kéo giãn, không nhảy vị trí vượt12cm/frame ở60Hz. Bộ test cũ về hitch250ms và rời mặt đất tiếp tục đạt.

Bộ kiểm tra bổ sung đo cả upper/lower trên tất cả tay hiện hữu, gồm tay thứ ba Crimson, qua đổi hướng ngắm, bắn, nhả và giữ yên. Peak upper40.01deg/s, lower60deg/s; độ trôi hướng sau ổn định0. Các arm đối hướng ở rig nguồn được chờ tối đa180/40=4.5s sau nhả trước khi đo giữ yên. Không suy từ giới hạn segment rằng tốc độ motor local cũng là40/60.

Review độc lập ở `review.md`: khoảng trống coverage đã bổ sung, không còn yêu cầu sửa source. Bản sao source trước sửa và log RED nằm dưới `Saved/Verification/RigidLocomotion`.

## Clip và chạy lại

Chạy game sau khi đóng phiên game cũ để nạp module mới:

```bash
bash '/home/hiepcao/pacific rim/PACI1/Scripts/play.sh'
```

Ghi lại bằng chính viewport engine, không chụp desktop:

```bash
python3 '/home/hiepcao/pacific rim/PACI1/Scripts/capture_heavy_locomotion.py' --output '/home/hiepcao/pacific rim/PACI1/Saved/Verification/RigidLocomotion/Final'
```

Mỗi clip gồm28s: đứng, bắt đầu đi, tăng tốc, phanh, đi ngang/xoay, dừng, lùi, dừng và xoay tại chỗ. Camera theo dõi thân từ góc trước/bên. Simulation24Hz, ghi12fps, tắt âm thanh; đây là bằng chứng hình ảnh chuyển động, không phải phép đo hiệu năng FPS hoặc kiểm tra input cảm ứng. Clip và telemetry từng robot ở `Saved/Verification/RigidLocomotion/Final`; bản cũ giữ tại `Saved/Verification/HeavyLocomotion/Final`.

Đây là điều khiển animation/IK cơ khí trên rig hiện có, chưa phải mô phỏng từng piston/khớp vật lý hoặc tái tạo chính xác animation phim. Rig cứng gần đúng của Striker/Cherno giữ giới hạn gán chi tiết từ nguồn. Chưa kiểm tra Android, địa hình dốc phức tạp hoặc thiết bị âm thanh trong đợt này. Không commit/push.

## Thay thế phong cách sau phản hồi phim

User phản hồi thân trên/dưới không khớp: chỉnh coordinated-locomotion đã bỏ quy tắc giữ thân/tay bất động, cho hông/ngực/vai phối hợp từ bước chân. User chấp nhận đi chậm, sau đó yêu cầu chạy; hướng dẫn hiện tại ở `docs/jaeger-running/verification.md`. Thông số/capture rigid trong tài liệu này là bản trước các chỉnh đó.
