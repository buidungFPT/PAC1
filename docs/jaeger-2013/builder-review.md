# Builder review — Jaeger 2013

Chỉ đọc context.md, design.md, sources.json; không sửa source/product, không kiểm chứng asset thực tế.

Kết luận: đủ rõ để lập kế hoạch kiểm tra asset và prototype Gipsy; chưa đủ dữ liệu để chốt kế hoạch hoàn thành cả tám robot. Không có file tải về, rig chưa xác minh và cả tám listing đều có animation_count=0. Đây là điều kiện đầu vào chưa có, không phải bằng chứng model thiếu skeleton hoặc chắc chắn cần dựng lại.

## Quyết định còn thiếu, theo mức ảnh hưởng

1. **Cần chốt trước phần bắn:** “giữ bắn hiện tại” nghĩa là cả tám robot dùng cơ chế bắn hiện có với điểm phát phù hợp, hay từng robot phải có vũ khí và hoạt ảnh kích hoạt đúng phim? Phương án thứ hai làm tăng đáng kể scope gameplay, rig và animation; một số robot không có cùng cấu hình vũ khí. Đề xuất ghi rõ dùng gameplay bắn hiện có cho đợt này; chỉ tư thế ngắm và điểm phát được cấu hình theo robot. Nếu user đã giao rõ giữ gameplay thì ghi đây là giả định, không hỏi lại.
2. **Chỉ chốt sau kiểm tra file:** nếu asset không tách đủ chi tiết/thiếu rig, có thực hiện dựng bổ sung, rig và tự làm animation đến mức nào trước khi phải đổi nguồn hoặc giảm tiêu chí? Tài liệu đã yêu cầu báo lại, nên không cần hỏi giả định ngay bây giờ; đưa checkpoint báo phần thiếu và khối lượng thực tế trước khi mở rộng đáng kể công việc. Không coi import mesh là đáp ứng chuyển động.

## Không cần hỏi thêm

Danh sách tám robot, Gipsy làm trước, Android sau Linux, không mua asset, không thêm cận chiến và nghiệm thu clip đã rõ. Builder có thể tự chọn cấu trúc UE, cách IK/animation, UI chọn robot, tỉ lệ và ngân sách render dựa trên file/đo đạc; không cần khóa các lựa chọn đó với user lúc này. Clip đối chiếu và nhận xét của user giải quyết mức độ “giống phim”; chưa đủ bằng chứng để cam kết giống tuyệt đối.
