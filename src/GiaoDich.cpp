#include "GiaoDich.h"

// Constructor mặc định
GiaoDich::GiaoDich() {
    maGiaoDich = "";
    ngayGiaoDich = {1, 1, 2000};
    maThuoc = "";
    soLuongBan = 0;
    tongTienThu = 0.0;
    tongGiaVon = 0.0;
}

// Constructor đầy đủ tham số
GiaoDich::GiaoDich(const string& maGD, NgayThang ngay, const string& ma, int sl, double doanhThu, double giaVon) {
    maGiaoDich = maGD;
    ngayGiaoDich = ngay;
    maThuoc = ma;
    soLuongBan = sl;
    tongTienThu = doanhThu;
    tongGiaVon = giaVon;
}

// Tính lợi nhuận gộp = Doanh thu - Giá vốn (COGS)
double GiaoDich::tinhLoiNhuanGop() const {
    return tongTienThu - tongGiaVon;
}

string GiaoDich::getMaThuoc() const {
    return maThuoc;
}

double GiaoDich::getTongTienThu() const {
    return tongTienThu;
}

NgayThang GiaoDich::getNgayGiaoDich() const {
    return ngayGiaoDich;
}

string GiaoDich::getMaGiaoDich() const {
    return maGiaoDich;
}

int GiaoDich::getSoLuongBan() const {
    return soLuongBan;
}

double GiaoDich::getTongGiaVon() const {
    return tongGiaVon;
}
