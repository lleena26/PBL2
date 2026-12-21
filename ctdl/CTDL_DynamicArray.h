#ifndef CTDL_DYNAMIC_ARRAY_H
#define CTDL_DYNAMIC_ARRAY_H

// ==========================================
// File: CTDL_DynamicArray.h
// Mảng động TỰ CÀI ĐẶT dạng template: đầy thì tự nhân đôi dung lượng.
// Dùng chung cho: danh sách mã lô trong nút BST, mảng giao dịch, danh sách dòng lô lỗi, mảng thống kê...
// ==========================================

template <typename T>
class DynamicArray {
private:
    T* duLieu;
    int sucChua;
    int soPhanTu;

    void moRong() {
        int sucChuaMoi = sucChua * 2;
        T* mangMoi = new T[sucChuaMoi];
        for (int i = 0; i < soPhanTu; ++i) mangMoi[i] = duLieu[i];
        delete[] duLieu;
        duLieu = mangMoi;
        sucChua = sucChuaMoi;
    }

public:
    explicit DynamicArray(int sucChuaBanDau = 4) {
        sucChua = (sucChuaBanDau > 0) ? sucChuaBanDau : 4;
        soPhanTu = 0;
        duLieu = new T[sucChua];
    }

    // Sao chép sâu (rule of three)
    DynamicArray(const DynamicArray& khac) {
        sucChua = khac.sucChua;
        soPhanTu = khac.soPhanTu;
        duLieu = new T[sucChua];
        for (int i = 0; i < soPhanTu; ++i) duLieu[i] = khac.duLieu[i];
    }

    DynamicArray& operator=(const DynamicArray& khac) {
        if (this == &khac) return *this;
        T* mangMoi = new T[khac.sucChua];
        for (int i = 0; i < khac.soPhanTu; ++i) mangMoi[i] = khac.duLieu[i];
        delete[] duLieu;
        duLieu = mangMoi;
        sucChua = khac.sucChua;
        soPhanTu = khac.soPhanTu;
        return *this;
    }

    ~DynamicArray() {
        delete[] duLieu;
        duLieu = 0;
    }

    void push(const T& x) {
        if (soPhanTu >= sucChua) moRong();
        duLieu[soPhanTu++] = x;
    }

    // Xóa phần tử thứ i, dồn các phần tử phía sau lên
    void removeAt(int i) {
        if (i < 0 || i >= soPhanTu) return;
        for (int k = i; k < soPhanTu - 1; ++k) duLieu[k] = duLieu[k + 1];
        soPhanTu--;
    }

    void clear() { soPhanTu = 0; }
    int size() const { return soPhanTu; }
    bool empty() const { return soPhanTu == 0; }

    T& operator[](int i) { return duLieu[i]; }
    const T& operator[](int i) const { return duLieu[i]; }
    T* data() { return duLieu; }
    const T* data() const { return duLieu; }
};

#endif // CTDL_DYNAMIC_ARRAY_H
