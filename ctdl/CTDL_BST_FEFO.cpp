#include "CTDL_BST_FEFO.h"
#include <iostream>

// ==========================================
// Cài đặt Cây BST FEFO (First Expired, First Out)
// Node bên TRÁI NHẤT luôn có Hạn Sử Dụng gần nhất
// ==========================================

BST_FEFO::BST_FEFO() {
    root = NULL;
    soNode = 0;
}

BST_FEFO::~BST_FEFO() {
    clearRec(root);
    root = NULL;
}

// Xóa toàn bộ cây giải phóng bộ nhớ đệ quy (Post-order)
void BST_FEFO::clearRec(BSTBatchNode* node) {
    if (node != NULL) {
        clearRec(node->left);
        clearRec(node->right);
        delete node;
    }
}

bool BST_FEFO::isEmpty() const {
    return root == NULL;
}

// Thêm một lô mới vào cây BST theo tiêu chí Hạn sử dụng (hanSuDung)
BSTBatchNode* BST_FEFO::insertRec(BSTBatchNode* node, const LoThuoc& lo) {
    if (node == NULL) {
        return new BSTBatchNode(lo);
    }

    // Khóa so sánh là hanSuDung: Hạn gần hơn rẽ trái, xa hơn hoặc bằng rẽ phải
    if (lo.getHanSuDung() < node->data.getHanSuDung()) {
        node->left = insertRec(node->left, lo);
    } else {
        node->right = insertRec(node->right, lo);
    }

    return node;
}

void BST_FEFO::insert(const LoThuoc& lo) {
    root = insertRec(root, lo);
    soNode++;
}

// Thuật toán cốt lõi: Tìm và Xóa Node Trái Nhất (Leftmost Node)
// Trả về con trỏ gốc mới của cây con sau khi xóa node nhỏ nhất
BSTBatchNode* BST_FEFO::extractMinRec(BSTBatchNode* node, LoThuoc& minLo) {
    if (node == NULL) {
        return NULL;
    }

    // Nếu không còn node con bên trái -> Chính node này là Node Trái Nhất (Hạn sớm nhất)
    if (node->left == NULL) {
        minLo = node->data;                 // Lấy dữ liệu lô thuốc
        BSTBatchNode* rightChild = node->right; // Giữ lại cây con phải (nếu có)
        delete node;                        // Giải phóng node khỏi bộ nhớ
        return rightChild;                  // Nối cây con phải vào vị trí vừa xóa
    }

    // Nếu vẫn còn nhánh trái, tiếp tục rẽ trái đệ quy
    node->left = extractMinRec(node->left, minLo);
    return node;
}

LoThuoc BST_FEFO::extractMin() {
    if (isEmpty()) {
        return LoThuoc(); // Trả về đối tượng mặc định nếu cây rỗng
    }
    LoThuoc minLo;
    root = extractMinRec(root, minLo);
    soNode--;
    return minLo;
}

// Xem thông tin lô thuốc có hạn sớm nhất mà không xóa khỏi cây
LoThuoc BST_FEFO::peekMin() const {
    if (isEmpty()) {
        return LoThuoc();
    }
    BSTBatchNode* curr = root;
    while (curr->left != NULL) {
        curr = curr->left;
    }
    return curr->data;
}

// Tính tổng tồn kho của toàn bộ các lô trong cây
int BST_FEFO::tinhTongTonKhoRec(BSTBatchNode* node) const {
    if (node == NULL) return 0;
    return node->data.getSoLuongTon() + tinhTongTonKhoRec(node->left) + tinhTongTonKhoRec(node->right);
}

int BST_FEFO::tinhTongTonKho() const {
    return tinhTongTonKhoRec(root);
}

// Các lô có hạn <= ngày hiện tại là đã hết hạn. Vì cây sắp theo hạn, nếu một node đã hết hạn
// thì toàn bộ cây con trái của nó cũng đã hết hạn -> chỉ cần xét tiếp nhánh phải.
BSTBatchNode* BST_FEFO::extractMinConHanRec(BSTBatchNode* node, const NgayThang& ngay, LoThuoc& out, bool& timThay) {
    if (node == NULL) {
        return NULL;
    }

    if (node->data.daHetHan(ngay)) {
        node->right = extractMinConHanRec(node->right, ngay, out, timThay);
        return node;
    }

    // Node còn hạn: thử nhánh trái trước (có thể còn lô còn hạn sớm hơn)
    node->left = extractMinConHanRec(node->left, ngay, out, timThay);
    if (timThay) {
        return node;
    }

    // Nhánh trái không có lô còn hạn -> node này là lô còn hạn sớm nhất
    out = node->data;
    timThay = true;
    BSTBatchNode* rightChild = node->right;
    delete node;
    return rightChild;
}

LoThuoc BST_FEFO::extractMinConHan(const NgayThang& ngay, bool& timThay) {
    timThay = false;
    LoThuoc lo;
    root = extractMinConHanRec(root, ngay, lo, timThay);
    if (timThay) soNode--;
    return lo;
}

int BST_FEFO::tinhTongTonKhoConHanRec(BSTBatchNode* node, const NgayThang& ngay) const {
    if (node == NULL) return 0;
    int tong = tinhTongTonKhoConHanRec(node->left, ngay) + tinhTongTonKhoConHanRec(node->right, ngay);
    if (!node->data.daHetHan(ngay)) {
        tong += node->data.getSoLuongTon();
    }
    return tong;
}

int BST_FEFO::tinhTongTonKhoConHan(const NgayThang& ngay) const {
    return tinhTongTonKhoConHanRec(root, ngay);
}

// Duyệt giữa (trái - gốc - phải): với BST theo hạn dùng sẽ cho danh sách lô tăng dần theo hạn
int BST_FEFO::demSoLoRec(BSTBatchNode* node) const {
    if (node == NULL) return 0;
    return 1 + demSoLoRec(node->left) + demSoLoRec(node->right);
}

int BST_FEFO::demSoLo() const {
    return soNode;
}

void BST_FEFO::layDanhSachLoRec(BSTBatchNode* node, LoThuoc* ketQua, int& idx) const {
    if (node == NULL) return;
    layDanhSachLoRec(node->left, ketQua, idx);
    ketQua[idx++] = node->data;
    layDanhSachLoRec(node->right, ketQua, idx);
}

int BST_FEFO::layDanhSachLo(LoThuoc* ketQua) const {
    int idx = 0;
    layDanhSachLoRec(root, ketQua, idx);
    return idx;
}
