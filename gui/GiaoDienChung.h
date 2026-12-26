#pragma once
#include "raylib.h"
#include "QuanLyNhaThuoc.h"
#include "CTDL_HashMap.h"
#include "CTDL_DynamicArray.h"
#include <string>
#include <vector>
#include <iostream>
#include <algorithm>
#include <cstring>
#include <iomanip>
#include <fstream>
#include <sstream>
#include <cmath>
#include <ctime>
#include <cstdio>

using namespace std;

// Bảng màu chuẩn hiện đại (Phong cách Pharmacity & KiotViet)
const Color PMC_BLUE         = Color{0, 114, 188, 255};     // Xanh Pharmacity (#0072bc)
const Color PMC_BLUE_DARK    = Color{0, 80, 135, 255};      // Xanh đậm khi active tab
const Color PMC_BLUE_LIGHT   = Color{232, 244, 252, 255};   // Xanh nhạt header bảng
const Color PMC_GREEN        = Color{0, 168, 89, 255};      // Xanh lá Pharmacity đặc trưng (#00a859)
const Color PMC_GREEN_LIGHT  = Color{230, 252, 240, 255};   // Xanh lá nhạt badge
const Color PMC_BG           = Color{244, 246, 250, 255};   // Nền xám nhạt toàn ứng dụng
const Color PMC_PANEL        = WHITE;                       // Nền panel trắng
const Color PMC_BORDER       = Color{218, 226, 236, 255};   // Viền panel nhẹ
const Color PMC_ORANGE       = Color{255, 128, 0, 255};     // Cam nút thao tác (#ff8000)
const Color PMC_RED          = Color{225, 45, 45, 255};     // Đỏ cảnh báo cận hạn
const Color PMC_TEXT_DARK    = Color{30, 38, 50, 255};      // Chữ đen xám chính
const Color PMC_TEXT_MUTED   = Color{115, 128, 145, 255};   // Chữ phụ mờ
enum TrangHienTai {
    TRANG_KHO = 0,
    TRANG_BAN_HANG = 1,
    TRANG_CANH_BAO = 2,
    TRANG_BAO_CAO = 3
};

inline constexpr const char* FILE_THUOC = "data/thuoc.txt";
inline constexpr const char* FILE_LO = "data/lothuoc.txt";
inline constexpr const char* FILE_GIAO_DICH = "data/giaodich.txt";
inline constexpr const char* FILE_MAU_NHAP_LO = "data/mau_nhap_lo.txt";
inline constexpr const char* FILE_LICH_SU_GIA = "data/lichsugia.txt";
// ---------------- Ô nhập văn bản dùng chung ----------------
// Một bộ xử lý bàn phím duy nhất cho MỌI ô nhập (cả ô tìm kiếm ở trang Bán hàng lẫn các ô trong hộp thoại)
enum KieuO { O_CHU = 0, O_SO = 1, O_NGAY = 2, O_MA = 3, O_DUONG = 4, O_NHOM = 5, O_TV = 6, O_TIM = 7 };   // O_TV: chữ có Telex tiếng Việt

extern Font g_fontMain, g_fontBold;
extern bool g_khoaNenUI, g_oClickTrungO;
extern int g_oFocus;

NgayThang LayNgayHienTai();
string TrimStringUI(const string& str);
void XoaKyTuCuoiUTF8(string& s);
string DinhDangTien(long long tien);
void VeChu(const char* text, float x, float y, float fontSize, Color color, bool isBold = false);
float DoDoRongChu(const char* text, float fontSize, bool isBold = false);
void VeChuTuDongXuongDong(const string& text, float x, float y, float maxWidth,
                          float fontSize, Color color, bool isBold = false);
bool VeNut(Rectangle r, const char* text, Color bg, Color textCol, float fontSize = 13.0f, bool isBold = false);
string TenNhomHienThi(const string& nhom);
long long GiaBanLe(const Thuoc* t);
long long DonGiaDong(const Thuoc* t, bool lon);
string TenDonViDong(const Thuoc* t, bool lon);
int TongVienTrongGio(const DynamicArray<DongDonHang>& gio, const QuanLyNhaThuoc& app, const string& ma);
long long TongTienGio(const DynamicArray<DongDonHang>& gio, const QuanLyNhaThuoc& app);
bool KhopTuKhoa(const string& nguon, const string& hien, const string& tho);
bool TimLoTheoMa(const Thuoc* th, const string& maLo, LoThuoc& ketQua);
string DinhDangTienNgan(double v);
double SoDepLonHon(double v);
void VeThanhTruot(int id, Rectangle track, Rectangle vungCuon, int tong, int soHienThi, int& dau);
void NapFontThongMinh();
void NhapVaoO(string& s, int kieu, int maxLen);
string CatChuoiTheoRong(string s, float fontSize, float maxW, bool bold = false);
void VeO(int id, Rectangle r, string& text, const char* goiY, int kieu, int maxLen, bool coLoi = false);
void VeNutVoHieu(Rectangle r, const char* text);
void NhanTruong(const char* text, float x, float y);
bool BatDauBang(const string& s, const char* tienTo);
bool CungMa(const string& a, const string& b);
bool ParseSoNguyen(const string& str, long long& out, long long toiDa);
