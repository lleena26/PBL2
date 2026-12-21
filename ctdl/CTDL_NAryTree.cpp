#include "CTDL_NAryTree.h"
#include <iostream>

// ==========================================
// Cài đặt Cây tổng quát N-ary Tree với biểu diễn
// FirstChild - NextSibling (Con đầu tiên - Anh em kế)
// ==========================================

TreeNode::TreeNode(const string& ten, bool leaf) {
    tenPhanLoai = ten;
    isLeaf = leaf;
    tongTonKho = 0;
    firstChild = NULL;
    nextSibling = NULL;
}

DanhMucTree::DanhMucTree() {
    root = NULL;
}

DanhMucTree::~DanhMucTree() {
    clearRec(root);
    root = NULL;
}

// Giải phóng bộ nhớ toàn bộ cây đệ quy
void DanhMucTree::clearRec(TreeNode* node) {
    if (node != NULL) {
        clearRec(node->firstChild);
        clearRec(node->nextSibling);
        delete node;
    }
}

// Tìm kiếm node theo tên phân loại hoặc mã thuốc
TreeNode* DanhMucTree::searchNodeRec(TreeNode* node, const string& ten) {
    if (node == NULL) {
        return NULL;
    }

    if (node->tenPhanLoai == ten) {
        return node;
    }

    // Tìm kiếm trong các con trước
    TreeNode* found = searchNodeRec(node->firstChild, ten);
    if (found != NULL) {
        return found;
    }

    // Sau đó tìm trong các anh em cùng cấp
    return searchNodeRec(node->nextSibling, ten);
}

// Thêm một node mới làm con của parentName
bool DanhMucTree::insert(const string& parentName, const string& newName, bool isLeaf) {
    // Nếu cây chưa có gốc, node đầu tiên sẽ là Root (Ví dụ: "KhoTong")
    if (root == NULL) {
        root = new TreeNode(newName, isLeaf);
        return true;
    }

    TreeNode* parent = searchNodeRec(root, parentName);
    if (parent == NULL) {
        return false; // Không tìm thấy node cha
    }

    // Node lá không được có con
    if (parent->isLeaf) {
        return false;
    }

    TreeNode* newNode = new TreeNode(newName, isLeaf);

    if (parent->firstChild == NULL) {
        parent->firstChild = newNode;
    } else {
        // Duyệt đến con cuối cùng trong danh sách anh em
        TreeNode* curr = parent->firstChild;
        while (curr->nextSibling != NULL) {
            curr = curr->nextSibling;
        }
        curr->nextSibling = newNode;
    }

    return true;
}

// Thuật toán đệ quy Hậu tự (Post-order):
// Tính toán và tích lũy số lượng tồn kho từ các node lá ngược lên cha
int DanhMucTree::tinhTongTonKhoRec(TreeNode* node) {
    if (node == NULL) {
        return 0;
    }

    // Nếu là Node lá (mã thuốc), giá trị tồn kho đã được đồng bộ từ Thuoc
    if (node->isLeaf) {
        return node->tongTonKho;
    }

    // Nếu là Node danh mục/nhóm hàng, cộng dồn từ tất cả các con
    int sum = 0;
    TreeNode* child = node->firstChild;
    while (child != NULL) {
        sum += tinhTongTonKhoRec(child);
        child = child->nextSibling;
    }

    node->tongTonKho = sum; // Lưu kết quả cộng dồn vào node hiện tại
    return sum;
}

int DanhMucTree::capNhatTonKho() {
    if (root == NULL) return 0;
    return tinhTongTonKhoRec(root);
}

// Cập nhật số lượng tồn kho cho node lá (mã thuốc)
bool DanhMucTree::capNhatTonKhoNodeLa(const string& tenLeaf, int tonKho) {
    TreeNode* node = searchNodeRec(root, tenLeaf);
    if (node != NULL && node->isLeaf) {
        node->tongTonKho = tonKho;
        return true;
    }
    return false;
}

// Xem tồn kho của một node cụ thể (nhóm hàng hoặc mã thuốc)
int DanhMucTree::xemTonKhoNode(const string& ten) const {
    TreeNode* node = const_cast<DanhMucTree*>(this)->searchNodeRec(root, ten);
    if (node != NULL) {
        return node->tongTonKho;
    }
    return 0;
}

