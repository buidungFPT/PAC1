# Kiếm gốc vẫn đứng yên sau đổi mode

## Bằng chứng và phạm vi

User báo kiếm vẫn còn trong cả đấu tập và chiến đấu. Bản sửa visibility trước chỉ kiểm tra các component placeholder; không kiểm tra hình học nằm trong skeletal mesh.

Đối chiếu glTF gốc của Gipsy: Object_110 (mesh86) và Object_117 (mesh92) là hai lưỡi dài, vật liệu duy nhất `Diffuse`, skin lần lượt100% vào L_Forearm_73 và R_Forearm_35. Không có weapon bone riêng nên lưỡi luôn theo cẳng tay. FBX sinh hiện tại vẫn có đúng hai object này (130/127vertices,122polygons mỗi lưỡi). Không phải lỗi nút riêng của map.

Chỉ sửa nguồn trình bày vũ khí dùng chung, thêm asset từ kiếm gốc và regression. Không đổi skeleton/body asset, locomotion, map, input hoặc damage. Git metadata không dùng được; snapshot trước sửa tại `/tmp/paci1-native-sword-before/`.

## Cách sửa

- `Scripts/extract_gd6_swords.py`: lấy chính hai mesh từ FBX đã dùng trong game, giữ bề mặt/UV, chia thành8đoạn theo trục lưỡi. Xuất riêng16FBX và manifest dưới `Scripts/Generated/JaegerWeapons/GipsyDanger/`.
- `Scripts/import_gd6_swords.py`: chỉ import16static mesh vào `/Game/Jaegers/GipsyDanger/Weapons`, dùng lại M_Diffuse. Không reimport robot hay skeleton của phiên chuyển động.
- `SelectModel`: ẩn section Diffuse của Gipsy ở tất cảLOD để loại hai bản kiếm gắn cứng; thay thế bằng phần đã tách.
- `UpdateWeaponPlaceholders`: Gipsy dùng các đoạn kiếm gốc, feed tuần tự vào stack dài một đoạn trong khoang cẳng tay, chiều dài/kích thước từng đoạn không đổi. Khoang cố định không dài theo toàn bộ kiếm. Khi đoạn nằm hết trong khoang thì ngừng render; dựng lại theo thứ tự khi chọn cận chiến. Striker giữ cơ chế lưỡi rigid đã có và được kiểm tra chuyển động thu. Loại phần răng/mũi placeholder trùng với hình học kiếm gốc.
- Test kiểm tra section gốc đã tắt, component thực sự dùng SM_GD6, mũi dịch chuyển tương đối cẳng tay trong lúc thu, không scale, toàn bộ chi tiết kiếm ẩn khi gun ready, hiện lại khi cận chiến.

## Kiểm chứng

- Blender extraction thành công: `/tmp/paci1-source-swords-extract.log`.
- UE import16assets thành công, marker GD6_IMPORT_COMPLETE: `/tmp/paci1-source-swords-import.log`.
- Regression trước sửa thất bại đúng hai điểm: section kiếm gốc vẫn hiện và blade vẫn là Cube: `/tmp/paci1-source-swords-red-tests.log`.
- Build cuối exit0: `/tmp/paci1-source-swords-green-build.log`. Automation3/3 Success và queue hoàn tất: `/tmp/paci1-source-swords-green-tests.log` (WeaponDeploymentAndMounts, ProjectileTravelAndCover, VisibleTransformation).
- Đã thử lại capture viewport thật sau build: `/tmp/paci1-source-sword-viewport/GipsyDanger-launch.log:565` báo SDL `No available video device`; không tạo ảnh/video.

Không có xác nhận viewport thực tế trong sandbox; các chặn X11/SDL từ đợt trước còn áp dụng. Không coi kiểm tra NullRHI là bằng chứng hình ảnh hoặc giống phim. Các robot cận chiến thuần không được thêm chế độ súng.
