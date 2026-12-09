# Jaeger Pacific Rim (2013): model và chuyển động

Trạng thái: thiết kế để duyệt, chưa tích hợp model. Ngày khảo sát: 2026-12-07.

## Yêu cầu đã xác nhận

User muốn thêm tất cả robot trong phim 2013, ưu tiên model miễn phí; khi di chuyển các chi tiết phải hoạt động giống phim. Phạm vi gồm Gipsy Danger, Striker Eureka, Cherno Alpha, Crimson Typhoon, Coyote Tango, Tacit Ronin, Romeo Blue, Horizon Brave. Không thêm robot Uprising hoặc truyện/game ngoại truyện.

Game hiện có chạy UE 5.4.4, mục tiêu Android ngang, kiểm chứng Linux trước. Giữ điều khiển ba ngón, di chuyển tương đối camera, bắn và sân tập hiện tại. Không sửa KaijuDuel, không commit/push hay mua asset.

## Khảo sát và điều kiện đầu vào

`sources.json` lưu ID nguồn, tác giả, giấy phép người đăng công bố, số tam giác và animation từ API công khai Sketchfab. Đây là ứng viên, chưa phải asset đã tải hoặc kiểm tra trong Blender/Unreal. Nhãn CC Attribution là thông tin của người đăng, không chứng minh đây là asset sản xuất phim hay quyền của họ đối với thiết kế nhân vật. Một số mô tả cho biết nguồn từ game khác; cần giữ nguyên thông tin nguồn khi chọn bản cuối.

Endpoint tải chính thức yêu cầu xác thực. Không đọc cookie/token hoặc vượt đăng nhập. User tải gói bằng tài khoản riêng rồi đặt file tại `/home/hiepcao/pacific rim/PACI1/AssetSources/Jaegers2013/<TênRobot>/`, kèm texture và license/credit nếu có. Ưu tiên original FBX hoặc BLEND có skeleton; GLB có skin cũng cần kiểm tra importer/conversion. Không coi OBJ/STL một khối là model đã hoạt động được. Không dùng asset trả phí nếu chưa có ngân sách và quyền mua.

Không có bộ model/animation phim gốc đã được cung cấp. Không cam kết giống tuyệt đối từng chi tiết nếu nguồn không có geometry, khớp hoặc reference tương ứng. Cần đối chiếu hình ảnh/chuyển động thực tế; model đẹp hoặc có skeleton không đủ để đạt yêu cầu.

## Phương án đề xuất

Làm Gipsy Danger hoàn chỉnh trước để kiểm chứng đường nhập asset và chất lượng chuyển động, sau đó áp dụng cho bảy robot còn lại với rig riêng. Mỗi robot có mesh/material/texture, skeleton, tập chuyển động và cấu hình tỉ lệ riêng. Bổ sung chọn robot trong sân tập; chỉ hiển thị robot đã nhập thành công, không gắn tên phim lên khối placeholder rồi báo hoàn thành.

Với mỗi asset: kiểm tra file, orientation, đơn vị, UV/texture, skeleton, bind pose, pivot, các phần cứng và nguồn credit. Xác định phần cần tách hoặc rig lại. Import Skeletal Mesh cùng vật liệu; lập bản đồ khớp riêng, không giả định tám robot dùng chung skeleton. Crimson Typhoon phải giữ cấu trúc ba tay.

Chuyển động cần có idle, bắt đầu bước, đi tiến/lùi/ngang, đổi hướng, dừng và quay tại chỗ. Trọng lượng thể hiện qua gia tốc/phanh hiện có, chuyển trọng tâm hông, nhún thân có kiểm soát, chuyển động vai/tay và chân chống. Chân có gối/cổ chân riêng; chân trụ giữ tiếp xúc nền bằng foot IK trong giới hạn phù hợp, tránh trượt chân và xuyên nền. Thân trên ngắm độc lập trong giới hạn khớp; vượt giới hạn phải xoay thân/chân, tránh vặn xoắn vô hạn.

Piston chỉ co giãn giữa đúng hai đầu gắn; các vòng khớp, giáp trượt, bàn tay/ngón tay chỉ chuyển động khi mesh/rig thực sự hỗ trợ. Không kéo giãn giáp cứng bằng skin mềm. Các cơ cấu khác nhau phải được thiết lập theo từng robot, không dùng chung chuyển động tay chân theo hình sin. Đồng bộ tiếng bước với tiếp xúc chân và tiếng servo với vận tốc cơ cấu.

Phạm vi đợt này là ngoại hình và cơ cấu khi di chuyển/ngắm/bắn trong sân tập. Không tự thêm hệ đấu cận chiến, phá hủy robot hoặc toàn bộ chiêu thức phim. Muốn mở rộng sang các phần đó cần yêu cầu riêng.

Giả định đề xuất của người triển khai: giữ cơ chế sát thương/cadence bắn sân tập hiện tại, chỉ cấu hình tư thế và điểm phát theo robot; chưa tái hiện hệ vũ khí riêng của từng Jaeger. Đây chưa phải quyết định được user duyệt. Yêu cầu giống phim ở đợt này được áp dụng cho chuyển động và cơ cấu nhìn thấy khi di chuyển, không được dùng giả định này để tuyên bố vũ khí đã giống phim.

Android cần LOD, texture/material phù hợp, giảm chi phí rig ở xa. Builder chọn ngân sách cụ thể sau khi có file và đo frame time; không hứa mức FPS trên thiết bị chưa đo. Chỉ robot được chọn mới cần rig chạy đầy đủ trong sân tập.

## Tiêu chí hoàn thành

1. Tám robot có model thực tế và credit/source đi kèm, chọn và điều khiển được trong sân tập.
2. Khớp chân, gối, cổ chân, thân và tay hoạt động độc lập theo thiết kế; Crimson có ba tay; cơ cấu phụ được kiểm tra theo asset.
3. Đi/dừng/đổi hướng có chuyển trọng tâm, không có trượt chân hoặc xuyên giáp rõ ràng trong các clip kiểm chứng; không thay bằng rung/nhún nguyên khối.
4. Chuyển động được ghi hình theo từng robot để user đối chiếu với phim. Báo cụ thể chi tiết chưa đạt; chỉ được tuyên bố “như phim” khi user đã xem và chấp nhận kết quả so sánh.
5. Build Linux và test điều khiển/sân tập đạt; kiểm tra bắn, vị trí đầu nòng, camera, chân trên nền và đổi robot. Android/FPS/multitouch chỉ được xác nhận sau khi thử thiết bị.

## Trạng thái hiện tại và bước tiếp theo

Đã đọc `PacificCharacter.h/.cpp`: ngoại hình hiện tại là StaticMesh hình khối trong constructor; Tick xoay hai cụm chân và phần thân, chưa có SkeletalMesh/AnimInstance, foot IK hay cơ cấu piston riêng. Chưa sửa gameplay hoặc Content ở đợt này.

Bước tiếp theo: duyệt thiết kế này, nhận file tải hợp lệ, kiểm tra rig Gipsy và lập kế hoạch triển khai dựa trên asset thực tế. Nếu file không đủ chi tiết, báo phần cần dựng/rig lại trước khi tuyên bố có thể tái hiện nó.
