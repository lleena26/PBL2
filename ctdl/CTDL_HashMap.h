#ifndef CTDL_HASH_MAP_H
#define CTDL_HASH_MAP_H

#include <string>

using namespace std;

// ==========================================
// File: CTDL_HashMap.h
// Bảng băm TỰ CÀI ĐẶT dạng template (khóa chuỗi, giá trị V), móc nối (separate chaining),
// tự mở rộng (rehash) khi hệ số tải vượt 0.75.
// Dùng cho: gom doanh thu theo mã thuốc O(n), tập mã lô để kiểm tra trùng O(1).
// ==========================================

// Số nguyên tố nhỏ nhất > n (để bảng băm phân tán tốt)
inline int soNguyenToLonHon(int n) {
    int x = (n < 2) ? 2 : n + 1;
    while (true) {
        bool nguyenTo = true;
        for (int d = 2; (long long)d * d <= x; ++d) {
            if (x % d == 0) { nguyenTo = false; break; }
        }
        if (nguyenTo) return x;
        ++x;
    }
}

template <typename V>
class HashMapString {
private:
    struct Node {
        string khoa;
        V giaTri;
        Node* tiep;
        Node(const string& k, const V& v) : khoa(k), giaTri(v), tiep(0) {}
    };

    Node** bang;
    int kichThuoc;
    int soPhanTu;

    static int bam(const string& khoa, int m) {
        unsigned long long h = 0;
        for (size_t i = 0; i < khoa.size(); ++i) {
            h = (h * 31 + (unsigned char)khoa[i]) % (unsigned long long)m;
        }
        return (int)h;
    }

    void rehash(int kichThuocMoi) {
        Node** bangMoi = new Node*[kichThuocMoi];
        for (int i = 0; i < kichThuocMoi; ++i) bangMoi[i] = 0;
        for (int i = 0; i < kichThuoc; ++i) {
            Node* cur = bang[i];
            while (cur != 0) {
                Node* tiep = cur->tiep;
                int idx = bam(cur->khoa, kichThuocMoi);
                cur->tiep = bangMoi[idx];
                bangMoi[idx] = cur;
                cur = tiep;
            }
        }
        delete[] bang;
        bang = bangMoi;
        kichThuoc = kichThuocMoi;
    }

    // Không cho sao chép (giữ con trỏ thô)
    HashMapString(const HashMapString&);
    HashMapString& operator=(const HashMapString&);

public:
    explicit HashMapString(int kichThuocBanDau = 53) {
        kichThuoc = soNguyenToLonHon(kichThuocBanDau > 1 ? kichThuocBanDau : 2);
        soPhanTu = 0;
        bang = new Node*[kichThuoc];
        for (int i = 0; i < kichThuoc; ++i) bang[i] = 0;
    }

    ~HashMapString() {
        clear();
        delete[] bang;
    }

    // Xóa mọi phần tử (giữ nguyên kích thước bảng)
    void clear() {
        for (int i = 0; i < kichThuoc; ++i) {
            Node* cur = bang[i];
            while (cur != 0) {
                Node* tiep = cur->tiep;
                delete cur;
                cur = tiep;
            }
            bang[i] = 0;
        }
        soPhanTu = 0;
    }

    // Trả về con trỏ tới giá trị, hoặc NULL nếu không có khóa
    V* find(const string& khoa) const {
        Node* cur = bang[bam(khoa, kichThuoc)];
        while (cur != 0) {
            if (cur->khoa == khoa) return &cur->giaTri;
            cur = cur->tiep;
        }
        return 0;
    }

    bool contains(const string& khoa) const { return find(khoa) != 0; }

    // Thêm mới hoặc ghi đè. Trả về true nếu là khóa mới
    bool put(const string& khoa, const V& giaTri) {
        V* daCo = find(khoa);
        if (daCo != 0) {
            *daCo = giaTri;
            return false;
        }
        if (soPhanTu + 1 > kichThuoc * 3 / 4) rehash(soNguyenToLonHon(kichThuoc * 2));
        int idx = bam(khoa, kichThuoc);
        Node* moi = new Node(khoa, giaTri);
        moi->tiep = bang[idx];
        bang[idx] = moi;
        soPhanTu++;
        return true;
    }

    int size() const { return soPhanTu; }
    int soOBang() const { return kichThuoc; }
};

#endif // CTDL_HASH_MAP_H
