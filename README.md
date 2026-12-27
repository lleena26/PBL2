# PBL2 – Quản lý nhà thuốc

Ứng dụng C++17 quản lý danh mục, lô thuốc, hạn dùng, giá bán và giao dịch. Mở Terminal tại thư mục chứa README này. Các lệnh dưới đây dùng zsh trên macOS.

## Chạy giao diện Raylib

Cần Clang và Homebrew. Nếu chưa có Clang, chạy `xcode-select --install`. Cài Raylib một lần bằng `brew install raylib`.

```bash
mkdir -p build
clang++ -std=c++17 -Isrc -Ictdl -I"$(brew --prefix)/include" src/*.cpp gui/*.cpp ctdl/*.cpp -L"$(brew --prefix)/lib" -lraylib -o build/nha_thuoc_gui && ./build/nha_thuoc_gui
```

Trên macOS, ứng dụng mở ở dạng cửa sổ. Bấm nút xanh ở góc trên trái để vào toàn màn hình. Để thoát, đưa chuột lên sát mép trên, đợi thanh tiêu đề hiện ra rồi bấm lại nút xanh. Trên các hệ điều hành khác, dùng **F11** hoặc nút ở góc dưới bên phải. Giao diện giữ nguyên tỷ lệ nên có thể có viền trống hai bên hoặc trên dưới.

Lần sau chạy `./build/nha_thuoc_gui`. Giữ hai tệp font ở thư mục gốc để hiển thị tiếng Việt. Ứng dụng đọc và ghi trực tiếp trong `data/`. Hãy sao lưu thư mục này trước khi thử bán hàng hoặc đổi giá.

## Chạy bản Console

Bản Console có hàm main riêng và đọc tên tệp tương đối từ thư mục hiện hành. Lệnh sau chạy trong `data/` để nạp danh mục và lô thuốc.

```bash
mkdir -p build
clang++ -std=c++17 -Isrc -Ictdl main.cpp src/{GiaoDich,LoThuoc,NgayThang,QuanLyNhaThuoc,Thuoc}.cpp ctdl/*.cpp -o build/console && (cd data && ../build/console)
```

## Tài liệu và thực nghiệm

- `BaoCao/` chứa báo cáo Word và PDF.
- `src/` chứa các lớp nghiệp vụ. `gui/` chứa giao diện Raylib. `ctdl/` chứa các cấu trúc dữ liệu tự cài đặt.
- `ThucNghiem_PBL2/tra_cuu.cpp` có lệnh biên dịch ở đầu tệp. `ketqua.csv` lưu kết quả đo gốc.

## Tổ chức giao diện

- `gui/main_gui.cpp` khởi động Raylib và điều phối các trang. `CuaSo.h` khai báo dữ liệu cần giữ khi chuyển trang.
- `TrangKho.cpp`, `TrangBanHang.cpp`, `TrangCanhBao.cpp` và `TrangBaoCao.cpp` xử lý từng màn hình.
- `HopThoaiNhapKho.cpp` xử lý nhập lô, đọc tệp TXT, thêm thuốc và sửa giá.
- `GiaoDienChung.cpp` cung cấp hàm vẽ, ô nhập, thanh cuộn và định dạng. `BoGoTiengViet.cpp` xử lý Telex.
- `BoNhoDem.cpp` cập nhật dữ liệu hiển thị khi phiên bản dữ liệu, ngày hoặc bộ lọc thay đổi.
