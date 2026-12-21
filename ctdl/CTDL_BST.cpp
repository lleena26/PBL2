#include "CTDL_BST.h"
#include <iostream>

// ==========================================
// Cài đặt BSTNode: Node lưu trữ Ngày hết hạn
// và mảng động các mã lô hết hạn vào ngày đó
// ==========================================

BSTNode::BSTNode(NgayThang hsd) : hanSuDung(hsd), left(NULL), right(NULL) {
    // danhSachMaLo tự khởi tạo (DynamicArray), tự giải phóng khi node bị xóa
}

void BSTNode::addMaLo(const string& maLo) {
    danhSachMaLo.push(maLo);
}

bool BSTNode::removeMaLo(const string& maLo) {
    for (int i = 0; i < danhSachMaLo.size(); ++i) {
        if (danhSachMaLo[i] == maLo) {
            danhSachMaLo.removeAt(i);
            return true;
        }
    }
    return false;
}

// ==========================================
// Cài đặt BSTCanhBaoHan: Cây BST quản lý
// cảnh báo cận hạn toàn bộ hệ thống
// ==========================================

BSTCanhBaoHan::BSTCanhBaoHan() {
    root = NULL;
}

BSTCanhBaoHan::~BSTCanhBaoHan() {
    clearRec(root);
    root = NULL;
}

void BSTCanhBaoHan::clearRec(BSTNode* node) {
    if (node != NULL) {
        clearRec(node->left);
        clearRec(node->right);
        delete node; // DynamicArray trong node tự giải phóng
    }
}

// Thêm mã lô vào cây BST theo khóa Hạn Sử Dụng
BSTNode* BSTCanhBaoHan::insertRec(BSTNode* node, NgayThang hsd, const string& maLo) {
    if (node == NULL) {
        BSTNode* newNode = new BSTNode(hsd);
        newNode->addMaLo(maLo);
        return newNode;
    }

    if (hsd == node->hanSuDung) {
        // Cùng ngày hết hạn -> Lưu thêm mã lô vào mảng động của node này
        node->addMaLo(maLo);
    } else if (hsd < node->hanSuDung) {
        node->left = insertRec(node->left, hsd, maLo);
    } else {
        node->right = insertRec(node->right, hsd, maLo);
    }

    return node;
}

void BSTCanhBaoHan::insert(NgayThang hsd, const string& maLo) {
    root = insertRec(root, hsd, maLo);
}

// Thuật toán Range Search trên BST: Tìm tất cả các lô nằm trong khoảng [fromDate, toDate]
void BSTCanhBaoHan::rangeSearchRec(BSTNode* node, NgayThang fromDate, NgayThang toDate, string* ketQua, int& count) const {
    if (node == NULL) {
        return;
    }

    // Nhánh trái có thể chứa hạn nằm trong khoảng
    if (fromDate < node->hanSuDung) {
        rangeSearchRec(node->left, fromDate, toDate, ketQua, count);
    }

    // Node hiện tại nằm trong khoảng cần tìm
    if (fromDate <= node->hanSuDung && node->hanSuDung <= toDate) {
        for (int i = 0; i < node->soMaLo(); ++i) {
            ketQua[count++] = node->danhSachMaLo[i];
        }
    }

    // Nhánh phải có thể chứa hạn nằm trong khoảng
    if (node->hanSuDung < toDate) {
        rangeSearchRec(node->right, fromDate, toDate, ketQua, count);
    }
}

int BSTCanhBaoHan::quetThuocCanHan(NgayThang ngayHienTai, NgayThang ngayGioiHan, string* ketQua) const {
    int count = 0;
    rangeSearchRec(root, ngayHienTai, ngayGioiHan, ketQua, count);
    return count;
}

// Đếm số mã lô trong khoảng [fromDate, toDate] (cùng cách duyệt với Range Search)
int BSTCanhBaoHan::demTrongKhoangRec(BSTNode* node, NgayThang fromDate, NgayThang toDate) const {
    if (node == NULL) return 0;
    int dem = 0;
    if (fromDate < node->hanSuDung) {
        dem += demTrongKhoangRec(node->left, fromDate, toDate);
    }
    if (fromDate <= node->hanSuDung && node->hanSuDung <= toDate) {
        dem += node->soMaLo();
    }
    if (node->hanSuDung < toDate) {
        dem += demTrongKhoangRec(node->right, fromDate, toDate);
    }
    return dem;
}

int BSTCanhBaoHan::demTrongKhoang(NgayThang fromDate, NgayThang toDate) const {
    return demTrongKhoangRec(root, fromDate, toDate);
}

// Tìm node có khóa nhỏ nhất trong cây con (phục vụ xóa node có 2 con)
BSTNode* BSTCanhBaoHan::findMin(BSTNode* node) const {
    while (node != NULL && node->left != NULL) {
        node = node->left;
    }
    return node;
}

// Xóa một node khỏi cây BST theo khóa hạn sử dụng (hsd)
BSTNode* BSTCanhBaoHan::deleteNodeRec(BSTNode* node, NgayThang hsd) {
    if (node == NULL) return NULL;

    if (hsd < node->hanSuDung) {
        node->left = deleteNodeRec(node->left, hsd);
    } else if (node->hanSuDung < hsd) {
        node->right = deleteNodeRec(node->right, hsd);
    } else {
        // Tìm thấy node cần xóa
        // Trường hợp 0 hoặc 1 con
        if (node->left == NULL) {
            BSTNode* temp = node->right;
            delete node;
            return temp;
        } else if (node->right == NULL) {
            BSTNode* temp = node->left;
            delete node;
            return temp;
        }

        // Trường hợp 2 con: tìm node nhỏ nhất bên cây con phải
        BSTNode* minRight = findMin(node->right);

        // Sao chép dữ liệu từ minRight sang node hiện tại (DynamicArray sao chép sâu)
        node->hanSuDung = minRight->hanSuDung;
        node->danhSachMaLo = minRight->danhSachMaLo;

        // Xóa node minRight khỏi cây con phải
        node->right = deleteNodeRec(node->right, minRight->hanSuDung);
    }
    return node;
}

// Đệ quy tìm node có hạn sử dụng hsd và xóa mã lô tương ứng
BSTNode* BSTCanhBaoHan::xoaMaLoRec(BSTNode* node, NgayThang hsd, const string& maLo, bool& daXoa) {
    if (node == NULL) return NULL;

    if (hsd < node->hanSuDung) {
        node->left = xoaMaLoRec(node->left, hsd, maLo, daXoa);
    } else if (node->hanSuDung < hsd) {
        node->right = xoaMaLoRec(node->right, hsd, maLo, daXoa);
    } else {
        // Tìm thấy node có cùng HSD
        daXoa = node->removeMaLo(maLo);
        // Nếu sau khi xóa mã lô này, node không còn mã lô nào thì xóa luôn node khỏi cây BST
        if (node->soMaLo() == 0) {
            return deleteNodeRec(node, hsd);
        }
    }
    return node;
}

bool BSTCanhBaoHan::xoaMaLo(NgayThang hsd, const string& maLo) {
    bool daXoa = false;
    root = xoaMaLoRec(root, hsd, maLo, daXoa);
    return daXoa;
}
