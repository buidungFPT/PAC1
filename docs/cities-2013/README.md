# Campaign Pacific Rim 2013 — bản dựng chơi thử

Đã triển khai 9 map riêng trong `/home/hiepcao/pacific rim/PACI1/Content/Campaign2013/Maps`. Đây là blockout có gameplay và landmark thủ tục, chưa phải bản tái hiện giống từng cảnh phim. Link phim chưa truy cập được để lập shot list; chưa xác nhận đã bao quát mọi cảnh đô thị.

## Mở màn dưới biển

```bash
bash '/home/hiepcao/pacific rim/PACI1/Scripts/play_campaign.sh' BreachSeabed
```

Chạy lệnh ở terminal trên máy có giao diện đồ họa/driver Unreal. Launcher dùng checkpoint gần nhất nếu thuộc map đã chọn. Để mở phần bên kia cổng sau khi đóng game:

```bash
bash '/home/hiepcao/pacific rim/PACI1/Scripts/play_campaign.sh' Anteverse
```

Đổi đối số map thành `SanFrancisco`, `Manila`, `TokyoMemory`, `AnchorageCoast`, `SydneyWall`, `HongKongHarbour` hoặc `HongKongCity` để mở các màn còn lại. MechArena vẫn là map mặc định của project.

## Điều khiển và nhiệm vụ

- WASD: di chuyển; chuột: ngắm; giữ chuột trái: bắn; F: đòn cận chiến có hồi chiêu.
- E: tương tác tại beacon khi mục tiêu yêu cầu; R: tải lại checkpoint. Nếu màn đã hoàn thành, R bắt đầu lại màn đó.
- PageUp/PageDown: chọn màn trước/sau. Chọn màn là bắt đầu mới; không cần mở khóa tuần tự.
- Cảm ứng: vòng trái để di chuyển, kéo bên phải để ngắm, vòng FIRE và MELEE để tấn công, thanh trên để đổi màn/thử lại/tương tác. Chưa kiểm tra trên thiết bị Android thật.
- San Francisco/Manila/Tokyo dùng góc nhìn người và ba chặng sơ tán. Bốn màn tiếp theo dùng Jaeger, giao chiến rồi tới điểm rút lui. Sydney dùng Striker Eureka.
- Breach: tới beacon tiếp cận → hạ Raiju → tới beacon cổng xác nhận Slattern → xác nhận Striker hy sinh → kết liễu Slattern bị thương → mang dấu sinh học/cơ thể Kaiju qua cổng. Scunner chỉ bị loại tại vụ nổ Striker.
- Anteverse: tới beacon thoát hiểm → E tống Mako ra → E kích hoạt lõi → E thoát hiểm Raleigh, đóng cổng và hoàn thành. Các thao tác này hiện được thể hiện bằng trạng thái, mục tiêu và hiệu ứng cơ bản, chưa có cutscene/animation thoát hiểm hoàn chỉnh.

Checkpoint lưu cục bộ tại `/home/hiepcao/pacific rim/PACI1/Saved/SaveGames/Campaign2013.sav`. Chỉ một checkpoint hiện hành và bitmask màn hoàn thành; mở màn khác thay checkpoint hiện hành. Retry khôi phục đầu giai đoạn, hồi máu và dựng lại tác nhân nhiệm vụ. Trong giai đoạn lấy dấu sinh học cần hạ lại Slattern nếu retry; ở giai đoạn reactor armed, Mako đã an toàn và lõi vẫn được kích hoạt.

## Tạo lại và kiểm chứng

```bash
bash '/home/hiepcao/pacific rim/PACI1/Scripts/build_campaign.sh'
bash '/home/hiepcao/pacific rim/PACI1/Scripts/create_campaign_content.sh'
bash '/home/hiepcao/pacific rim/PACI1/Scripts/verify_campaign.sh'
```

Dùng UE 5.4.4 cài tại đường dẫn mặc định của project; có thể đặt `UE_ROOT` tới bản cài tương ứng. Không cài dependency global. Importer chỉ cập nhật actor có tag sở hữu trong namespace Campaign2013, giữ actor không thuộc bộ sinh. Bản build dùng tách compilation unit để tránh xung đột tên của các module có sẵn khi unity build.

Chi tiết bằng chứng và phần chưa nghiệm thu: `verification.md`. Source nhiệm vụ: `/home/hiepcao/pacific rim/PACI1/Source/PACI1/Campaign`. Nội dung kiểm thử tự động không dùng save của người chơi.

## Phần còn thiếu so với yêu cầu hình ảnh phim

Chưa có shot list/timestamp từ bản phim user đưa, chưa đối chiếu screenshot cùng góc, chưa có mô hình Kaiju/công trình đạt độ chi tiết điện ảnh. Bone Slums chưa thành màn người riêng; mưa, phá hủy công trình, cảnh đánh trên không Otachi, EMP, chuỗi hư hại Anchorage và cinematic thoát hiểm chưa được dựng theo phim. Các màn đô thị hiện dùng tuyến gameplay đơn giản; không coi đó là dựng lại đúng hành động/cốt truyện từng cảnh. Bố cục Manila còn suy dựng. Dưới biển hiện là địa hình đi bộ với fog, ánh sáng cổng và hạt hình học tĩnh, chưa có hệ bơi hoặc mô phỏng nước.

Chưa có kiểm chứng render/GPU, thao tác cảm ứng thực tế, cook/package Android hoặc đo FPS. Build và test logic thành công không thay thế các bước này. Không có commit/push/deploy.
