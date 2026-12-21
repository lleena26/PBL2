#ifndef CTDL_HASH_TABLE_H
#define CTDL_HASH_TABLE_H

#include <string>
#include "Thuoc.h"

using namespace std;

// ==========================================
// File: CTDL_HashTable.h
// Cấu trúc dữ liệu Bảng Băm TỰ CÀI ĐẶT (Separate Chaining)
// Dùng để tra cứu nhanh thông tin Thuốc O(1) theo MÃ THUỐC.
// Hai mã khác nhau băm trùng ô -> nằm chung một danh sách liên kết (con trỏ next nằm trong Thuoc),
// tra cứu luôn so sánh nguyên chuỗi mã nên không bao giờ lấy nhầm.
// Bảng tự mở rộng (rehash) khi hệ số tải > 0.75: các nút Thuoc được nối lại, KHÔNG sao chép nên
// con trỏ Thuoc* đã lấy ra vẫn hợp lệ.
// ==========================================

class HashTableThuoc {
private:
    Thuoc** table;          // Mảng các con trỏ (mảng các danh sách liên kết)
    int tableSize;          // Số ô hiện tại (số nguyên tố)
    int soPhanTu;           // Số thuốc đang chứa

    int hashFunction(const string& key, int m) const;
    void rehash(int sizeMoi);

    // Giữ con trỏ thô nên không cho sao chép
    HashTableThuoc(const HashTableThuoc&);
    HashTableThuoc& operator=(const HashTableThuoc&);

public:
    explicit HashTableThuoc(int sizeBanDau = 101);
    ~HashTableThuoc();

    void insert(const Thuoc& thuoc);
    Thuoc* search(const string& maThuoc) const;      // Trả về con trỏ tới Thuốc nếu tìm thấy, ngược lại NULL
    bool remove(const string& maThuoc);

    // Hỗ trợ duyệt toàn bộ bảng băm (phục vụ đồng bộ dữ liệu sang cây danh mục / báo cáo / giao diện)
    int getTableSize() const { return tableSize; }
    int getSoPhanTu() const { return soPhanTu; }
    Thuoc* getBucket(int index) const { return (index >= 0 && index < tableSize) ? table[index] : NULL; }
};

#endif // CTDL_HASH_TABLE_H
