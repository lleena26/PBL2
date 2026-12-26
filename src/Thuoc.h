#ifndef THUOC_H
#define THUOC_H

#include <string>
#include "CTDL_BST_FEFO.h" // Thay đổi thư viện include

using namespace std;

// ==========================================
// File: Thuoc.h
// ==========================================

class BSTCanhBaoHan; // Khai báo trước con trỏ cây cảnh báo hạn

class Thuoc {
private:
    friend class QuanLyNhaThuoc;
    // Chỉ dùng sau khi đã kiểm tra tồn cho toàn bộ yêu cầu.
    double xuatKhoDaKiemTra(int soLuongYeuCauQuyDoi, BSTCanhBaoHan* cayCanhBao, const NgayThang* ngayBan);

    string maThuoc;
    string tenThuoc;
    string phanLoai;
    string donViLon;
    string donViNho;
    int tyLeQuyDoi;
    double giaBanLe;

    // CTDL MỚI: Mỗi loại thuốc quản lý 1 cây BST chứa các lô của nó
    BST_FEFO danhSachLo; 
    
    // Con trỏ dùng cho Hash Table
    Thuoc* next;

public:
    Thuoc();
    Thuoc(const string& ma, const string& ten, const string& loai, const string& dv1, const string& dv2, int tyLe, double giaBan);

    string getMaThuoc() const;
    string getTenThuoc() const;
    string getPhanLoai() const;
    string getDonViLon() const;
    string getDonViNho() const;
    int getTyLeQuyDoi() const;
    double getGiaBanLe() const;
    void datGiaBanLe(double gia);        // chỉ controller được gọi (đã kiểm tra và ghi file trước)
    Thuoc* getNext() const;
    void setNext(Thuoc* nextNode);

    void nhapLoMoi(const LoThuoc& loMoi);
    
    // Xuất kho FEFO: Cập nhật tồn kho lô trên cây BST_FEFO, đồng thời nếu hết lô thì xóa bên BST cảnh báo hạn
    // ngayBan != NULL: chỉ xuất các lô CÒN HẠN (hạn > ngayBan), lô đã hết hạn bị chặn bán
    double xuatKhoFEFO(int soLuongYeuCauQuyDoi, BSTCanhBaoHan* cayCanhBao = NULL, const NgayThang* ngayBan = NULL); 

    int tinhTongTonKho() const;

    int demSoLo() const;

    // Duyệt các lô theo thứ tự FEFO mà KHÔNG sao chép: gọi f(const LoThuoc&) cho từng lô
    template <typename F>
    void duyetLo(F& f) const { danhSachLo.duyetInOrder(f); }
    int tinhTongTonKhoConHan(const NgayThang& ngay) const;   // Chỉ tính các lô còn hạn 
};

#endif // THUOC_H
