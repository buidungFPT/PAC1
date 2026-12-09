# Bàn giao rà thiết kế

Mục tiêu: kiểm tra thiết kế campaign UE 5.4.4 cho Pacific Rim 2013, map thành phố và nhiệm vụ cuối dưới biển, trước khi lập kế hoạch.

Đọc `design.md` trong cùng thư mục trước. User yêu cầu chỉ phim 2013 và nhấn mạnh màn cuối; link phim nằm trong design nhưng công cụ web chưa truy cập được. `research.md` lưu bằng chứng, không cần đọc lại nguồn web hoặc quét source.

Phạm vi agent review: chỉ đọc `design.md`, có thể đọc `research.md` nếu cần; không đọc/sửa source, không spawn agent khác. Codebase dùng chung, không hoàn tác thay đổi của agent khác. Các file/hàm liên quan đã được khảo sát trong design: PacificArena/BeginPlay, PacificCharacter, PacificHUD, JaegerVisualComponent, Scripts/create_content.py, Config/DefaultGame.ini. Chưa triển khai.

Tiêu chí: nêu câu hỏi thiếu có ảnh hưởng lớn đến việc lập kế hoạch; bỏ qua lựa chọn nhỏ hoặc điều được giao cho builder. Kiểm tra đặc biệt ranh giới game chuyển thể với cảnh phim, scale, asset còn thiếu và nghiệm thu Breach.

Ghi kết quả tại `/home/hiepcao/pacific rim/PACI1/docs/cities-2013/builder-review.md`: câu hỏi theo mức quan trọng, lý do ảnh hưởng; file đã sửa (chỉ file kết quả), kiểm tra đã làm, vấn đề còn lại. Không có thiếu sót quan trọng thì ghi rõ. Chỉ trả về đường dẫn và tóm tắt ngắn.
