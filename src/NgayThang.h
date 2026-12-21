#ifndef NGAY_THANG_H
#define NGAY_THANG_H

#include <string>

// ==========================================
// File: NgayThang.h
// Cấu trúc đại diện cho ngày tháng và các toán tử bổ trợ
// ==========================================

struct NgayThang {
    int ngay;
    int thang;
    int nam;
    
    // Nạp chồng toán tử để so sánh ngày tháng (phục vụ cho Tree và Heap)
    bool operator>(const NgayThang& other) const; 
    bool operator<(const NgayThang& other) const;
    bool operator==(const NgayThang& other) const;
    bool operator<=(const NgayThang& other) const;
    bool operator>=(const NgayThang& other) const;

    // Hàm tiện ích cộng ngày (hỗ trợ tính ngày giới hạn trong Cảnh báo cận hạn)
    NgayThang congNgay(int soNgay) const;

    // Kiểm tra ngày có thật hay không (31/02, 0/0/0... đều không hợp lệ)
    bool hopLe() const;

    std::string toString() const;        // dd/mm/yyyy
    static NgayThang parse(const std::string& s);   // đọc dd/mm/yyyy; sai định dạng hoặc ngày không có thật -> {0,0,0}
    long long soNgayTuMoc() const;       // số ngày tính từ một mốc cố định: hiệu hai ngày = số ngày giữa chúng
    NgayThang congThang(int soThang) const;   // cộng/trừ tháng, ngày được cắt về cuối tháng nếu cần
};

#endif // NGAY_THANG_H
