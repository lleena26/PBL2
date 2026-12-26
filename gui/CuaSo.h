#pragma once
#include "BoNhoDem.h"

// Một cửa sổ giữ giỏ hàng và bộ lọc xuyên suốt các lần chuyển trang.
class CuaSo {
public:
    explicit CuaSo(QuanLyNhaThuoc& quanLy) : app(quanLy) {}
    void chay();
private:
    QuanLyNhaThuoc& app;
    static constexpr int screenWidth = 1340, screenHeight = 780;
    void veTrangKho();
    void veTrangBanHang();
    void veTrangCanhBao();
    void veTrangBaoCao();

    // ---- Trạng thái thao tác của giao diện ----
    int trang = TRANG_KHO;
    int trangTruoc = -1;
    string nhomLoc = "ALL";
    string tuKhoaKho;                     // ô tìm thuốc ở trang Kho
    const int ID_TIM_KHO = 41;
    string maThuocChon;                   // thuốc đang chọn ở trang Kho (xem lô); lưu theo MÃ nên không bị lệch khi dữ liệu đổi
    string thongBao = "Hệ thống PBL Pharmacity đã sẵn sàng phục vụ.";

    // Ô tìm kiếm thuốc ở trang Bán hàng (Style KiotViet / Pharmacity)
    const int ID_TIM_BAN_HANG = 40;
    string tuKhoaTimKiem = "";

    // Giỏ hàng bán hàng đa mặt hàng (POS Cart): lưu cả đơn giá khi thêm hàng
    DynamicArray<DongDonHang> gioHang;
    string maDangChonBan;                 // thuốc đang chọn để thêm vào giỏ
    int soLuongThem = 10;
    bool chonDonViLon = false;
    bool daThanhToanDon = false;
    string maHoaDonVuaBan;

    BoNhoDemGiaoDien boNho;               // bộ nhớ đệm truy vấn (tự làm mới theo app.phienBan())
    int namBaoCao = 0;   // kỳ báo cáo đang xem: năm...
    int thangBaoCao = 0;                     // ...và tháng (0 = cả năm)
};
