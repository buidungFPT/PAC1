# Chạy cơ khí Jaeger

User chấp nhận đi chậm và yêu cầu thêm chạy, bỏ kiểu chạy ngang/độc lập phần thân như tham chiếu War Robots. Đợt này giữ tham số đi chậm; thêm motor, điều khiển và tư thế chạy toàn thân cho8robot. Code không có animation phim gốc; thông số dưới đây là hiệu chỉnh phong cách, không phải số đo/canon phim.

## Điều khiển và hành vi

- PC: WASD, giữ Shift trái/phải để chạy. Cảm ứng: chạm RUN tại26% chiều rộng/55% chiều cao để bật/tắt; nhấc ngón joystick hoặc mất focus sẽ hủy chạy. Ngón RUN giữ vai riêng trong lúc chạm, không lấy vai ngắm/bắn/joystick.
- Motor chạy có ceiling2.2× đi bộ, lực kéo2.4× với cùng giới hạn bám và khối lượng. Nhả RUN trong khi còn giữ di chuyển sẽ phanh hữu hạn về đi bộ; nhả di chuyển sẽ dừng. Không đổi vận tốc tức thì hoặc bỏ phản ứng va chạm.
- Khi chạy hoặc còn đà trên1.05× tốc độ đi, lực tiến theo hướng thân; hướng joystick đặt hướng cua. Đổi hướng gắt (dot hướng thân/hướng yêu cầu<.2) sẽ ngắt lực tiến để phanh và xoay trước khi chạy tiếp. Đi bộ vẫn theo camera như trước. Mô-men/tốc độ quay giảm khi còn chạy nhanh.
- Pose theo tốc độ thực: bắt đầu blend trên1.05× tốc độ đi, đạt đầy đủ từ1.8×; không chạy tại chỗ chỉ vì giữ Shift trước vật cản. Khi chậm lại, pose chạy chuyển về đi bộ. Phần ngắm yaw thu từ60 xuống20độ khi chạy.
- Chạy có thân ngả trước11độ, hông/ngực xoay bù theo vị trí hai chân, tay co khoảng90độ và đánh nhịp, chân nâng25cm(Cherno)/32cm(model khác), cửa sổ hai chân chống ngắn. Các đoạn chi là khối cứng; tay không tự đung đưa theo đồng hồ riêng. Tấn công ưu tiên tư thế vũ khí khi chạy.
- Đây là chạy cơ khí có chân chống liên tục; chưa có pha bay hai chân hoặc mô phỏng piston/toàn bộ rigid-body. Tiếp tục dùng bộ ràng buộc chân/IK để giữ sole và chiều dài chi, không phải phát nhanh lại dáng đi.

## Phạm vi

Thay ControlModel/Controller/HUD để thêm RUN, Character nối request và hướng chạy, Dynamics/Movement để tăng đà/phanh, Visual để thêm run pose, regression/capture tương ứng. Không sửa Kaiju, asset, vũ khí, map hoặc mode. Phiên khác đồng thời thêm tư thế đứng thẳng từ chân trụ trong Visual và UPRIGHT_IDLE trong test; đã bảo toàn và giữ kiểm tra của nó, không hoàn tác. Các thông số đi bộ của bản coordinated-locomotion được giữ; hỗ trợ chân thẳng là thay đổi của phiên riêng.

## Kiểm chứng đã chạy

- Build UE thành công, bốn native suite đạt (controls/motion/dynamics/attack): `Saved/Verification/JaegerRunning/build.log`.
- 6/6 automation explicitly Success, không có assertion error: Campaign2013.RuntimeProgression, Jaegers.ImportedRigsAndSelection, Jaegers.RunningSteering, KaijuDuel.MatchLifecycle, Mech.TargetLifecycleAndCover, Visuals.GipsyFXAndKaijuAssets. `tests.log`. Process exit1 do `-TestExit=Automation Test Queue Empty` yêu cầu thoát; kết quả từng test mới là bằng chứng suite đạt.
- Regression RED: code trước chạy chỉ có lean0/lift10cm; mới8/8 lean11độ, lift25/32cm. Chân trụ sai số dưới2cm, chiều dài đoạn chân sai số dưới.01đơn vị source, delta chân lớn nhất17.05cm/frame ở60Hz (<20cm giới hạn run). Native đi bộ/IK/hitch250ms/rời đất/UPRIGHT_IDLE tiếp tục đạt.
- Test chạy gồm tăng tốc, cua12độ/s, tấn công, phanh/dừng. Elbow bend thấp nhất89.87–91.73độ, arm sweep23.35–41.29độ; RunWeight và độ trôi tay sau dừng về0 ở độ chính xác log. Melee có impact, Gipsy chuyển fire blend1. Kiểm tra này không chứng minh toàn bộ sát thương lúc chạy cho mọi robot, riêng Coyote chưa thêm assertion hit/damage dương khi chạy.
- Runtime steering regression RED trước sửa rồi GREEN: giữ hướng đi bộ theo camera, lực chạy theo thân, phanh khi đảo hướng, an toàn khi nhả Shift còn đà, không nhấp lực tiến trong lúc pivot, trở lại đi bộ khi hết đà. Test gọi Tick/quan sát motor command với velocity được cấp; không thay cho test đảo chiều vật lý nhiều giây trên địa hình.
- Native tests all8: đạt ceiling2.2×, tiến tới>2.19× đi bộ, giữ quán tính khi đổi state/model, phanh về walk, dừng, impulse ngoài, traction và độ ổn định5ms/100ms.
- Review độc lập2lượt: `review.md`; finding coverage và cache capture đã xử lý. Cache resume kiểm mode và module mtime/size. Python capture compile đạt.

## Clip và chạy lại

```bash
bash '/home/hiepcao/pacific rim/PACI1/Scripts/play.sh'
# Giữ Shift khi di chuyển. Cần mở lại phiên game/editor cũ để nạp module mới.
python3 '/home/hiepcao/pacific rim/PACI1/Scripts/capture_heavy_locomotion.py' --running --output '/home/hiepcao/pacific rim/PACI1/Saved/Verification/JaegerRunning/Final'
```

Clip28s:0–2đứng,2–5đi,5–13tăng đà/chạy,13–17cua khi chạy,17–21phanh về đi,21–25dừng,25–28chạy lại. Simulation24Hz, lưu12fps960×720, tắt tiếng; intent được cấp qua harness development, solver movement thật vẫn chạy. Đây là clip hình ảnh, không phải đo FPS máy thật hoặc xác nhận input OS/cảm ứng.

Tình trạng render: Gipsy final đã quay và xem chuỗi hình liên tục; các model còn lại đang quay, sẽ cập nhật sau khi hoàn tất. Bản chạy đầu tay co quá cao được giữ ở `Saved/Verification/JaegerRunning/FirstRun`, không phải clip cuối.

## Giới hạn

Chưa kiểm chứng Android/cảm ứng thật, địa hình dốc phức tạp, hiệu năng hoặc âm thanh trong clip. Không tái tạo chính xác mọi animation/chi tiết cơ khí trong phim. Rig gần đúng Striker/Cherno và các mesh phụ của gói nguồn vẫn có giới hạn đã nêu ở docs/jaeger-2013. Không commit/push.
