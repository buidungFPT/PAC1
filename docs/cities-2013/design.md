# Campaign Pacific Rim (2013): thành phố và Operation Pitfall

Trạng thái: phương án để duyệt trước khi triển khai. Ngày: 2026-12-07.

## Yêu cầu đã xác nhận

User chỉ chọn phim Pacific Rim (2013), yêu cầu tái hiện thành phố thành map và màn chơi khác nhau, đặc biệt nhiệm vụ cuối dưới biển. Nguồn phim user đưa: https://motchillv.beer/phim/sieu-dai-chien/tap-full . Giữ UE 5.4.4 và hướng Android của PACI1; kiểm chứng trên Linux trước.

Chất lượng yêu cầu là nhận ra cảnh phim qua bố cục, kiến trúc, ánh sáng, thời tiết, tỉ lệ và vật thể đặc trưng. Một map khối hộp gắn tên thành phố chỉ là blockout, không phải thành phẩm. Không cam kết khôi phục chính xác phần ngoài khung hình hoặc assets sản xuất phim khi không có dữ liệu.

## Đối chiếu nguồn

`research.md` trong cùng thư mục ghi bằng chứng và mức chắc chắn từng địa danh. Công cụ web không mở được link user cung cấp; chưa xem được bản phim này hoặc lập shot list theo timestamp. Không gọi danh sách dưới đây là kiểm kê đầy đủ bản phim. Vẫn có thể lập thiết kế từ nguồn sản xuất và clip công khai, nhưng từng map phải có ảnh tham chiếu đã xem trước khi được ghi nhận đạt chất lượng hình ảnh.

- Thành phố xác nhận qua nguồn: Hong Kong, Tokyo, San Francisco, Sydney. Manila có cảnh trong trailer và tư liệu prologue; cần đối chiếu bản phim cuối.
- Anchorage là nhiệm vụ biển/bờ Alaska, không tự bịa thành một trận đánh trong trung tâm thành phố.
- Cabo chỉ được xác nhận trong lời thoại ở lần khảo sát này; Vladivostok được đạo diễn nhắc trước phát hành. Chưa thêm hai địa điểm này vào danh sách map bắt buộc khi chưa tìm được cảnh tương ứng.
- Dùng footage quay tại LA, Washington DC hoặc Thailand không chứng minh phim có màn chơi tại các nơi đó.

## Cấu trúc đề xuất

Mỗi map có chọn màn, mục tiêu theo giai đoạn, checkpoint, thất bại/thử lại và trạng thái hoàn thành. Không tự mở khóa bằng thời gian đã trôi hoặc coi việc vào map là thắng. Chế độ chọn màn cho phép mở trực tiếp màn dưới biển để duyệt mà không phải chơi lại toàn bộ campaign. Lưu checkpoint và màn hoàn thành cục bộ; restart phải khôi phục mục tiêu, tác nhân nhiệm vụ và trạng thái chiến đấu tương ứng.

Các cảnh mở đầu/hồi tưởng được nhóm riêng trong menu để không làm sai trình tự cốt truyện. Phần gameplay mở rộng từ cảnh ngắn phải ghi rõ là chuyển thể, không được trình bày như nhiệm vụ có thật trong phim. Tên map dưới đây là dự kiến trong `/Game/Campaign2013/Maps/`.

