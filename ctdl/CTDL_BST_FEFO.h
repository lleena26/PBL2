#ifndef CTDL_BST_FEFO_H
#define CTDL_BST_FEFO_H

#include "LoThuoc.h"

// ==========================================
// File: CTDL_BST_FEFO.h
// Cây BST TỰ CÀI ĐẶT quản lý các Lô thuốc của 1 Loại thuốc
// Lô có hạn gần nhất (ưu tiên bán) luôn nằm ở TRÁI NHẤT
// ==========================================

// Node của cây chứa trực tiếp đối tượng LoThuoc
struct BSTBatchNode {
    LoThuoc data; 
    BSTBatchNode* left;
    BSTBatchNode* right;

    BSTBatchNode(LoThuoc lo) {
        data = lo;
        left = NULL;
        right = NULL;
    }
};

class BST_FEFO {
private:
    BSTBatchNode* root;
    int soNode;             // số lô đang có trong cây (cập nhật O(1) khi chèn/rút)

    // Các hàm đệ quy nội bộ xử lý logic cây
    BSTBatchNode* insertRec(BSTBatchNode* node, const LoThuoc& lo);
    
    // Thuật toán cốt lõi: Tìm và Xóa node trái nhất (Leftmost)
    BSTBatchNode* extractMinRec(BSTBatchNode* node, LoThuoc& minLo);
    
    void clearRec(BSTBatchNode* node);

    template <typename F>
    void duyetRecT(BSTBatchNode* node, F& f) const {
        if (node == NULL) return;
        duyetRecT(node->left, f);
        f(node->data);
        duyetRecT(node->right, f);
    }
    int demSoLoRec(BSTBatchNode* node) const;
    void layDanhSachLoRec(BSTBatchNode* node, LoThuoc* ketQua, int& idx) const;
    int tinhTongTonKhoRec(BSTBatchNode* node) const;

    // Tìm và xóa lô CÒN HẠN có hạn sớm nhất (bỏ qua các lô đã hết hạn, KHÔNG xóa chúng khỏi cây)
    BSTBatchNode* extractMinConHanRec(BSTBatchNode* node, const NgayThang& ngay, LoThuoc& out, bool& timThay);
    int tinhTongTonKhoConHanRec(BSTBatchNode* node, const NgayThang& ngay) const;

public:
    BST_FEFO();
    ~BST_FEFO();

    bool isEmpty() const;
    
    // Thêm lô mới vào cây (nhỏ hơn qua trái, lớn hơn hoặc bằng qua phải)
    void insert(const LoThuoc& lo);
    
    // Lấy lô thuốc TRÁI NHẤT ra để bán, đồng thời xóa node đó khỏi cây
    LoThuoc extractMin(); 
    
    // Xem thông tin lô trái nhất mà không xóa (dùng khi chỉ muốn kiểm tra)
    LoThuoc peekMin() const; 

    // Tính tổng số lượng tồn kho của tất cả các lô trong cây
    int tinhTongTonKho() const;

    // Duyệt giữa (in-order): lấy mọi lô theo thứ tự HẠN SỬ DỤNG TĂNG DẦN (đúng thứ tự xuất FEFO).
    // demSoLo() cho biết cần cấp phát bao nhiêu phần tử; hàm trả về số lô đã ghi vào mảng.
    int demSoLo() const;               // O(1)

    // Duyệt giữa KHÔNG sao chép: gọi f(const LoThuoc&) cho từng lô theo hạn dùng tăng dần (thứ tự xuất FEFO)
    template <typename F>
    void duyetInOrder(F& f) const { duyetRecT(root, f); }
    int layDanhSachLo(LoThuoc* ketQua) const;

    // Rút lô còn hạn (hạn > ngày) gần nhất ra để bán; timThay=false nếu không còn lô nào
    LoThuoc extractMinConHan(const NgayThang& ngay, bool& timThay);

    // Tổng tồn của các lô CÒN HẠN (lô hết hạn không được bán)
    int tinhTongTonKhoConHan(const NgayThang& ngay) const;
};

#endif // CTDL_BST_FEFO_H