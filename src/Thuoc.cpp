#include "Thuoc.h"
#include "CTDL_BST.h"
#include <iostream>

// Constructor mặc định
Thuoc::Thuoc() {
    maThuoc = "";
    tenThuoc = "";
    phanLoai = "";
    donViLon = "";
    donViNho = "";
    tyLeQuyDoi = 1;
    giaBanLe = 0.0;
    next = NULL;
}

// Constructor đầy đủ tham số
Thuoc::Thuoc(const string& ma, const string& ten, const string& loai, const string& dv1, const string& dv2, int tyLe, double giaBan) {
    maThuoc = ma;
    tenThuoc = ten;
    phanLoai = loai;
    donViLon = dv1;
    donViNho = dv2;
    tyLeQuyDoi = (tyLe > 0) ? tyLe : 1;
    giaBanLe = giaBan;
    next = NULL;
}

// Các hàm Getter và Setter
string Thuoc::getMaThuoc() const {
    return maThuoc;
}

string Thuoc::getTenThuoc() const {
    return tenThuoc;
}

string Thuoc::getPhanLoai() const {
    return phanLoai;
}

string Thuoc::getDonViLon() const {
    return donViLon;
}

string Thuoc::getDonViNho() const {
    return donViNho;
}

int Thuoc::getTyLeQuyDoi() const {
    return tyLeQuyDoi;
}

double Thuoc::getGiaBanLe() const {
    return giaBanLe;
}

Thuoc* Thuoc::getNext() const {
    return next;
}

void Thuoc::setNext(Thuoc* nextNode) {
    next = nextNode;
}

// Nhập thêm một lô thuốc mới vào cây BST của loại thuốc này
void Thuoc::nhapLoMoi(const LoThuoc& loMoi) {
    danhSachLo.insert(loMoi);
}

// Tính tổng số lượng tồn kho theo đơn vị nhỏ nhất (viên/gói/ống...)
int Thuoc::tinhTongTonKho() const {
    return danhSachLo.tinhTongTonKho();
}

// Xuất kho theo quy tắc FEFO (Hạn sớm nhất xuất trước)
// Cập nhật số lượng trên cây BST_FEFO, nếu bán hết lô thì xóa luôn bên cây BST Cảnh Báo Cận Hạn
// Trả về tổng giá vốn hàng bán (COGS - Cost of Goods Sold)
int Thuoc::tinhTongTonKhoConHan(const NgayThang& ngay) const {
    return danhSachLo.tinhTongTonKhoConHan(ngay);
}

double Thuoc::xuatKhoFEFO(int soLuongYeuCauQuyDoi, BSTCanhBaoHan* cayCanhBao, const NgayThang* ngayBan) {
    // Có ngày bán: chỉ tính và chỉ xuất các lô CÒN HẠN (lô hết hạn không được phép bán)
    int tongTon = (ngayBan != NULL) ? danhSachLo.tinhTongTonKhoConHan(*ngayBan) : tinhTongTonKho();
    if (soLuongYeuCauQuyDoi <= 0 || tongTon < soLuongYeuCauQuyDoi) {
        return -1.0; // Không đủ hàng tồn kho để xuất
    }

    double tongGiaVon = 0.0;
    int soLuongConLai = soLuongYeuCauQuyDoi;

    // Vòng lặp lấy dần các lô còn hạn có hạn gần nhất (Leftmost Node)
    while (soLuongConLai > 0) {
        LoThuoc lo;
        if (ngayBan != NULL) {
            bool timThay = false;
            lo = danhSachLo.extractMinConHan(*ngayBan, timThay);
            if (!timThay) break;
        } else {
            if (danhSachLo.isEmpty()) break;
            lo = danhSachLo.extractMin(); // Rút lô có hạn sớm nhất ra
        }
        int tonCuaLo = lo.getSoLuongTon();

        if (tonCuaLo <= soLuongConLai) {
            // Lô này xuất hết sạch
            tongGiaVon += tonCuaLo * lo.getGiaNhap();
            soLuongConLai -= tonCuaLo;
            // Node này không insert lại vào cây BST_FEFO -> Lô tự động bị gỡ bỏ khỏi cây FEFO

            // Khi bán hết lô: xóa mã lô khỏi cây BST Cảnh báo cận hạn
            if (cayCanhBao != NULL) {
                cayCanhBao->xoaMaLo(lo.getHanSuDung(), lo.getMaLo());
            }
        } else {
            // Lô này chỉ xuất một phần, vẫn còn tồn
            tongGiaVon += soLuongConLai * lo.getGiaNhap();
            lo.truSoLuong(soLuongConLai); // Trừ số lượng tồn của lô
            soLuongConLai = 0;
            // Chèn lại phần còn lại của lô vào cây BST_FEFO (cập nhật lại số lượng tồn mới)
            danhSachLo.insert(lo);
        }
    }

    return tongGiaVon;
}

int Thuoc::demSoLo() const {
    return danhSachLo.demSoLo();
}

LoThuoc* Thuoc::layDanhSachLo(int& soLuong) const {
    int n = danhSachLo.demSoLo();
    LoThuoc* mang = new LoThuoc[n > 0 ? n : 1];
    soLuong = danhSachLo.layDanhSachLo(mang);
    return mang;
}

void Thuoc::datGiaBanLe(double gia) {
    giaBanLe = gia;
}
