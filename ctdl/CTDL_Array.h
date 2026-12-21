#ifndef CTDL_ARRAY_H
#define CTDL_ARRAY_H

#include "GiaoDich.h"
#include "CTDL_DynamicArray.h"
#include <string>

using namespace std;

// ==========================================
// File: CTDL_Array.h
// Mảng động TỰ CÀI ĐẶT chứa Giao Dịch và Thuật toán Sort
// Dùng cho Báo cáo Doanh Thu và Top Bán Chạy
// ==========================================

// Struct dùng để thống kê theo từng loại thuốc
struct ThongKeThuoc {
    string maThuoc;
    double tongDoanhThu;
    int tongSoLuong;        // Tổng số lượng đã bán (đơn vị nhỏ nhất)
    double tongGiaVon;      // Tổng giá vốn (COGS)

    ThongKeThuoc() : maThuoc(""), tongDoanhThu(0.0), tongSoLuong(0), tongGiaVon(0.0) {}
};

// Thống kê một tháng: dùng cho biểu đồ doanh thu theo tháng
struct ThongKeThang {
    double doanhThu;
    double giaVon;
    int soLuong;          // tổng số lượng đã bán (đơn vị nhỏ nhất)
    int soGiaoDich;       // số dòng giao dịch

    ThongKeThang() : doanhThu(0.0), giaVon(0.0), soLuong(0), soGiaoDich(0) {}
    double loiNhuan() const { return doanhThu - giaVon; }
};

class QuanLyGiaoDich {
private:
    DynamicArray<GiaoDich> mangGiaoDich;   // Mảng động tự co giãn (template dùng chung)

    // Thuật toán QuickSort tự cài đặt (Sắp xếp theo doanh thu giảm dần)
    // Chốt ở giữa + phân hoạch Hoare: dữ liệu đã sắp xếp hoặc nhiều giá trị bằng nhau vẫn O(n log n)
    void quickSort(ThongKeThuoc* arr, int low, int high) const;
    int partition(ThongKeThuoc* arr, int low, int high) const;
    void swap(ThongKeThuoc& a, ThongKeThuoc& b) const;

public:
    QuanLyGiaoDich(int cap = 1000);
    ~QuanLyGiaoDich();

    void addGiaoDich(const GiaoDich& gd);
    int soGiaoDich() const { return mangGiaoDich.size(); }
    const GiaoDich& giaoDichThu(int i) const { return mangGiaoDich[i]; }

    double tinhTongDoanhThu(NgayThang tuNgay, NgayThang denNgay) const;
    double tinhTongLoiNhuan(NgayThang tuNgay, NgayThang denNgay) const;

    // Tìm Top K sản phẩm, trả về mảng động chứa danh sách mã thuốc
    // (Lưu ý: Mảng trả về cần được delete[] sau khi sử dụng)
    ThongKeThuoc* layTopBanChay(int topK, int& actualCount) const;

    // Như layTopBanChay nhưng chỉ tính các giao dịch có ngày trong [tuNgay, denNgay] (báo cáo theo năm/tháng)
    ThongKeThuoc* layTopBanChayTrongKhoang(const NgayThang& tuNgay, const NgayThang& denNgay, int topK, int& actualCount) const;

    // Doanh thu, giá vốn, số lượng của 12 tháng trong một năm: MỘT lượt duyệt mảng giao dịch, O(n)
    void thongKeTheoThang(int nam, ThongKeThang ketQua[12]) const;

    // Năm nhỏ nhất và lớn nhất có giao dịch; false nếu chưa có giao dịch nào
    bool khoangNamGiaoDich(int& namNhoNhat, int& namLonNhat) const;
};

#endif // CTDL_ARRAY_H
