# Sửa chân khụy khi đứng — 2026-12-07

Phạm vi: PACI1, chiều cao hông và IK chân trong `Source/PACI1/JaegerVisualComponent.cpp`; regression trong `Source/PACI1/Tests/JaegerTests.cpp`. Không sửa Kaiju, asset, HUD hoặc mass/force. Không commit/push.

## Nguyên nhân và sửa

Chiều cao hông lấy theo bind pose nhập sẵn, chỉ cho phép hạ thêm. Vì vậy giảm crouch xuống vài cm vẫn không duỗi được chân đã gập từ rig nguồn. Góc gối trước sửa: Gipsy 17.26°, Striker/Cherno 19.34°, Crimson 90.81°, Coyote 19.76°, Tacit 23.99–24.67°, Romeo 38.03°, Horizon 37.80° (0° = duỗi thẳng).

Tính chiều cao hông từ chiều dài hai đoạn chân và vị trí chân trụ, cho phép nâng hông khỏi bind pose. Chân trụ dùng 99.8% tầm với khi đứng/đi: còn khoảng nhỏ để IK tránh khóa khớp. Chân đang nhấc không ép cả thân hạ xuống. Giữ nguyên chiều dài segment và điểm đặt bàn chân trong world space.

Bản trong workspace đồng thời nhận cập nhật dáng chạy riêng trong cùng component; giữ nguyên các thay đổi đó. Lúc chạy nhanh dùng tầm với 97.5% theo RunWeight của phần chạy. Đợt này không nhận các thay đổi chạy/tay làm kết quả tự triển khai. Đã kiểm tra bản tích hợp sau cùng, không hoàn tác công việc khác.

## Kiểm chứng

Thư mục bằng chứng tuyệt đối: `/home/hiepcao/pacific rim/PACI1/Saved/Verification/UprightStance/`.

- `red-tests.log`: regression mới thất bại đủ 16 gối đứng; có thêm 16 assertion dáng chạy chưa khớp source tại thời điểm baseline.
- `final-build.log`: bốn native controls/motion/dynamics/attack đạt, Unreal compile/link đạt.
- `final-tests.log`: `PACI1.Jaegers.ImportedRigsAndSelection` Success, không còn assertion failure, bao gồm cả kiểm tra chạy của workspace sau tích hợp. Unreal TestExit forced-exit có thể trả 1; kết luận dựa marker Success và Queue Empty.
- 16 gối đứng của tám model: 7.25–9.58°; gối chân trụ trong chuỗi đi/dừng/lùi/quay: 7.25–7.62°. Đạt ngưỡng regression <12°.
- Kiểm tra tiếp xúc chân, chiều dài đùi/cẳng chân, nhảy vị trí chân, hitch và airborne có sẵn tiếp tục đạt. Sửa phép kiểm tra chuyển động gối để đo trong bước, cho phép gối quay lại đúng tư thế đứng ban đầu sau khi dừng.
- `summary.json`: số đo và SHA256 source/binary đã kiểm chứng.

Clip mới: `/home/hiepcao/pacific rim/PACI1/Saved/Verification/UprightStance/Clips/`. Ghi bằng viewport engine với input intent development qua movement thật; camera ngoài thân, simulation 24Hz, video 12fps, tắt âm thanh. Không suy từ số góc gối rằng đã khớp tuyệt đối phim. Chưa kiểm tra Android/địa hình dốc.

Đóng/mở lại game hoặc editor đang nạp module cũ để thấy binary mới; không tự đóng editor của user.

Đã hoàn tất hai clip Gipsy/Crimson: mỗi clip 960×720, 336 frame, 28 giây, 12fps; `clip-validation.json` xác nhận FFprobe. Đã xem frame đứng và frame bước Gipsy, frame đứng Crimson; không tuyên bố đã xem toàn bộ video theo thời gian thực. Telemetry tốc độ đỉnh lần lượt 100 và 104.4466cm/s.

Lưu ý snapshot: source vẫn khớp SHA256 sau test; binary được một phiên khác build lại sau lần lấy snapshot. SHA256 binary trong `summary.json` mô tả đúng bản đã chạy test tại thời điểm đó, không khẳng định binary không thể thay đổi về sau.
