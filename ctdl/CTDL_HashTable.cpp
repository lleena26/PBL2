#include "CTDL_HashTable.h"
#include "CTDL_HashMap.h"     // soNguyenToLonHon

// ==========================================
// Cài đặt Bảng Băm (Hash Table) với kỹ thuật
// Separate Chaining (Móc nối danh sách liên kết) + tự mở rộng
// ==========================================

HashTableThuoc::HashTableThuoc(int sizeBanDau) {
    tableSize = soNguyenToLonHon(sizeBanDau > 1 ? sizeBanDau : 2);
    soPhanTu = 0;
    table = new Thuoc*[tableSize];
    for (int i = 0; i < tableSize; ++i) {
        table[i] = NULL;
    }
}

HashTableThuoc::~HashTableThuoc() {
    // Giải phóng toàn bộ bộ nhớ của tất cả các node trong từng bucket
    for (int i = 0; i < tableSize; ++i) {
        Thuoc* curr = table[i];
        while (curr != NULL) {
            Thuoc* temp = curr;
            curr = curr->getNext();
            delete temp; // Giải phóng đối tượng Thuoc được cấp phát bằng new
        }
        table[i] = NULL;
    }
    delete[] table;
    table = NULL;
}

// Hàm băm Polynomial Rolling Hash sử dụng số nguyên tố 31
int HashTableThuoc::hashFunction(const string& key, int m) const {
    unsigned long long hash = 0;
    for (size_t i = 0; i < key.length(); ++i) {
        hash = (hash * 31 + (unsigned char)key[i]) % (unsigned long long)m;
    }
    return (int)hash;
}

// Mở rộng bảng: nối lại từng nút vào ô mới, không cấp phát/sao chép Thuoc
void HashTableThuoc::rehash(int sizeMoi) {
    Thuoc** bangMoi = new Thuoc*[sizeMoi];
    for (int i = 0; i < sizeMoi; ++i) bangMoi[i] = NULL;

    for (int i = 0; i < tableSize; ++i) {
        Thuoc* curr = table[i];
        while (curr != NULL) {
            Thuoc* tiep = curr->getNext();
            int idx = hashFunction(curr->getMaThuoc(), sizeMoi);
            curr->setNext(bangMoi[idx]);
            bangMoi[idx] = curr;
            curr = tiep;
        }
    }
    delete[] table;
    table = bangMoi;
    tableSize = sizeMoi;
}

// Thêm một loại thuốc mới vào bảng băm (O(1) trung bình)
void HashTableThuoc::insert(const Thuoc& thuoc) {
    // Kiểm tra xem đã tồn tại mã thuốc này chưa để tránh trùng lặp
    Thuoc* tonTai = search(thuoc.getMaThuoc());
    if (tonTai != NULL) {
        return; // Đã tồn tại mã thuốc, không chèn lại
    }

    // Hệ số tải > 0.75: mở rộng để danh sách trong mỗi ô luôn ngắn
    if (soPhanTu + 1 > tableSize * 3 / 4) {
        rehash(soNguyenToLonHon(tableSize * 2));
    }

    int idx = hashFunction(thuoc.getMaThuoc(), tableSize);
    Thuoc* newNode = new Thuoc(thuoc);

    // Chèn vào đầu danh sách liên kết tại bucket idx
    newNode->setNext(table[idx]);
    table[idx] = newNode;
    soPhanTu++;
}

// Tìm kiếm thuốc theo mã (O(1) trung bình)
Thuoc* HashTableThuoc::search(const string& maThuoc) const {
    int idx = hashFunction(maThuoc, tableSize);
    Thuoc* curr = table[idx];

    while (curr != NULL) {
        if (curr->getMaThuoc() == maThuoc) {
            return curr; // Tìm thấy
        }
        curr = curr->getNext();
    }

    return NULL; // Không tìm thấy
}

// Xóa một loại thuốc khỏi bảng băm
bool HashTableThuoc::remove(const string& maThuoc) {
    int idx = hashFunction(maThuoc, tableSize);
    Thuoc* curr = table[idx];
    Thuoc* prev = NULL;

    while (curr != NULL) {
        if (curr->getMaThuoc() == maThuoc) {
            if (prev == NULL) {
                // Xóa node đầu danh sách
                table[idx] = curr->getNext();
            } else {
                // Xóa node ở giữa hoặc cuối danh sách
                prev->setNext(curr->getNext());
            }
            delete curr; // Giải phóng bộ nhớ của thuốc
            soPhanTu--;
            return true;
        }
        prev = curr;
        curr = curr->getNext();
    }

    return false; // Không tìm thấy để xóa
}
