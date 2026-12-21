#ifndef CTDL_N_ARY_TREE_H
#define CTDL_N_ARY_TREE_H

#include <string>

using namespace std;

// ==========================================
// File: CTDL_NAryTree.h
// Cấu trúc Cây tổng quát TỰ CÀI ĐẶT
// Dùng để quản lý Phân loại thuốc (Nhóm hàng -> Phân loại -> Thuốc)
// ==========================================

struct TreeNode {
    string tenPhanLoai;
    bool isLeaf;            // true nếu là mã thuốc, false nếu là danh mục
    int tongTonKho;         // Lưu giá trị cộng dồn
    
    TreeNode* firstChild;   // Con trỏ trỏ tới con đầu tiên
    TreeNode* nextSibling;  // Con trỏ trỏ tới anh em kế tiếp

    TreeNode(const string& ten, bool leaf = false);
};

class DanhMucTree {
private:
    TreeNode* root;

    // Hàm đệ quy duyệt Hậu tự (Post-order) để tính tổng tồn kho
    int tinhTongTonKhoRec(TreeNode* node);
    TreeNode* searchNodeRec(TreeNode* node, const string& ten);
    void clearRec(TreeNode* node);

public:
    DanhMucTree();
    ~DanhMucTree();

    // Thêm một node mới làm con của parentNode
    bool insert(const string& parentName, const string& newName, bool isLeaf = false);
    
    // Cập nhật và trả về tổng tồn kho của toàn bộ cây / nhóm
    int capNhatTonKho();

    // Cập nhật tồn kho cho node lá (mã thuốc)
    bool capNhatTonKhoNodeLa(const string& tenLeaf, int tonKho);

    // Lấy tồn kho của một node (nhóm hoặc mã thuốc)
    int xemTonKhoNode(const string& ten) const;
};

#endif // CTDL_N_ARY_TREE_H
