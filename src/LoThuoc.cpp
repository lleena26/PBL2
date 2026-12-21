#include "LoThuoc.h"

// Constructor mặc định
LoThuoc::LoThuoc() {
    maLo = "";
    maThuoc = "";
    soLuongTon = 0;
    ngaySanXuat = {1, 1, 2000};
    hanSuDung = {1, 1, 2000};
    giaNhap = 0.0;
}

// Constructor đầy đủ tham số
LoThuoc::LoThuoc(const string& ma, const string& maTh, int sl, NgayThang nsx, NgayThang hsd, double gia) {
    maLo = ma;
    maThuoc = maTh;
    soLuongTon = sl;
    ngaySanXuat = nsx;
    hanSuDung = hsd;
    giaNhap = gia;
}

// Các hàm Getter
string LoThuoc::getMaLo() const {
    return maLo;
}

string LoThuoc::getMaThuoc() const {
    return maThuoc;
}

int LoThuoc::getSoLuongTon() const {
    return soLuongTon;
}

NgayThang LoThuoc::getHanSuDung() const {
    return hanSuDung;
}

double LoThuoc::getGiaNhap() const {
    return giaNhap;
}

// Các hàm nghiệp vụ
void LoThuoc::truSoLuong(int soLuongBan) {
    soLuongTon -= soLuongBan;
    if (soLuongTon < 0) {
        soLuongTon = 0;
    }
}

// Kiểm tra lô thuốc đã hết hạn hay chưa so với mốc ngày hiện tại
bool LoThuoc::daHetHan(NgayThang ngayHienTai) const {
    return hanSuDung <= ngayHienTai;
}

NgayThang LoThuoc::getNgaySanXuat() const {
    return ngaySanXuat;
}

TrangThaiHan LoThuoc::trangThaiHan(const NgayThang& ngayHienTai, int soNgayCanhBao) const {
    if (hanSuDung <= ngayHienTai) return HAN_HET_HAN;
    if (hanSuDung <= ngayHienTai.congNgay(soNgayCanhBao)) return HAN_CAN_HAN;
    return HAN_AN_TOAN;
}
