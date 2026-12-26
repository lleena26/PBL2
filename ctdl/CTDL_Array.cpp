#include "CTDL_Array.h"
#include "CTDL_HashMap.h"
#include <iostream>

// ==========================================
// Cài đặt Mảng động tự co giãn và Thuật toán
// QuickSort để quản lý giao dịch & báo cáo
// ==========================================

QuanLyGiaoDich::QuanLyGiaoDich(int cap) : mangGiaoDich(cap > 0 ? cap : 1000) {
}

QuanLyGiaoDich::~QuanLyGiaoDich() {
    // DynamicArray tự giải phóng
}

// Thêm một giao dịch mới, tự động tăng gấp đôi dung lượng khi đầy
void QuanLyGiaoDich::addGiaoDich(const GiaoDich& gd) {
    mangGiaoDich.push(gd);
}

// Tính tổng doanh thu trong khoảng thời gian [tuNgay, denNgay]
double QuanLyGiaoDich::tinhTongDoanhThu(NgayThang tuNgay, NgayThang denNgay) const {
    double tong = 0.0;
    for (int i = 0; i < mangGiaoDich.size(); ++i) {
        NgayThang ngay = mangGiaoDich[i].getNgayGiaoDich();
        if (ngay >= tuNgay && ngay <= denNgay) {
            tong += mangGiaoDich[i].getTongTienThu();
        }
    }
    return tong;
}

// Tính tổng lợi nhuận gộp trong khoảng thời gian [tuNgay, denNgay]
double QuanLyGiaoDich::tinhTongLoiNhuan(NgayThang tuNgay, NgayThang denNgay) const {
    double tong = 0.0;
    for (int i = 0; i < mangGiaoDich.size(); ++i) {
        NgayThang ngay = mangGiaoDich[i].getNgayGiaoDich();
        if (ngay >= tuNgay && ngay <= denNgay) {
            tong += mangGiaoDich[i].tinhLoiNhuanGop();
        }
    }
    return tong;
}

// Hàm hoán vị 2 phần tử ThongKeThuoc
void QuanLyGiaoDich::swap(ThongKeThuoc& a, ThongKeThuoc& b) const {
    ThongKeThuoc temp = a;
    a = b;
    b = temp;
}

// Phân hoạch Hoare theo thứ tự GIẢM DẦN của tongDoanhThu, chốt là phần tử Ở GIỮA.
// Trả về vị trí j: mọi phần tử [low..j] >= mọi phần tử [j+1..high].
int QuanLyGiaoDich::partition(ThongKeThuoc* arr, int low, int high) const {
    double pivot = arr[low + (high - low) / 2].tongDoanhThu;
    int i = low - 1;
    int j = high + 1;
    while (true) {
        do { i++; } while (arr[i].tongDoanhThu > pivot);
        do { j--; } while (arr[j].tongDoanhThu < pivot);
        if (i >= j) return j;
        swap(arr[i], arr[j]);
    }
}

// Thuật toán QuickSort đệ quy sắp xếp giảm dần theo doanh thu
void QuanLyGiaoDich::quickSort(ThongKeThuoc* arr, int low, int high) const {
    if (low < high) {
        int p = partition(arr, low, high);
        quickSort(arr, low, p);
        quickSort(arr, p + 1, high);
    }
}

// Gom nhóm doanh thu theo mã thuốc (chỉ các giao dịch trong [tuNgay, denNgay]) và lấy Top K bán chạy nhất
// Gom nhóm bằng bảng băm (mã thuốc -> vị trí trong mảng thống kê): O(số giao dịch) thay vì O(giao dịch x loại thuốc)
DynamicArray<ThongKeThuoc> QuanLyGiaoDich::layTopBanChayTrongKhoang(const NgayThang& tuNgay, const NgayThang& denNgay, int topK) const {
    if (mangGiaoDich.size() == 0 || topK <= 0) {
        return DynamicArray<ThongKeThuoc>();
    }

    DynamicArray<ThongKeThuoc> dsThongKe;
    HashMapString<int> viTri;

    for (int i = 0; i < mangGiaoDich.size(); ++i) {
        const GiaoDich& gd = mangGiaoDich[i];
        NgayThang ngay = gd.getNgayGiaoDich();
        if (ngay < tuNgay || ngay > denNgay) continue;

        string ma = gd.getMaThuoc();
        int* p = viTri.find(ma);
        if (p != NULL) {
            ThongKeThuoc& tk = dsThongKe[*p];
            tk.tongDoanhThu += gd.getTongTienThu();
            tk.tongSoLuong += gd.getSoLuongBan();
            tk.tongGiaVon += gd.getTongGiaVon();
        } else {
            ThongKeThuoc tk;
            tk.maThuoc = ma;
            tk.tongDoanhThu = gd.getTongTienThu();
            tk.tongSoLuong = gd.getSoLuongBan();
            tk.tongGiaVon = gd.getTongGiaVon();
            viTri.put(ma, dsThongKe.size());
            dsThongKe.push(tk);
        }
    }

    int soLoai = dsThongKe.size();
    if (soLoai == 0) return DynamicArray<ThongKeThuoc>();

    // Áp dụng thuật toán QuickSort sắp xếp giảm dần theo doanh thu
    if (soLoai > 1) {
        quickSort(dsThongKe.data(), 0, soLoai - 1);
    }

    const int actualCount = (topK < soLoai) ? topK : soLoai;
    DynamicArray<ThongKeThuoc> result(actualCount);
    for (int i = 0; i < actualCount; ++i) {
        result.push(dsThongKe[i]);
    }

    return result;   // dsThongKe và viTri tự giải phóng khi ra khỏi hàm
}

DynamicArray<ThongKeThuoc> QuanLyGiaoDich::layTopBanChay(int topK) const {
    NgayThang tu = {1, 1, 1900};
    NgayThang den = {31, 12, 9999};
    return layTopBanChayTrongKhoang(tu, den, topK);
}

void QuanLyGiaoDich::thongKeTheoThang(int nam, ThongKeThang ketQua[12]) const {
    for (int t = 0; t < 12; ++t) ketQua[t] = ThongKeThang();
    for (int i = 0; i < mangGiaoDich.size(); ++i) {
        const GiaoDich& gd = mangGiaoDich[i];
        NgayThang ngay = gd.getNgayGiaoDich();
        if (ngay.nam != nam || ngay.thang < 1 || ngay.thang > 12) continue;
        ThongKeThang& k = ketQua[ngay.thang - 1];
        k.doanhThu += gd.getTongTienThu();
        k.giaVon += gd.getTongGiaVon();
        k.soLuong += gd.getSoLuongBan();
        k.soGiaoDich++;
    }
}

bool QuanLyGiaoDich::khoangNamGiaoDich(int& namNhoNhat, int& namLonNhat) const {
    if (mangGiaoDich.size() == 0) return false;
    namNhoNhat = namLonNhat = mangGiaoDich[0].getNgayGiaoDich().nam;
    for (int i = 1; i < mangGiaoDich.size(); ++i) {
        int nam = mangGiaoDich[i].getNgayGiaoDich().nam;
        if (nam < namNhoNhat) namNhoNhat = nam;
        if (nam > namLonNhat) namLonNhat = nam;
    }
    return true;
}
