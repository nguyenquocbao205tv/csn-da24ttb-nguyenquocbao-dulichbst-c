# Ứng dụng cây nhị phân tìm kiếm để quản lý dữ liệu về các chuyến du lịch

Thực tập đồ án cơ sở ngành, Khoa Công nghệ Thông tin, Trường Kỹ thuật và Công nghệ, Đại học Trà Vinh, 2026.

## Thông tin liên lạc
- Sinh viên: Nguyễn Quốc Bảo, lớp DA24TTB, MSSV 110124009
- Email: [nguyenquocbaoak@gmail.com]
- Điện thoại: [0325969304]
- Giảng viên hướng dẫn: Th.S Lê Minh Tự

## Chức năng
- Thêm, tìm, xóa, cập nhật chuyến du lịch (khóa là mã chuyến)
- Duyệt cây Inorder, Preorder, Postorder
- Giao diện Win32, vẽ trực quan cây BST
- Lưu dữ liệu vào tệp và đọc lại khi khởi động

## Cài đặt và chạy (Windows)
1. Cài Dev-C++ (hoặc MinGW GCC).
2. Biên dịch trong thư mục `scr`:

       gcc CSN_QuocBao_CayNhiPan.c -o dulich.exe -lgdi32 -mwindows

   Với Dev-C++: mở tệp nguồn, thêm `-lgdi32 -mwindows` vào Tools > Compiler Options (ô lệnh liên kết), rồi bấm F11.
3. Muốn dùng dữ liệu thử: chép `setup/chuyen_du_lich.dat` vào cùng thư mục với `dulich.exe` rồi chạy chương trình.

## Cấu trúc thư mục
| Thư mục | Nội dung |
|---|---|
| `setup` | Dữ liệu thử để chạy chương trình |
| `scr` | Mã nguồn và dữ liệu thử nghiệm dạng văn bản |
| `progress-report` | Báo cáo tiến độ |
| `thesis/doc`, `thesis/pdf` | Quyển báo cáo |
| `thesis/abs` | Slide và poster |
| `thesis/refs` | Tài liệu tham khảo |
| `thesis/html` | Tài liệu dạng web (chưa có) |

## Hạn chế
Chỉ chạy trên Windows, cây chưa tự cân bằng, chỉ tìm theo mã.
