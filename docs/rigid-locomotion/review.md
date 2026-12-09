# Rà soát rigid locomotion

Phạm vi: đọc context.md/plan.md, JaegerVisualComponent.{h,cpp}, JaegerMotion.h, JaegerTests.cpp, jaeger_motion_test.cpp và phần output của capture harness/script. So sánh visual implementation với bản .before. Không sửa source, không mở engine, không spawn agent.

## Kết quả rà soát lại

P2 đã giải quyết bằng coverage mới ở Source/PACI1/Tests/JaegerTests.cpp:150–202: lấy mẫu cả upper/lower của mọi arm hiện hữu, gồm Crimson arm3, xuyên suốt đổi yaw/pitch, fire/release và hold sau9.5s. Mẫu đầu được khởi tạo trước khi đo, kiểm tra giới hạn40/60deg/s với tolerance2deg/s và settled drift<.001. Thời gian hold tính đủ cho hành trình trở về dài nhất; không đổi runtime để làm test đạt.

Đã đọc /tmp/paci1-rigid-verified-tests.log sau khi hoàn tất: cả8 dòng RIGID_ALL_ARMS ghi upper40.01deg/s, lower60.00deg/s, settledDrift0.000000; ImportedRigsAndSelection Success; cả suite TEST COMPLETE EXIT CODE0. Không chạy engine độc lập.

P3 đã giải quyết bằng xác định rõ đây là tốc độ hướng segment trong component space, không tuyên bố motor local vật lý. Comment test mới ghi đúng giới hạn này. Không còn yêu cầu sửa source từ review. Vẫn cần capture/inspection final đủ8 rig bởi agent chính.

## Phát hiện ban đầu (đã xử lý)

### P2 — Regression actuator chỉ bảo vệ forearm trái ở component space, chưa bảo vệ toàn bộ actuator như tên assertion

Bằng chứng: Source/PACI1/Tests/JaegerTests.cpp:93–97 chỉ đo vector lowerarm_l → hand_l, chỉ từ frame >840; dòng141 gọi kết quả đó là “arm actuators turn <=70deg/s”. Không đo upperarm, tay phải, tay thứ ba Crimson, chuyển động aim ban đầu hay nhả firing. Đây là khoảng trống kiểm chứng so với plan yêu cầu shoulder actuator speed. Đề nghị đo cả upper/lower segment trên mọi arm hiện hữu xuyên suốt aim/fire/release và sau khi dừng. Không cần đổi ngưỡng hiện có.

### P3 — Giới hạn component-space segment không tương đương giới hạn tốc độ joint local

Source/PACI1/JaegerVisualComponent.cpp:350–355 giới hạn quaternion đưa rest vector tới hướng tuyệt đối trong component space, rồi AimLimb bù parent đã xoay. Spine được xoay trước ở dòng332. Vì vậy 40/60deg/s là giới hạn hướng segment theo component, không chứng minh motor shoulder/elbow local cũng có cùng ngưỡng; local elbow có thể nhận tổ hợp chuyển động upper và lower. Đây là giới hạn diễn giải, chưa tái hiện vượt tốc local trên rig thực tế. Nếu thông số 40/60 là motor limit vật lý thì cần đo local quaternion delta và điều chỉnh servo space; nếu là tốc độ nhìn thấy của segment thì cần mô tả đúng ý nghĩa. Không kết luận đây là blocker của gait.

## Đối chiếu và bằng chứng hiện có

- Offset lateral <=2cm, torso bỏ roll/acceleration lean, crouch thấp, giảm lift và timing ngắn đúng hướng plan. Quaternion actuator được reset khi đổi model; rest segment lấy từ reference rig; Crimson được xử lý trong vòng lặp ba arm.
- ActuatorTravel liên tục tại .15/.85, đơn điệu, vận tốc đầu/cuối bằng0 và peak 1/.85; kiểm tra math giữ nguyên contact event side qua hitch. Không thấy lỗi contact-side mới từ thay đổi profile này.
- Anchor/landing rotation vẫn world-space; stance foot không bị xoay theo actor. Vòng lặp Advance giới hạn tối đa ba chuyển stage nên hitch không bắt đầu thêm side ngoài side được báo; logic này giữ nguyên từ baseline.
- Đã đọc log do agent chính chạy /tmp/paci1-rigid-green2-tests.log: ImportedRigsAndSelection Success; cả8 rig lateral1.99cm, roll0, crouch5.44–6.77cm, left forearm59.73–60deg/s; toàn suite kết thúc exit0. Đây là bằng chứng từ log có sẵn, không phải reviewer chạy lại.
- Capture --output/LocomotionOutput dùng cùng root, default vẫn HeavyLocomotion/Final. Không thấy thay đổi runtime ngoài harness opt-in trong phần này.

## Giới hạn

Không chạy build/test độc lập, không xem đủ sequence/video final8 rig và không xác nhận cảm giác cơ khí bằng hình render. Test hiện có hướng đi forward/reverse và quay15deg/s; chưa chứng minh đồng thời strafe/turn nhanh, bất đồng mặt đất hay local motor limit. Không tìm thấy lỗi P0/P1 hoặc lỗi contact/IK chắc chắn mới trong phạm vi đọc. Agent chính vẫn cần hoàn tất capture/inspection trước khi chốt plan; coverage actuator đã bổ sung như phần rà soát lại ở trên.
