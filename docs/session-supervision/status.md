# Điều phối mở bản xem

Yêu cầu user ngày 2026-12-07: giám sát các phiên đang làm; chỉ mở kết quả khi công việc hoàn tất, không bật ứng dụng liên tục.

- Ưu tiên build/test headless, log và ảnh render ra file trong quá trình làm.
- Chỉ mở một bản xem cuối khi các phần liên quan đã hoàn tất kiểm chứng.
- Không tự đóng cửa sổ người dùng hoặc dừng tiến trình phiên khác.
- Không commit/push.

## Trạng thái quan sát

- KaijuDuel: đã hoàn tất build và automation test; chưa kiểm chứng Android.
- Rà giao diện: đã có báo cáo, phần xác nhận hình ảnh mới còn vướng import skeleton ở thời điểm báo cáo.
- Campaign thành phố: đang triển khai, chưa có kết quả hoàn tất.
- Tích hợp model/rig: đang triển khai, chưa có kết quả hoàn tất.
- Mobile mech/showcase: đang triển khai và chạy automation ở thời điểm kiểm tra.

## Giới hạn điều phối

Đã thử gửi yêu cầu tới 4 phiên liên quan bằng công cụ send_message_to_thread. Cả 4 bị từ chối: “already has an active writer”. Vì vậy chưa xác nhận các phiên đó đã nhận yêu cầu; không được khẳng định đã áp dụng trên toàn bộ phiên.
