# Rà thiết kế từ góc nhìn builder

Đã đọc `review-context.md` và `design.md`; chưa đọc source, xem phim hoặc xác minh web. Thiết kế đã phân biệt đúng blockout/thành phẩm, campaign/prototype và chuỗi điều kiện Breach. Còn ba quyết định ảnh hưởng lớn đến kế hoạch:

1. **Phạm vi trải nghiệm được duyệt:** User có đồng ý các đoạn điều khiển người/sơ tán và gameplay chuyển thể tại K-Day, Tokyo, Sydney, hay muốn ưu tiên các trận Jaeger? Thiết kế đã ghi cần duyệt nhưng chưa có câu trả lời. Quyết định này đổi số pawn, animation, AI dân thường và lượng nội dung; cần chốt trước khi đưa toàn bộ chín map vào cam kết triển khai. Các địa điểm chưa có cảnh xác minh nên giữ điều kiện như thiết kế hiện tại.
2. **Mức đầu tư asset cho chất lượng cuối:** Khi asset hiện có không đủ, có chấp nhận tạo mới/tìm asset miễn phí, và thời lượng/phạm vi dành cho việc đó là bao nhiêu? Thiết kế yêu cầu nhận ra kiến trúc, Kaiju và các sự kiện phim nhưng chưa có nguồn lực tương ứng, trong khi cấm mua asset. Nếu chưa có ràng buộc thời gian, đề nghị dùng lát cắt Breach + Hong Kong để duyệt chuẩn hình ảnh trước khi ước lượng campaign đầy đủ. Không cần hỏi user chọn từng mesh/material.
3. **Thiết bị Android nghiệm thu:** Có mẫu máy hoặc mức cấu hình tối thiểu và FPS mục tiêu nào không? Điều này ảnh hưởng trực tiếp ngân sách hình học, texture, số tác nhân và hiệu ứng của các map. Nếu chưa có thiết bị, kế hoạch cần ghi rõ Android là đích chưa nghiệm thu; chỉ cam kết kiểm tra Linux hiện có, không ghi đạt mobile từ kết quả Linux.

## Điểm cần đóng trong kế hoạch, builder tự quyết

- Chốt hệ tỉ lệ campaign và kiểm thử movement/camera trước blockout; không cần đưa lựa chọn đơn vị/tỉ lệ kỹ thuật thành câu hỏi user.
- Lập bảng asset còn thiếu và mốc reference đã xem trước art pass. Link phim chưa truy cập được là giới hạn bằng chứng, không được biến thành khẳng định đã đối chiếu đầy đủ.
- Chia checkpoint rõ giữa Breach/Anteverse, gồm việc hồi phục trạng thái hư hại, Kaiju, Mako và điều kiện sinh học; thiết kế đã nêu tiêu chí kiểm tra đủ để builder cụ thể hóa.
- Breach chỉ hoàn thành khi phá hủy liên kết; test cần có đường thất bại/thử lại sau chuyển map và đường thử vào cổng khi chưa đủ điều kiện.

## Bàn giao

- File sửa: chỉ `/home/hiepcao/pacific rim/PACI1/docs/cities-2013/builder-review.md`.
- Kiểm tra: rà thiết kế tĩnh về phạm vi, asset, tỉ lệ, nguồn hình ảnh và điều kiện nghiệm thu màn cuối; không chạy build/test vì không thay code.
- Còn lại: xác nhận ba quyết định trên hoặc ghi giả định có giới hạn vào kế hoạch; thu thập reference trước nghiệm thu hình ảnh.
