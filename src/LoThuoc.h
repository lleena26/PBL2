#ifndef LO_THUOC_H
#define LO_THUOC_H

#include <string>
#include "NgayThang.h"

using namespace std;

// ==========================================
// File: LoThuoc.h
// Lớp đại diện cho một Lô thuốc (Batch) trong hệ thống
// ==========================================

// Trạng thái hạn dùng của một lô so với ngày hiện tại
enum TrangThaiHan {
    HAN_AN_TOAN = 0,    // còn hạn, chưa cận hạn
    HAN_CAN_HAN = 1,    // còn hạn nhưng còn không quá soNgayCanhBao ngày
    HAN_HET_HAN = 2     // hạn <= hôm nay: không được bán
};

class LoThuoc {
private:
    string maLo;
    string maThuoc;         // Mã thuốc mà lô này thuộc về
    int soLuongTon;         // Tồn kho theo đơn vị nhỏ nhất (VD: Viên)
    NgayThang ngaySanXuat;
    NgayThang hanSuDung;
    double giaNhap;         // Dùng để tính giá vốn (COGS)

public:
    // Constructor
    LoThuoc();
    LoThuoc(const string& ma, const string& maTh, int sl, NgayThang nsx, NgayThang hsd, double gia);

    // Các hàm Getter
    string getMaLo() const;
    string getMaThuoc() const;
    int getSoLuongTon() const;
    NgayThang getNgaySanXuat() const;
    NgayThang getHanSuDung() const;
    double getGiaNhap() const;

    // Các hàm nghiệp vụ
    void truSoLuong(int soLuongBan);
    bool daHetHan(NgayThang ngayHienTai) const;
    TrangThaiHan trangThaiHan(const NgayThang& ngayHienTai, int soNgayCanhBao) const;
};

#endif // LO_THUOC_H