| Map | Cảnh và đặc trưng | Màn chơi đề xuất |
| --- | --- | --- |
| `SanFrancisco` | Vịnh, Golden Gate và tàn phá K-Day | Đoạn mở đầu có thể trải nghiệm từ mặt đất; không cho điều khiển Jaeger thời điểm chưa có Jaeger. Dẫn đường sơ tán là gameplay chuyển thể, cần duyệt cùng thiết kế này. |
| `Manila` | Đô thị bị tấn công trong prologue | Đoạn ngắn quan sát/sơ tán theo cảnh tham chiếu; không tự gán Jaeger hoặc trận đánh không có trong phim. Chỉ dựng khi có hình ảnh đủ xác định layout. |
| `TokyoMemory` | Phố đổ nát trong hồi tưởng Mako | Trải nghiệm góc nhìn thấp, di chuyển qua phố đến điểm cứu hộ; Onibaba/Coyote Tango là sự kiện theo kịch bản. Không dùng Tokyo của Uprising. |
| `AnchorageCoast` | Biển đêm, tàu cá, bờ Alaska | Gipsy tiếp cận tàu, chống Knifehead, chuỗi hư hại và trở về bờ; không phải điều kiện thắng tiêu diệt Knifehead vô điều kiện. |
| `SydneyWall` | Cảng, Opera House, tường chống Kaiju | Đoạn phòng thủ/chặn Mutavore bằng Striker Eureka. Tuyến đường và chiến đấu bổ sung là gameplay chuyển thể. |
| `HongKongHarbour` | Cảng, nước nông, skyline đêm mưa | Tuyến tiếp cận chiến trường, Leatherback/EMP và khôi phục khả năng tác chiến; kịch bản đồng đội theo phim. |
| `HongKongCity` | Phố cao tầng, neon, cảng nối phố, khu đổ nát | Trận Otachi, hành lang chuyển cảnh và các sự kiện đặc trưng theo reference. Bone Slums/chợ là sublevel trải nghiệm theo người, không ép Jaeger đi qua hẻm nhỏ. Cảnh trên không cần chuỗi kịch bản riêng, không biến thành đi bộ trên phố. |
| `BreachSeabed` | Đáy biển tối, địa hình rãnh sâu, khe nứt phát sáng | Operation Pitfall, màn ưu tiên đặc biệt, chi tiết bên dưới. |
| `Anteverse` | Bên kia cổng, khác môi trường đáy biển | Đoạn kết của màn cuối: quá tải lõi, thoát hiểm và đóng Breach; không kết thúc bằng bắn cổng từ bên ngoài. |

`Manila` và các đoạn K-Day/hồi tưởng không cần cơ chế combat đầy đủ như màn Jaeger. Builder chọn cách cắt cảnh và độ dài dựa trên footage thực sự, không tự biến thành phố được nhắc tên thành map mới. Các địa điểm phát hiện thêm khi rà phim được bổ sung vào shot list trước khi quyết định phạm vi map.

## Màn cuối: Operation Pitfall

Đây là một nhiệm vụ liên tục qua hai map, có các giai đoạn rõ ràng:

1. **Hạ xuống và tiếp cận:** Gipsy Danger đi cùng Striker Eureka tới vùng Breach. Nền đá, khe sâu, vật chất lơ lửng, tầm nhìn giới hạn và ánh sáng cổng tạo cảm giác biển sâu. Chuyển động chính là bước trên đáy biển; đoạn rơi/lặn được dẫn kịch bản, không tự thêm hệ bơi tự do sáu hướng.
2. **Vượt phòng tuyến:** Raiju và Scunner chặn đường. Tiến trình dựa vào giao chiến/sự kiện nhiệm vụ, không chỉ đi qua waypoint. Cơ chế đòn cận chiến và hư hại phục vụ nhiệm vụ phải được giới hạn trong hệ campaign; không thay toàn bộ combat prototype hoặc KaijuDuel.
3. **Slattern xuất hiện:** Category V tham gia, Striker bị giữ chân; cập nhật mục tiêu và cảnh báo để người chơi hiểu phải tiếp tục tới Breach.
4. **Striker hy sinh:** Tái hiện sự kiện nổ và sóng xung kích có giới hạn vùng ảnh hưởng theo kịch bản. Sự kiện này phá hủy Scunner; Slattern còn sống. Không coi đây là chiến thắng cuối.
5. **Mở đường qua cổng:** Gipsy kết liễu Slattern, dùng cơ thể Kaiju để vượt nhận diện sinh học của Breach. Cổng không mở chỉ vì người chơi chạm vào trigger. Hư hại nguồn khí của Mako và thoát hiểm là sự kiện theo giai đoạn; không thêm oxygen timer toàn màn chưa có căn cứ.
6. **Anteverse và thoát hiểm:** Giữ trạng thái nhiệm vụ khi chuyển map, tống Mako ra, kích hoạt quá tải lõi, thoát hiểm của Raleigh; chỉ xác nhận hoàn thành sau sự kiện phá hủy liên kết. Nếu thất bại/thử lại, không bỏ qua các điều kiện tiên quyết.

Các bước dựa trên đối chiếu cốt truyện tại https://www.imdb.com/title/tt1663662/plotsummary/ và https://pacificrim.fandom.com/wiki/Operation_Pitfall . Clip tham chiếu cần xem: https://www.youtube.com/watch?v=R5a3sZiNuu4 . Chưa xác nhận hình ảnh từng bước từ link user gửi.

## Tích hợp kỹ thuật và ranh giới

