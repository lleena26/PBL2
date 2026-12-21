#ifndef CTDL_BST_H
#define CTDL_BST_H

#include <string>
#include "NgayThang.h"
#include "CTDL_DynamicArray.h"

using namespace std;

// ==========================================
// File: CTDL_BST.h
// Cấu trúc Cây nhị phân tìm kiếm TỰ CÀI ĐẶT
// Dùng để lưu trữ Cảnh báo cận hạn theo Ngày hết hạn
// ==========================================

// Node của cây chứa Ngày hết hạn và Danh sách (Mảng động) các Mã Lô thuốc
struct BSTNode {
    NgayThang hanSuDung;
    DynamicArray<string> danhSachMaLo;   // Mảng động lưu các mã lô hết hạn vào ngày này

    BSTNode* left;
    BSTNode* right;

    BSTNode(NgayThang hsd);
    void addMaLo(const string& maLo);
    bool removeMaLo(const string& maLo);
    int soMaLo() const { return danhSachMaLo.size(); }
};

class BSTCanhBaoHan {
private:
    BSTNode* root;

    // Các hàm đệ quy nội bộ
    BSTNode* insertRec(BSTNode* node, NgayThang hsd, const string& maLo);
    void rangeSearchRec(BSTNode* node, NgayThang fromDate, NgayThang toDate, string* ketQua, int& count) const;
    void clearRec(BSTNode* node);
    int demTrongKhoangRec(BSTNode* node, NgayThang fromDate, NgayThang toDate) const;
    BSTNode* findMin(BSTNode* node) const;
    BSTNode* deleteNodeRec(BSTNode* node, NgayThang hsd);
    BSTNode* xoaMaLoRec(BSTNode* node, NgayThang hsd, const string& maLo, bool& daXoa);

    // Giữ con trỏ thô nên không cho sao chép
    BSTCanhBaoHan(const BSTCanhBaoHan&);
    BSTCanhBaoHan& operator=(const BSTCanhBaoHan&);

public:
    BSTCanhBaoHan();
    ~BSTCanhBaoHan();

    // Thêm một mã lô với ngày hết hạn tương ứng vào cây
    void insert(NgayThang hsd, const string& maLo);

    // Xóa một mã lô khi lô đó bán hết trong kho
    bool xoaMaLo(NgayThang hsd, const string& maLo);

    // Tìm kiếm trong khoảng (Range Search) để cảnh báo
    // Trả về số lượng tìm thấy và lưu kết quả vào mảng ketQua
    int quetThuocCanHan(NgayThang ngayHienTai, NgayThang ngayGioiHan, string* ketQua) const;

    // Đếm số mã lô nằm trong khoảng [fromDate, toDate] để cấp phát mảng kết quả đúng kích thước
    int demTrongKhoang(NgayThang fromDate, NgayThang toDate) const;
};

#endif // CTDL_BST_H
