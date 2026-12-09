# Khảo sát bối cảnh thành phố — Pacific Rim (2013)

Ngày: 2026-12-07. User xác nhận chỉ phim 2013; muốn tìm toàn bộ cảnh thành phố và dựng map giống cảnh phim trong PACI1 (UE 5.4.4).

## Mức xác minh

Đây là danh sách khảo sát, chưa phải shot list đầy đủ hoặc bản thiết kế đã duyệt. Chưa có bản phim trong project để kiểm tra từng cảnh, timestamp, góc máy, bố cục và trạng thái công trình. Không suy ra toàn bộ địa điểm trong wiki franchise đều xuất hiện trong phim. Không dùng địa điểm quay làm tên thành phố trong truyện.

| Bối cảnh | Bằng chứng hiện có | Phần cần đối chiếu trước khi dựng |
| --- | --- | --- |
| Hong Kong: cảng/vịnh và phố chiến đấu | Phỏng vấn VFX fxguide mô tả riêng docks và mid-town, phố được nới rộng trong bản dựng phim | Shot ranh giới giữa khu cảng và phố, cao độ, skyline, biển hiệu, nước/mưa, ánh sáng và mức hư hại |
| Hong Kong: Bone Slums, chợ/khu Hannibal Chau | Cảnh clip công khai Bone Slums; cần đối chiếu phim cho quan hệ không gian giữa các khu | Bộ xương Kaiju, kiến trúc chồng tầng, lối đi, nội/ngoại cảnh; không tự ghép thành bản đồ địa lý chính xác |
| Tokyo: hồi tưởng Mako | Đạo diễn xác nhận cảnh từ góc nhìn người trên phố, tránh landmark toàn cảnh | Tuyến phố, đổ nát, góc nhìn thấp, màu sắc và ánh sáng theo khung hình |
| San Francisco | Đạo diễn xác nhận Golden Gate; lời thoại mở đầu gọi tên thành phố | Cầu, bờ vịnh, cảnh tàn phá trong montage; giới hạn khu vực nhìn thấy |
| Sydney | Đạo diễn xác nhận Opera House/cảng; fxguide xác nhận thành phố bị tấn công | Thành phố/cảng và tường chống Kaiju theo cảnh cụ thể; phân biệt với cảnh công trường Alaska |
| Manila | Lời thoại mở đầu gọi tên; Mirada xác nhận dùng footage Manila trong prologue | Khung hình nào gắn được với địa danh, đặc điểm đường phố; lời thoại không đủ để khôi phục layout |
| Cabo | Lời thoại mở đầu nhắc đợt tấn công thứ ba | Chưa xác nhận có cảnh đô thị riêng nhận diện được; chưa tự chốt map Cabo San Lucas |
| Alaska / ngoài khơi Anchorage | Lời thoại và phỏng vấn đạo diễn xác nhận bối cảnh Alaska | Phân biệt biển chiến đấu, bãi biển và công trường tường với cảnh đô thị Anchorage; chưa mặc định thành một map thành phố |
| Vladivostok | Đạo diễn nhắc một đoạn ngắn trong phỏng vấn trước phát hành | Chưa xác nhận cảnh còn trong bản phát hành; không tự chốt map |
| Cảnh đô thị chưa định danh trong montage | Mirada mô tả dùng footage từ nhiều nơi, gồm Thailand, Washington DC và LA | Nơi thu footage không đồng nghĩa với địa điểm trong truyện; cần xem và ghi nhận từng cảnh |

## Nguồn

- https://www.fxguide.com/fxfeatured/monster-mayhem-pacific-rim/ — phỏng vấn đội VFX, cảng/phố Hong Kong và montage Mirada.
- https://www.slashfilm.com/526759/interview-guillermo-del-toro-pacific-rim/ — phỏng vấn đạo diễn trước phát hành; dùng như bằng chứng ý đồ, không thay thế bản phim cuối.
- https://www.springfieldspringfield.co.uk/movie_script.php?movie=pacific-rim — bản chép lời thoại, xác nhận địa danh được nhắc; không chứng minh hình ảnh xuất hiện.
- https://www.gmanetwork.com/news/cbb/content/309508/manila-scenes-in-pacific-rim-main-trailer/story/ — thông tin cảnh Manila trong trailer, chưa chứng minh toàn bộ cảnh trong bản phim cuối.
- https://www.youtube.com/watch?v=MpytVkYk3PA — ứng viên clip tham chiếu Bone Slums; chưa phân tích từng frame.
- https://www.youtube.com/watch?v=zwU7io8Q7xo — ILM Behind the Magic; ứng viên tham chiếu hình ảnh, chưa phân tích từng frame.

## Khảo sát project và giới hạn

- Project đúng: `/home/hiepcao/pacific rim/PACI1/PACI1.uproject`. Thư mục hiện tại không có Git repository, không có nhánh/worktree để kiểm tra.
- `Scripts/create_content.py` tạo MechArena và material đơn giản; không có pipeline dựng thành phố phim trong file này.
- `Source/PACI1/PacificArena.cpp`, `APacificGameMode::BeginPlay()` tự sinh nền, tường, vật cản và mục tiêu khi chạy. Dùng trực tiếp GameMode này cho map thành phố sẽ sinh thêm sân tập; cần giải quyết trong thiết kế tích hợp.
- Giữ phạm vi map, không sửa robot, input, combat hoặc KaijuDuel. Không đổi map mặc định hoặc ghi đè MechArena khi chưa cần thiết.
- README báo blocker build tại KaijuDuel; đây là thông tin tài liệu, chưa chạy build để tái xác nhận trong task này.
- Chưa tạo `.umap`, chưa dựng geometry và chưa kiểm chứng hình ảnh trong Unreal. Không coi khối hộp có gắn tên thành phố là đạt yêu cầu giống phim.

## Bước tiếp theo

1. Có bản phim tham chiếu: ghi shot ID, timestamp của chính bản phim đó, địa danh, ảnh tham chiếu và mức chắc chắn; rà cả montage/hồi tưởng.
2. Chốt thiết kế map theo vùng thực sự thấy trong phim, tỉ lệ Jaeger, tuyến di chuyển, geometry/material cần làm và ngân sách hiển thị Android của project. Hình dạng ngoài khung hình phải đánh dấu là suy dựng.
3. Dựng một khu Hong Kong để duyệt chất lượng so với ảnh cùng góc máy, rồi mở rộng các vùng/map còn lại. Dùng kiến trúc/vật liệu có đủ chi tiết; cần thêm tài nguyên khi reference yêu cầu.
4. Kiểm chứng map mở/lưu được trong UE 5.4.4, camera/collision, ánh sáng, so sánh screenshot cùng góc tham chiếu và đo hiệu năng trên môi trường đích; báo riêng phần chưa có thiết bị kiểm tra.