- Tạo GameMode/state/HUD/controller campaign riêng. `APacificGameMode::BeginPlay()` hiện sinh sân tập bằng code nên không dùng trực tiếp cho campaign. Giữ nguyên MechArena và các script tạo sân tập.
- Tái sử dụng robot có sẵn qua `UJaegerVisualComponent`, không sửa model/rig đang được triển khai ở task khác. Model/animation Kaiju, cảnh dân thường và nội/ngoại thất chưa được kiểm kê đủ; không coi đã có asset.
- Map/cấu hình nhiệm vụ cùng namespace `/Game/Campaign2013/`; chỉ thêm map cook khi đã tạo và kiểm tra được. Chưa đổi map khởi động mặc định.
- Tỉ lệ môi trường phải khớp tỉ lệ Jaeger thực tế trong project. Pawn hiện có capsule cao khoảng 5.6 m và camera prototype; cần quyết định tỉ lệ campaign thống nhất trước blockout, không phóng to toàn bộ pawn tùy tiện làm vỡ movement/collision/aim.
- Dưới biển: fog/màu ánh sáng, vật chất trôi, âm thanh và địa hình phục vụ reference. Ưu tiên mesh/material và hiệu ứng giới hạn phù hợp mobile; không mặc định dùng Lumen/volumetric fog hạng nặng. Chỉ chốt ngân sách sau đo; chưa có thiết bị Android để xác nhận FPS.
- Không mua asset, không tải bằng cookie/token, không sửa KaijuDuel hoặc lỗi ngoài phạm vi. Nếu build thực tế bị chặn bởi module khác, ghi lỗi và kiểm tra phần được phép; không tự mở rộng phạm vi sửa.

## Thứ tự dựng và nghiệm thu

Ưu tiên một lát cắt Breach có mục tiêu/chuyển giai đoạn chơi được và một khu Hong Kong đủ hình ảnh để kiểm tra chất lượng. Sau đó hoàn thiện màn cuối, mở rộng các map khác theo shot list. Đây là đề xuất của agent; user chưa duyệt thứ tự và các phần gameplay chuyển thể.

1. Mỗi map có reference đã xem, timestamp/shot ID nếu truy cập được phim, camera đối chiếu và ghi rõ phần suy dựng.
2. Blockout kiểm chứng đường đi, tỉ lệ, collision và camera; không gọi là chất lượng cuối.
3. Art pass phải có silhouette/công trình/vật liệu đặc trưng, ánh sáng/thời tiết theo cảnh và screenshot cùng góc. Không lấy screenshot sân tập làm bằng chứng map mới.
4. Kiểm tra logic mission có giá trị: điều kiện chuyển giai đoạn, thứ tự cổng sinh học, checkpoint/thử lại, chuyển Breach sang Anteverse, thắng/thua và trạng thái kết thúc. Kiểm tra bằng test logic và playtest thực tế.
5. Build đúng `PACI1.uproject`, mở/lưu các `.umap`, playtest điều khiển PC/cảm ứng hiện có, rồi đo môi trường đích khi có thiết bị. Ghi riêng compile, runtime và fidelity, không suy diễn chúng thay nhau.

## Trạng thái bàn giao

Hiện chỉ có khảo sát và phương án thiết kế; chưa tạo map hoặc mission code. Bước tiếp theo sau duyệt là kế hoạch triển khai với danh sách file/asset và kiểm tra tương ứng. Không commit/push.

## Kết quả rà và lựa chọn của agent

`builder-review.md` đã rà phạm vi, nguồn lực asset và nghiệm thu Android. Agent chọn tự làm asset hoặc dùng nguồn miễn phí phù hợp, không mua; kiểm kê phần thiếu và duyệt chất lượng qua lát cắt Breach/Hong Kong trước khi mở rộng, không hứa đạt chất lượng phim bằng assets hiện có. Chưa có deadline hay ngân sách thời gian do user đưa; không tự ước lượng hoàn tất toàn campaign trong một lượt. Android chỉ là đích triển khai, chưa nghiệm thu hiệu năng khi chưa có thiết bị/mức FPS cụ thể; thiếu thông tin này không chặn phát triển Linux.

Điểm cần user duyệt trong phương án này là toàn bộ cấu trúc màn, đặc biệt các đoạn sơ tán/góc nhìn người được đề xuất để chuyển cảnh phim ngắn thành gameplay. Những đoạn đó chưa được user yêu cầu cụ thể. Dựng cảnh và thiết kế gameplay là hai phần khác nhau; không tự tăng phạm vi hệ pawn/AI dân thường khi chưa duyệt phương án.
