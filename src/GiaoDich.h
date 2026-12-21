#ifndef GIAO_DICH_H
#define GIAO_DICH_H

#include <string>
#include "NgayThang.h"

using namespace std;

// ==========================================
// File: GiaoDich.h
// Lớp đại diện cho một Giao dịch bán hàng
// ==========================================

class GiaoDich {
private:
    string maGiaoDich;
    NgayThang ngayGiaoDich;
    string maThuoc;
    int soLuongBan;
    double tongTienThu;     // Doanh thu
    double tongGiaVon;      // COGS - Giá vốn hàng bán

public:
    GiaoDich();
    GiaoDich(const string& maGD, NgayThang ngay, const string& ma, int sl, double doanhThu, double giaVon);
    
    // Nghiệp vụ
    double tinhLoiNhuanGop() const;
    string getMaThuoc() const;
    double getTongTienThu() const;
    NgayThang getNgayGiaoDich() const;
    string getMaGiaoDich() const;
    int getSoLuongBan() const;
    double getTongGiaVon() const;
};

#endif // GIAO_DICH_H
