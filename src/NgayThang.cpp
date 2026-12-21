#include "NgayThang.h"
#include <cstdio>
#include <sstream>

// ==========================================
// Cài đặt các toán tử so sánh cho NgayThang
// ==========================================

bool NgayThang::operator<(const NgayThang& other) const {
    if (nam != other.nam) return nam < other.nam;
    if (thang != other.thang) return thang < other.thang;
    return ngay < other.ngay;
}

bool NgayThang::operator>(const NgayThang& other) const {
    return other < *this;
}

bool NgayThang::operator==(const NgayThang& other) const {
    return (nam == other.nam && thang == other.thang && ngay == other.ngay);
}

bool NgayThang::operator<=(const NgayThang& other) const {
    return !(*this > other);
}

bool NgayThang::operator>=(const NgayThang& other) const {
    return !(*this < other);
}

// Hàm hỗ trợ kiểm tra năm nhuận
static bool laNamNhuan(int nam) {
    return (nam % 4 == 0 && nam % 100 != 0) || (nam % 400 == 0);
}

// Hàm lấy số ngày tối đa của một tháng
static int soNgayTrongThang(int thang, int nam) {
    static const int days[] = { 0, 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
    if (thang == 2 && laNamNhuan(nam)) return 29;
    if (thang >= 1 && thang <= 12) return days[thang];
    return 30;
}

// Cộng thêm một số ngày vào đối tượng hiện tại
NgayThang NgayThang::congNgay(int soNgay) const {
    NgayThang kq = *this;
    kq.ngay += soNgay;
    while (true) {
        int maxDays = soNgayTrongThang(kq.thang, kq.nam);
        if (kq.ngay <= maxDays) break;
        kq.ngay -= maxDays;
        kq.thang++;
        if (kq.thang > 12) {
            kq.thang = 1;
            kq.nam++;
        }
    }
    return kq;
}

// Kiểm tra ngày tháng có hợp lệ (đúng số ngày của tháng, kể cả năm nhuận)
bool NgayThang::hopLe() const {
    if (nam < 1900 || nam > 2200) return false;
    if (thang < 1 || thang > 12) return false;
    return ngay >= 1 && ngay <= soNgayTrongThang(thang, nam);
}

std::string NgayThang::toString() const {
    char buf[32];
    snprintf(buf, sizeof(buf), "%02d/%02d/%04d", ngay, thang, nam);
    return std::string(buf);
}

// Thuật toán "days from civil": số ngày kể từ 01/01/1970 (có thể âm)
long long NgayThang::soNgayTuMoc() const {
    int y = nam;
    int m = thang;
    if (m <= 2) y -= 1;
    long long era = (y >= 0 ? y : y - 399) / 400;
    long long yoe = y - era * 400;
    long long doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + ngay - 1;
    long long doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    return era * 146097 + doe - 719468;
}

NgayThang NgayThang::congThang(int soThang) const {
    NgayThang kq = *this;
    int tong = nam * 12 + (thang - 1) + soThang;
    kq.nam = tong / 12;
    kq.thang = tong % 12 + 1;
    int toiDa = soNgayTrongThang(kq.thang, kq.nam);
    if (kq.ngay > toiDa) kq.ngay = toiDa;
    return kq;
}

NgayThang NgayThang::parse(const std::string& str) {
    NgayThang loi = {0, 0, 0};
    NgayThang nt = {0, 0, 0};
    // cắt khoảng trắng hai đầu
    size_t a = str.find_first_not_of(" \t\r\n");
    if (a == std::string::npos) return loi;
    size_t b = str.find_last_not_of(" \t\r\n");
    std::stringstream ss(str.substr(a, b - a + 1));
    char c1 = 0, c2 = 0;
    if (!(ss >> nt.ngay >> c1 >> nt.thang >> c2 >> nt.nam)) return loi;
    if (c1 != '/' || c2 != '/') return loi;
    if (!nt.hopLe()) return loi;
    return nt;
}
