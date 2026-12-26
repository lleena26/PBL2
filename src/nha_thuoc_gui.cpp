// ==============================================================================
// File: src/nha_thuoc_gui.cpp
// PHẦN MỀM PBL PHARMACITY - QUẢN LÝ NHÀ THUỐC GPP
// Giao diện raylib (immediate mode) chỉ là LỚP HIỂN THỊ của controller QuanLyNhaThuoc:
// - Không có kiểu dữ liệu riêng cho thuốc/lô/giao dịch/báo cáo: dùng thẳng Thuoc, LoThuoc, ThongKeThuoc, DongDonHang.
// - Mọi thay đổi dữ liệu (bán hàng, nhập lô, thêm thuốc) đi qua controller và các cấu trúc dữ liệu tự cài đặt;
//   controller cũng là nơi đọc/ghi thuoc.txt, lothuoc.txt, giaodich.txt.
// - Giao diện chỉ giữ trạng thái thao tác + bộ nhớ đệm truy vấn, tự làm mới khi controller đổi phienBan().
// ==============================================================================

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

// ---------------- CẤU HÌNH NGÀY LÀM VIỆC ----------------
// true : dùng ngày của hệ thống (đúng cho dùng thật).
// false: dùng NGAY_CO_DINH (tiện khi chạy dữ liệu mẫu cũ để lô không bị coi là hết hạn).
const bool DUNG_NGAY_HE_THONG = true;
const NgayThang NGAY_CO_DINH = {22, 10, 2026};
static NgayThang LayNgayHienTai() {
    if (!DUNG_NGAY_HE_THONG) return NGAY_CO_DINH;
    time_t t = time(NULL);
    tm* lt = localtime(&t);
    if (lt == NULL) return NGAY_CO_DINH;
    NgayThang n = {lt->tm_mday, lt->tm_mon + 1, lt->tm_year + 1900};
    return n;
}

// true khi hộp thoại Nhập kho đang mở: mọi nút phía sau bị vô hiệu hóa (không bấm xuyên qua)
static bool g_khoaNenUI = false;

enum TrangHienTai {
    TRANG_KHO = 0,
    TRANG_BAN_HANG = 1,
    TRANG_CANH_BAO = 2,
    TRANG_BAO_CAO = 3
};

// Biến Font toàn cục
Font g_fontMain;
Font g_fontBold;
string g_tenFontHienTai = "Hệ Thống";

// Tiện ích cắt chuỗi
static string TrimStringUI(const string& str) {
    size_t first = str.find_first_not_of(" \t\r\n");
    if (first == string::npos) return "";
    size_t last = str.find_last_not_of(" \t\r\n");
    return str.substr(first, (last - first + 1));
}

// Xóa đúng 1 ký tự UTF-8 (chuẩn xác cho cả ký tự tiếng Việt có dấu 2-3 bytes)
void XoaKyTuCuoiUTF8(string& s) {
    if (s.empty()) return;
    while (!s.empty()) {
        unsigned char c = (unsigned char)s.back();
        s.pop_back();
        // Dừng lại khi gặp byte đầu (không phải continuation byte 10xxxxxx)
        if ((c & 0xC0) != 0x80) break;
    }
}

// Bỏ dấu tiếng Việt và đưa về chữ thường để tìm kiếm thông minh
string BoDauVaThuong(const string& str) {
    string res = "";
    int len = (int)str.length();
    for (int i = 0; i < len; ) {
        int bytes = 0;
        int cp = GetCodepointNext(&str[i], &bytes);
        if (bytes <= 0) break;
        i += bytes;

        switch (cp) {
            // A
            case 0x00C0: case 0x00C1: case 0x00C2: case 0x00C3: case 0x00E0: case 0x00E1: case 0x00E2: case 0x00E3:
            case 0x0102: case 0x0103: case 0x1EA0: case 0x1EA1: case 0x1EA2: case 0x1EA3: case 0x1EA4: case 0x1EA5:
            case 0x1EA6: case 0x1EA7: case 0x1EA8: case 0x1EA9: case 0x1EAA: case 0x1EAB: case 0x1EAC: case 0x1EAD:
            case 0x1EAE: case 0x1EAF: case 0x1EB0: case 0x1EB1: case 0x1EB2: case 0x1EB3: case 0x1EB4: case 0x1EB5:
            case 0x1EB6: case 0x1EB7: case 'A': case 'a':
                res += 'a'; break;

            // E
            case 0x00C8: case 0x00C9: case 0x00CA: case 0x00EB: case 0x00E8: case 0x00E9: case 0x00EA:
            case 0x1EB8: case 0x1EB9: case 0x1EBA: case 0x1EBB: case 0x1EBC: case 0x1EBD: case 0x1EBE: case 0x1EBF:
            case 0x1EC0: case 0x1EC1: case 0x1EC2: case 0x1EC3: case 0x1EC4: case 0x1EC5: case 0x1EC6: case 0x1EC7:
            case 'E': case 'e':
                res += 'e'; break;

            // I
            case 0x00CC: case 0x00CD: case 0x00EC: case 0x00ED: case 0x0128: case 0x0129:
            case 0x1EC8: case 0x1EC9: case 0x1ECA: case 0x1ECB: case 'I': case 'i':
                res += 'i'; break;

            // O
            case 0x00D2: case 0x00D3: case 0x00D4: case 0x00D5: case 0x00F2: case 0x00F3: case 0x00F4: case 0x00F5:
            case 0x01A0: case 0x01A1: case 0x1ECC: case 0x1ECD: case 0x1ECE: case 0x1ECF: case 0x1ED0: case 0x1ED1:
            case 0x1ED2: case 0x1ED3: case 0x1ED4: case 0x1ED5: case 0x1ED6: case 0x1ED7: case 0x1ED8: case 0x1ED9:
            case 0x1EDA: case 0x1EDB: case 0x1EDC: case 0x1EDD: case 0x1EDE: case 0x1EDF: case 0x1EE0: case 0x1EE1:
            case 0x1EE2: case 0x1EE3: case 'O': case 'o':
                res += 'o'; break;

            // U
            case 0x00D9: case 0x00DA: case 0x00F9: case 0x00FA: case 0x0168: case 0x0169: case 0x01AF: case 0x01B0:
            case 0x1EE4: case 0x1EE5: case 0x1EE6: case 0x1EE7: case 0x1EE8: case 0x1EE9: case 0x1EEA: case 0x1EEB:
            case 0x1EEC: case 0x1EED: case 0x1EEE: case 0x1EEF: case 0x1EF0: case 0x1EF1: case 'U': case 'u':
                res += 'u'; break;

            // Y
            case 0x00DD: case 0x00FD: case 0x1EF2: case 0x1EF3: case 0x1EF4: case 0x1EF5: case 0x1EF6: case 0x1EF7:
            case 0x1EF8: case 0x1EF9: case 'Y': case 'y':
                res += 'y'; break;

            // D
            case 0x0110: case 0x0111: case 'D': case 'd':
                res += 'd'; break;

            default:
                if (cp >= 32 && cp <= 126) {
                    res += (char)tolower(cp);
                }
                break;
        }
    }
    return res;
}

// Bỏ ký tự dấu gõ phím Telex dư thừa nếu có (vd: thuocs -> thuoc, ddau -> dau)
static string BoDauTelex(const string& str) {
    string res = "";
    int n = (int)str.length();
    for (int i = 0; i < n; ++i) {
        char c = str[i];
        if (c == 's' || c == 'f' || c == 'r' || c == 'x' || c == 'j') {
            if (i == n - 1 || str[i + 1] == ' ' || isdigit(str[i + 1])) {
                continue;
            }
        }
        if (c == 'w') {
            continue;
        }
        if (i > 0 && c == str[i - 1] && (c == 'd' || c == 'a' || c == 'e' || c == 'o')) {
            continue;
        }
        res += c;
    }
    return res;
}

// Tìm kiếm thông minh: Không phân biệt hoa/thường, không phân biệt dấu tiếng Việt, hỗ trợ gõ Telex
static bool TimKiemThongMinh(const string& nguon, const string& tuKhoa) {
    if (tuKhoa.empty()) return true;
    string n = BoDauVaThuong(nguon);
    string k = BoDauVaThuong(tuKhoa);
    if (n.find(k) != string::npos) return true;

    // Fallback: nếu từ khóa có lẫn ký tự dấu gõ Telex (vd: thuocs, khangs sinh)
    string kTelex = BoDauTelex(k);
    if (!kTelex.empty() && n.find(kTelex) != string::npos) return true;

    return false;
}

// Định dạng tiền tệ có dấu phẩy ngăn cách (VD: 80,000 đ)
string DinhDangTien(long long tien) {
    string s = to_string(tien);
    int n = (int)s.length();
    string res = "";
    int dem = 0;
    for (int i = n - 1; i >= 0; --i) {
        res += s[i];
        dem++;
        if (dem % 3 == 0 && i > 0) res += ',';
    }
    reverse(res.begin(), res.end());
    return res + " đ";
}

// Vẽ text tiếng Việt Unicode
void VeChu(const char* text, float x, float y, float fontSize, Color color, bool isBold = false) {
    Font f = isBold ? g_fontBold : g_fontMain;
    DrawTextEx(f, text, Vector2{x, y}, fontSize, 1.0f, color);
}

// Đo chiều rộng text
float DoDoRongChu(const char* text, float fontSize, bool isBold = false) {
    Font f = isBold ? g_fontBold : g_fontMain;
    return MeasureTextEx(f, text, fontSize, 1.0f).x;
}

void VeChuTuDongXuongDong(const string& text, float x, float y, float maxWidth,
                          float fontSize, Color color, bool isBold = false) {
    istringstream words(text);
    string word;
    string line;
    float lineHeight = fontSize + 3.0f;

    while (words >> word) {
        string candidate = line.empty() ? word : line + " " + word;
        if (!line.empty() && DoDoRongChu(candidate.c_str(), fontSize, isBold) > maxWidth) {
            VeChu(line.c_str(), x, y, fontSize, color, isBold);
            y += lineHeight;
            line = word;
        } else {
            line = candidate;
        }
    }

    if (!line.empty()) {
        VeChu(line.c_str(), x, y, fontSize, color, isBold);
    }
}

// Vẽ nút bấm tương tác mượt mà
bool VeNut(Rectangle r, const char* text, Color bg, Color textCol, float fontSize = 13.0f, bool isBold = false) {
    Vector2 m = GetMousePosition();
    bool hover = CheckCollisionPointRec(m, r) && !g_khoaNenUI;
    Color curBg = bg;

    if (hover) {
        curBg.r = (unsigned char)max(0, curBg.r - 18);
        curBg.g = (unsigned char)max(0, curBg.g - 18);
        curBg.b = (unsigned char)max(0, curBg.b - 18);
    }

    DrawRectangleRounded(r, 0.15f, 4, curBg);
    DrawRectangleRoundedLines(r, 0.15f, 4, Color{0, 0, 0, 25});

    float tw = DoDoRongChu(text, fontSize, isBold);
    float tx = r.x + (r.width - tw) / 2.0f;
    float ty = r.y + (r.height - fontSize) / 2.0f;

    VeChu(text, tx, ty, fontSize, textCol, isBold);
    return hover && IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
}

// ==============================================================================
// BẢN CHIẾU GIAO DIỆN (dựng lại từ controller, không phải nguồn dữ liệu)
// ==============================================================================
// ==============================================================================
// DỮ LIỆU GIAO DIỆN
// Giao diện KHÔNG có kiểu dữ liệu riêng cho thuốc / lô / giao dịch / báo cáo: nó đọc thẳng các class
// Thuoc, LoThuoc, ThongKeThuoc của controller và gửi DongDonHang khi thanh toán.
// Những gì giao diện tự giữ chỉ là:
//   1. trạng thái thao tác (trang đang xem, thuốc đang chọn, từ khóa, giỏ hàng chưa thanh toán),
//   2. BỘ NHỚ ĐỆM kết quả truy vấn (con trỏ Thuoc*, bản sao LoThuoc, ThongKeThuoc), chỉ tính lại khi
//      controller báo dữ liệu đổi (phienBan) hoặc khi bộ lọc đổi, nên mỗi khung hình chỉ vẽ chứ không truy vấn lại.
// ==============================================================================

static const char* FILE_THUOC = "data/thuoc.txt";
static const char* FILE_LO = "data/lothuoc.txt";
static const char* FILE_GIAO_DICH = "data/giaodich.txt";
static const char* FILE_MAU_NHAP_LO = "data/mau_nhap_lo.txt";
static const char* FILE_LICH_SU_GIA = "data/lichsugia.txt";

// Một dòng cảnh báo = thuốc + lô lấy từ BST cảnh báo hạn (ghép từ chính các class có sẵn)
struct MucCanhBao {
    const Thuoc* thuoc;
    LoThuoc lo;
    bool hetHan;
};

struct BoNhoDemGiaoDien {
    bool daCo;
    unsigned long phienBan;
    NgayThang ngay;

    int soHetHan, soSapHetHan;               // đếm bằng BST cảnh báo
    vector<MucCanhBao> canhBao;              // trang Cảnh báo
    // Trang Báo cáo: kỳ đang xem = một năm (thangBaoCao = 0) hoặc một tháng trong năm đó
    bool daCoBaoCao;
    int namBaoCao, thangBaoCao;
    ThongKeThang theoThang[12];              // doanh thu / giá vốn / số lượng của 12 tháng (biểu đồ cột)
    bool coGiaoDich;                         // đã có giao dịch nào chưa
    int namNhoNhat, namLonNhat;              // khoảng năm có giao dịch (để chọn năm)
    vector<ThongKeThuoc> baoCao;             // top thuốc của KỲ đang xem (đã QuickSort giảm dần theo doanh thu)

    string nhomLoc;                          // trang Kho: thuốc theo nhóm + từ khóa đang lọc
    string tuKhoaKho;
    vector<const Thuoc*> dsKho;

    string tuKhoa;                           // trang Bán hàng: kết quả tìm
    vector<const Thuoc*> ketQuaTim;

    BoNhoDemGiaoDien() : daCo(false), phienBan(0), soHetHan(0), soSapHetHan(0), daCoBaoCao(false), namBaoCao(0), thangBaoCao(0),
                          coGiaoDich(false), namNhoNhat(0), namLonNhat(0) {
        ngay.ngay = 0; ngay.thang = 0; ngay.nam = 0;
    }
};

// Tên nhóm hiển thị: nhóm đã biết dùng tên đẹp; nhóm mới tự tách CamelCase (ThuocHoXi -> Thuoc Ho Xi)
static string TenNhomHienThi(const string& nhom) {
    if (nhom == "ThuocGiamDau") return "Thuốc Giảm Đau";
    if (nhom == "ThuocKhangSinh") return "Thuốc Kháng Sinh";
    if (nhom == "ThuocTieuHoa") return "Thuốc Tiêu Hóa";
    if (nhom == "ThuocCamCum") return "Thuốc Cảm Cúm";
    string kq;
    for (size_t i = 0; i < nhom.size(); ++i) {
        char c = nhom[i];
        if (i > 0 && isupper((unsigned char)c) && islower((unsigned char)nhom[i - 1])) kq += ' ';
        kq += c;
    }
    return kq;
}

// ---- Suy ra giá trị hiển thị từ chính class Thuoc (không lưu trùng) ----
static long long GiaBanLe(const Thuoc* t) { return (long long)(t->getGiaBanLe() + 0.5); }
static long long DonGiaDong(const Thuoc* t, bool lon) { return GiaBanLe(t) * (lon ? t->getTyLeQuyDoi() : 1); }
static string TenDonViDong(const Thuoc* t, bool lon) { return lon ? t->getDonViLon() : t->getDonViNho(); }

// Tổng số lượng (quy ra đơn vị nhỏ) của một thuốc đang có trong giỏ (cộng cả dòng "viên" lẫn "hộp")
static int TongVienTrongGio(const DynamicArray<DongDonHang>& gio, const QuanLyNhaThuoc& app, const string& ma) {
    const Thuoc* t = app.timThuoc(ma);
    if (t == NULL) return 0;
    int tong = 0;
    for (int i = 0; i < gio.size(); ++i) {
        if (gio[i].maThuoc == ma) tong += gio[i].laDonViLon ? gio[i].soLuong * t->getTyLeQuyDoi() : gio[i].soLuong;
    }
    return tong;
}

static long long TongTienGio(const DynamicArray<DongDonHang>& gio, const QuanLyNhaThuoc& app) {
    long long tong = 0;
    for (int i = 0; i < gio.size(); ++i) {
        const Thuoc* t = app.timThuoc(gio[i].maThuoc);
        if (t != NULL) tong += (long long)gio[i].soLuong * DonGiaDong(t, gio[i].laDonViLon);
    }
    return tong;
}

static string ImeChuoiTho(const string& s);   // định nghĩa ở phần bộ gõ phía dưới

// Khớp từ khóa tìm kiếm: theo chữ đã ghép dấu (tiếng Việt) HOẶC theo đúng các phím đã gõ (tên Latinh).
// Tìm không phân biệt dấu và hoa thường.
static bool KhopTuKhoa(const string& nguon, const string& hien, const string& tho) {
    return TimKiemThongMinh(nguon, hien) || (tho != hien && TimKiemThongMinh(nguon, tho));
}

// Tìm một lô theo mã trong cây BST_FEFO của thuốc (duyệt không sao chép; chỉ chép đúng lô tìm được)
static bool TimLoTheoMa(const Thuoc* th, const string& maLo, LoThuoc& ketQua) {
    bool thay = false;
    auto f = [&](const LoThuoc& lo) {
        if (!thay && lo.getMaLo() == maLo) { ketQua = lo; thay = true; }
    };
    th->duyetLo(f);
    return thay;
}

// Làm mới bộ nhớ đệm. Gọi mỗi khung hình: chỉ tính lại khi dữ liệu/bộ lọc thực sự đổi.
static void LamMoiBoNhoDem(BoNhoDemGiaoDien& c, const QuanLyNhaThuoc& app, const string& nhomLoc, const string& tuKhoa,
                           int namBaoCao, int thangBaoCao, const string& tuKhoaKho = "") {
    bool duLieuDoi = !c.daCo || c.phienBan != app.phienBan() || !(c.ngay == app.ngayHienTai());
    if (duLieuDoi) {
        c.daCo = true;
        c.phienBan = app.phienBan();
        c.ngay = app.ngayHienTai();
        c.soHetHan = app.demLoHetHan();                  // Range Search trên BST cảnh báo
        c.soSapHetHan = app.demLoSapHetHan();

        // Trang Cảnh báo: mã lô từ BST (đã sắp theo hạn) -> thuốc + lô
        c.canhBao.clear();
        for (int pass = 0; pass < 2; ++pass) {
            int n = 0;
            string* maLo = (pass == 0) ? app.quetLoHetHan(n) : app.quetLoSapHetHan(n);
            for (int i = 0; i < n; ++i) {
                const Thuoc* th = app.timThuocTheoMaLo(maLo[i]);
                LoThuoc lo;
                if (th != NULL && TimLoTheoMa(th, maLo[i], lo)) {
                    MucCanhBao m = {th, lo, pass == 0};
                    c.canhBao.push_back(m);
                }
            }
            delete[] maLo;
        }

        c.daCoBaoCao = false;                            // báo cáo phải tính lại khi có giao dịch mới
    }

    // Trang Báo cáo: thống kê 12 tháng (một lượt duyệt mảng giao dịch) + top thuốc của kỳ (bảng băm gom nhóm + QuickSort)
    if (!c.daCoBaoCao || c.namBaoCao != namBaoCao || c.thangBaoCao != thangBaoCao) {
        c.daCoBaoCao = true;
        c.namBaoCao = namBaoCao;
        c.thangBaoCao = thangBaoCao;
        app.layThongKeThang(namBaoCao, c.theoThang);
        c.coGiaoDich = app.layKhoangNamGiaoDich(c.namNhoNhat, c.namLonNhat);

        NgayThang tu = {1, thangBaoCao > 0 ? thangBaoCao : 1, namBaoCao};
        NgayThang den = {31, thangBaoCao > 0 ? thangBaoCao : 12, namBaoCao};
        c.baoCao.clear();
        int n = 0;
        ThongKeThuoc* tk = app.layThongKeThuocTrongKhoang(tu, den, 1000000, n);
        for (int i = 0; i < n; ++i) c.baoCao.push_back(tk[i]);
        delete[] tk;
    }

    if (duLieuDoi || c.nhomLoc != nhomLoc || c.tuKhoaKho != tuKhoaKho) {
        c.nhomLoc = nhomLoc;
        c.tuKhoaKho = tuKhoaKho;
        const string khoKhoaTho = ImeChuoiTho(tuKhoaKho);
        c.dsKho.clear();
        for (int i = 0; i < app.soThuoc(); ++i) {
            const Thuoc* th = app.thuocThu(i);
            if (nhomLoc != "ALL" && th->getPhanLoai() != nhomLoc) continue;
            if (!tuKhoaKho.empty() && !KhopTuKhoa(th->getTenThuoc(), tuKhoaKho, khoKhoaTho) && !KhopTuKhoa(th->getMaThuoc(), tuKhoaKho, khoKhoaTho)) continue;
            c.dsKho.push_back(th);
        }
    }

    if (duLieuDoi || c.tuKhoa != tuKhoa) {
        c.tuKhoa = tuKhoa;
        const string khoaTho = ImeChuoiTho(tuKhoa);
        c.ketQuaTim.clear();
        for (int i = 0; i < app.soThuoc(); ++i) {
            const Thuoc* th = app.thuocThu(i);
            if (tuKhoa.empty() || KhopTuKhoa(th->getTenThuoc(), tuKhoa, khoaTho) ||
                KhopTuKhoa(th->getMaThuoc(), tuKhoa, khoaTho) || KhopTuKhoa(th->getPhanLoai(), tuKhoa, khoaTho)) {
                c.ketQuaTim.push_back(th);
            }
        }
    }
}

// Số tiền rút gọn cho nhãn biểu đồ: 1.25 tỷ / 3.4 tr / 120K
static string DinhDangTienNgan(double v) {
    char buf[40];
    double a = fabs(v);
    if (a >= 1e9) snprintf(buf, sizeof(buf), "%.2f tỷ", v / 1e9);
    else if (a >= 1e6) snprintf(buf, sizeof(buf), "%.1f tr", v / 1e6);
    else if (a >= 1e3) snprintf(buf, sizeof(buf), "%.0fK", v / 1e3);
    else snprintf(buf, sizeof(buf), "%.0f", v);
    return string(buf);
}

// Giá trị "đẹp" (1, 2, 5 x 10^k) lớn hơn hoặc bằng v để làm đỉnh trục tung
static double SoDepLonHon(double v) {
    if (v <= 0) return 1;
    double e = pow(10.0, floor(log10(v)));
    double m = v / e;
    double n = (m <= 1) ? 1 : (m <= 2) ? 2 : (m <= 5) ? 5 : 10;
    return n * e;
}

// ==============================================================================
// THANH TRƯỢT DỌC DÙNG CHUNG cho mọi danh sách dài
//   - id: số riêng của từng thanh (0..31)
//   - track: khung rãnh vẽ thanh; vungCuon: vùng mà lăn chuột có tác dụng
//   - tong: tổng số mục, soHienThi: số mục hiện cùng lúc, dau: chỉ số mục đầu tiên (được đọc và ghi lại)
// Hỗ trợ lăn chuột / trackpad, kéo thanh, bấm vào rãnh để nhảy tới. Không vẽ gì nếu mọi mục đã vừa khung.
// ==============================================================================
static int g_thanhTruotDangKeo = -1;
static float g_thanhTruotLech = 0.0f;
static float g_thanhTruotTichLuy[32] = {0};

static void VeThanhTruot(int id, Rectangle track, Rectangle vungCuon, int tong, int soHienThi, int& dau) {
    int toiDa = max(0, tong - soHienThi);
    Vector2 chuot = GetMousePosition();

    // Lăn chuột: cộng dồn để trackpad (giá trị nhỏ, liên tục) cũng cuộn mượt
    if (!g_khoaNenUI && toiDa > 0 && CheckCollisionPointRec(chuot, vungCuon)) {
        float w = GetMouseWheelMove();
        if (w != 0.0f) {
            g_thanhTruotTichLuy[id] += w;
            int buoc = (int)g_thanhTruotTichLuy[id];
            if (buoc != 0) {
                dau -= buoc;
                g_thanhTruotTichLuy[id] -= (float)buoc;
            }
        }
    }
    if (dau > toiDa) dau = toiDa;
    if (dau < 0) dau = 0;
    if (toiDa <= 0) {
        if (g_thanhTruotDangKeo == id) g_thanhTruotDangKeo = -1;
        return;
    }

    float tiLe = (float)soHienThi / (float)tong;
    float hThumb = max(28.0f, track.height * tiLe);
    float vung = track.height - hThumb;
    float yThumb = track.y + vung * ((float)dau / (float)toiDa);
    Rectangle thumb = Rectangle{track.x, yThumb, track.width, hThumb};
    bool troThumb = !g_khoaNenUI && CheckCollisionPointRec(chuot, thumb);

    if (!g_khoaNenUI && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        // vùng bấm rộng hơn rãnh một chút cho dễ trúng
        Rectangle rongHon = Rectangle{track.x - 6, track.y, track.width + 12, track.height};
        if (troThumb) {
            g_thanhTruotDangKeo = id;
            g_thanhTruotLech = chuot.y - yThumb;
        } else if (CheckCollisionPointRec(chuot, rongHon)) {
            g_thanhTruotDangKeo = id;
            g_thanhTruotLech = hThumb / 2.0f;     // nhảy: thanh trượt căn giữa tại con trỏ
        }
    }
    if (g_thanhTruotDangKeo == id) {
        if (IsMouseButtonDown(MOUSE_BUTTON_LEFT)) {
            float t = (vung > 0) ? (chuot.y - g_thanhTruotLech - track.y) / vung : 0.0f;
            if (t < 0.0f) t = 0.0f;
            if (t > 1.0f) t = 1.0f;
            dau = (int)(t * (float)toiDa + 0.5f);
            yThumb = track.y + vung * ((float)dau / (float)toiDa);
            thumb.y = yThumb;
        } else {
            g_thanhTruotDangKeo = -1;
        }
    }

    DrawRectangleRounded(track, 1.0f, 4, Color{230, 235, 242, 255});
    DrawRectangleRounded(thumb, 1.0f, 4, (g_thanhTruotDangKeo == id || troThumb) ? PMC_BLUE : Color{160, 178, 200, 255});
}

// ==============================================================================
// NẠP FONT THÔNG MINH
// ==============================================================================
void NapFontThongMinh() {
    int codepoints[600];
    int count = 0;

    for (int i = 32; i <= 126; ++i) codepoints[count++] = i;

    const char* tiengViet = 
        "ÀÁÂÃÈÉÊÌÍÒÓÔÕÙÚÝàáâãèéêìíòóôõùúýĂăĐđĨĩŨũƠơƯư"
        "ẠạẢảẤấẦầẨẩẪẫẬậẮắẰằẲẳẴẵẶặẸẹẺẻẼẽẾếỀềỂểỄễỆệỈỉỊị"
        "ỌọỎỏỐốỒồỔổỖỗỘộỚớỜờỞởỠỡỢợỤụỦủỨứỪừỬửỮữỰựỲỳỴỵỶỷỸỹ"
        "–—•…°±×÷đ₫%#@&*()[]{}|\\/<>+=-_\"':;,.?!";

    int len = (int)strlen(tiengViet);
    for (int i = 0; i < len; ) {
        int bytes = 0;
        int cp = GetCodepointNext(&tiengViet[i], &bytes);
        if (bytes <= 0) break;
        i += bytes;

        bool daCo = false;
        for (int j = 0; j < count; ++j) {
            if (codepoints[j] == cp) { daCo = true; break; }
        }
        if (!daCo && count < 600) codepoints[count++] = cp;
    }

    const char* fontsThuTuThu[] = {
        "font.ttf", "font_regular.ttf", "Roboto-Regular.ttf", "BeVietnamPro-Regular.ttf",
        "/System/Library/Fonts/Supplemental/Arial.ttf", "/Library/Fonts/Arial.ttf"
    };

    const char* fontsBoldThuTu[] = {
        "font_bold.ttf", "Roboto-Bold.ttf", "BeVietnamPro-Bold.ttf",
        "/System/Library/Fonts/Supplemental/Arial Bold.ttf", "/Library/Fonts/Arial Bold.ttf"
    };

    bool daNapMain = false;
    for (const char* path : fontsThuTuThu) {
        if (FileExists(path)) {
            g_fontMain = LoadFontEx(path, 36, codepoints, count);
            SetTextureFilter(g_fontMain.texture, TEXTURE_FILTER_BILINEAR);
            g_tenFontHienTai = path;
            daNapMain = true;
            break;
        }
    }
    if (!daNapMain) g_fontMain = GetFontDefault();

    bool daNapBold = false;
    for (const char* path : fontsBoldThuTu) {
        if (FileExists(path)) {
            g_fontBold = LoadFontEx(path, 36, codepoints, count);
            SetTextureFilter(g_fontBold.texture, TEXTURE_FILTER_BILINEAR);
            daNapBold = true;
            break;
        }
    }
    if (!daNapBold) g_fontBold = g_fontMain;
}

// ---------------- Bộ gõ Telex tự cài đặt (cho các ô cần chữ có dấu) ----------------
// Raylib/GLFW trên macOS không nhận đúng chữ đang soạn của bộ gõ hệ thống, nên ứng dụng tự ghép dấu.
static bool g_telexTrongO = true;     // Bộ gõ Telex trong ứng dụng: luôn bật (từ không phải tiếng Việt tự hiện đúng chữ đã gõ)
static bool g_boQuaTelex = false;     // Đang dán văn bản: giữ nguyên, không ghép dấu

struct VChar {
    char base;      // chữ cái gốc viết thường (a-z)
    int mod;        // 0: không, 1: mũ (â ê ô), 2: trăng (ă), 3: râu (ơ ư)
    bool stroke;    // đ
    int tone;       // 0: không dấu, 1: huyền, 2: sắc, 3: hỏi, 4: ngã, 5: nặng
    bool upper;
};

// Bảng chữ [nguyên âm a e i o u y][mũ/trăng/râu][dấu thanh] -> mã Unicode
static const int BANG_VIET[6][4][6] = {
    /* a */ {{0x61, 0xE0, 0xE1, 0x1EA3, 0xE3, 0x1EA1}, {0xE2, 0x1EA7, 0x1EA5, 0x1EA9, 0x1EAB, 0x1EAD}, {0x103, 0x1EB1, 0x1EAF, 0x1EB3, 0x1EB5, 0x1EB7}, {0, 0, 0, 0, 0, 0}},
    /* e */ {{0x65, 0xE8, 0xE9, 0x1EBB, 0x1EBD, 0x1EB9}, {0xEA, 0x1EC1, 0x1EBF, 0x1EC3, 0x1EC5, 0x1EC7}, {0, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0}},
    /* i */ {{0x69, 0xEC, 0xED, 0x1EC9, 0x129, 0x1ECB}, {0, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0}},
    /* o */ {{0x6F, 0xF2, 0xF3, 0x1ECF, 0xF5, 0x1ECD}, {0xF4, 0x1ED3, 0x1ED1, 0x1ED5, 0x1ED7, 0x1ED9}, {0, 0, 0, 0, 0, 0}, {0x1A1, 0x1EDD, 0x1EDB, 0x1EDF, 0x1EE1, 0x1EE3}},
    /* u */ {{0x75, 0xF9, 0xFA, 0x1EE7, 0x169, 0x1EE5}, {0, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0}, {0x1B0, 0x1EEB, 0x1EE9, 0x1EED, 0x1EEF, 0x1EF1}},
    /* y */ {{0x79, 0x1EF3, 0xFD, 0x1EF7, 0x1EF9, 0x1EF5}, {0, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0}}
};

static int ChiSoNguyenAm(char c) {
    switch (c) {
        case 'a': return 0;
        case 'e': return 1;
        case 'i': return 2;
        case 'o': return 3;
        case 'u': return 4;
        case 'y': return 5;
    }
    return -1;
}

static int ThuongCp(int cp) {
    if (cp < 128) return tolower(cp);
    if (cp >= 0xC0 && cp <= 0xDD && cp != 0xD7) return cp + 32;
    if (cp >= 0x1EA0 && cp <= 0x1EF9) return (cp % 2 == 0) ? cp + 1 : cp;
    switch (cp) {
        case 0x102: return 0x103;
        case 0x110: return 0x111;
        case 0x128: return 0x129;
        case 0x168: return 0x169;
        case 0x1A0: return 0x1A1;
        case 0x1AF: return 0x1B0;
    }
    return cp;
}

static int HoaCp(int cp) {
    if (cp < 128) return toupper(cp);
    if (cp >= 0xE0 && cp <= 0xFD && cp != 0xF7) return cp - 32;
    if (cp >= 0x1EA0 && cp <= 0x1EF9) return (cp % 2 == 1) ? cp - 1 : cp;
    switch (cp) {
        case 0x103: return 0x102;
        case 0x111: return 0x110;
        case 0x129: return 0x128;
        case 0x169: return 0x168;
        case 0x1A1: return 0x1A0;
        case 0x1B0: return 0x1AF;
    }
    return cp;
}

// UTF-8 tự cài đặt (không phụ thuộc raylib)
static int Utf8Next(const string& s, size_t& i) {
    unsigned char c = (unsigned char)s[i];
    int cp = 0xFFFD;
    int n = 1;
    if (c < 0x80) { cp = c; }
    else if ((c & 0xE0) == 0xC0) { cp = c & 0x1F; n = 2; }
    else if ((c & 0xF0) == 0xE0) { cp = c & 0x0F; n = 3; }
    else if ((c & 0xF8) == 0xF0) { cp = c & 0x07; n = 4; }
    for (int k = 1; k < n; ++k) {
        if (i + k < s.size() && (((unsigned char)s[i + k]) & 0xC0) == 0x80) {
            cp = (cp << 6) | (((unsigned char)s[i + k]) & 0x3F);
        } else {
            cp = 0xFFFD;
            n = k;
            break;
        }
    }
    i += n;
    return cp;
}

static void Utf8Append(string& s, int cp) {
    if (cp < 0x80) {
        s += (char)cp;
    } else if (cp < 0x800) {
        s += (char)(0xC0 | (cp >> 6));
        s += (char)(0x80 | (cp & 0x3F));
    } else {
        s += (char)(0xE0 | (cp >> 12));
        s += (char)(0x80 | ((cp >> 6) & 0x3F));
        s += (char)(0x80 | (cp & 0x3F));
    }
}

static bool GiaiMaChuViet(int cp, VChar& v) {
    int lo = ThuongCp(cp);
    v.upper = (lo != cp);
    v.stroke = false;
    v.mod = 0;
    v.tone = 0;
    v.base = 'a';
    if (lo == 0x111) { v.base = 'd'; v.stroke = true; return true; }
    if (lo < 128) {
        if (!isalpha(lo)) return false;
        v.base = (char)lo;
        return true;
    }
    for (int a = 0; a < 6; ++a) {
        for (int m = 0; m < 4; ++m) {
            for (int t = 0; t < 6; ++t) {
                if (BANG_VIET[a][m][t] == lo) {
                    v.base = "aeiouy"[a];
                    v.mod = m;
                    v.tone = t;
                    return true;
                }
            }
        }
    }
    return false;
}

static void VietGhiRa(const vector<VChar>& w, string& out) {
    for (size_t i = 0; i < w.size(); ++i) {
        const VChar& v = w[i];
        int cp;
        if (v.stroke) {
            cp = 0x111;
        } else {
            int a = ChiSoNguyenAm(v.base);
            if (a >= 0) {
                cp = BANG_VIET[a][v.mod][v.tone];
                if (cp == 0) cp = BANG_VIET[a][0][v.tone];
            } else {
                cp = (unsigned char)v.base;
            }
        }
        if (v.upper) cp = HoaCp(cp);
        Utf8Append(out, cp);
    }
}

// Vị trí nguyên âm mang dấu thanh (kiểu mới: hòa, thủy). cuoiCum = vị trí nguyên âm cuối của cụm.
static int ViTriDau(const vector<VChar>& w, int* cuoiCum = NULL) {
    int n = (int)w.size();
    vector<bool> nguyen(n, false);
    for (int i = 0; i < n; ++i) {
        bool v = ChiSoNguyenAm(w[i].base) >= 0 && !w[i].stroke;
        if (v && w[i].base == 'u' && i > 0 && w[i - 1].base == 'q') v = false;                        // qu: u là phụ âm
        if (v && w[i].base == 'i' && i > 0 && w[i - 1].base == 'g' && i + 1 < n &&
            ChiSoNguyenAm(w[i + 1].base) >= 0) v = false;                                              // gi + nguyên âm: i là phụ âm
        nguyen[i] = v;
    }
    int e = n - 1;
    while (e >= 0 && !nguyen[e]) --e;
    if (e < 0) return -1;
    int s = e;
    while (s > 0 && nguyen[s - 1]) --s;
    if (cuoiCum != NULL) *cuoiCum = e;

    for (int i = e; i >= s; --i) {
        if (w[i].mod != 0) return i;       // có â ê ô ơ ư ă: dấu đặt trên chữ đó (ươ -> ơ)
    }
    int len = e - s + 1;
    if (len == 1) return s;
    bool coPhuAmCuoi = (e < n - 1);
    if (len == 2) return coPhuAmCuoi ? s + 1 : s;   // toán, hoàn / hòa, múa, thủy
    return s + 1;                                    // ngoài, xoáy
}

static bool DuoiHopLe(const string& d, int tone) {
    static const char* ok[] = {"", "c", "ch", "m", "n", "ng", "nh", "p", "t"};
    bool thay = false;
    for (size_t i = 0; i < sizeof(ok) / sizeof(ok[0]); ++i) if (d == ok[i]) thay = true;
    if (!thay) return false;
    if ((d == "c" || d == "ch" || d == "p" || d == "t") && tone != 2 && tone != 5) return false;
    return true;
}

// Áp MỘT phím Telex (aa=â, aw=ă, ow=ơ, uw=ư, dd=đ, s f r x j z = dấu) lên từ đang gõ.
// Không có thao tác "gõ lặp để hủy": phím lặp chỉ là một chữ cái thường; nếu cả từ không còn là âm tiết tiếng Việt
// hợp lệ thì GhepTuTelex trả về đúng chữ đã gõ.
static void ApDungPhimTelex(vector<VChar>& w, char key) {
    char k = (char)tolower((unsigned char)key);
    bool hoa = isupper((unsigned char)key) != 0;

    auto themChu = [&](char c, bool up) {
        VChar v;
        v.base = c; v.mod = 0; v.stroke = false; v.tone = 0; v.upper = up;
        w.push_back(v);
    };
    auto xoaDau = [&]() { for (size_t i = 0; i < w.size(); ++i) w[i].tone = 0; };
    auto dauHienCo = [&]() -> int { for (size_t i = 0; i < w.size(); ++i) if (w[i].tone != 0) return w[i].tone; return 0; };

    bool xong = false;
    int n = (int)w.size();

    int tone = -1;
    switch (k) {
        case 'f': tone = 1; break;
        case 's': tone = 2; break;
        case 'r': tone = 3; break;
        case 'x': tone = 4; break;
        case 'j': tone = 5; break;
        case 'z': tone = 0; break;
        default: break;
    }

    if (tone >= 0) {
        int cuoiCum = -1;
        int p = ViTriDau(w, &cuoiCum);
        if (p >= 0) {
            int cur = dauHienCo();
            if (tone == 0) {
                if (cur != 0) { xoaDau(); xong = true; }               // z: bỏ dấu
            } else if (cur != tone) {                                    // đã đúng dấu đó rồi thì phím này là chữ cái thường
                string d;
                bool duoiCoDong = false;
                for (int i = cuoiCum + 1; i < (int)w.size(); ++i) {
                    if (w[i].stroke) duoiCoDong = true;
                    d += w[i].base;
                }
                if (!duoiCoDong && DuoiHopLe(d, tone)) {
                    xoaDau();
                    w[p].tone = tone;
                    xong = true;
                }
            }
        }
    } else if (k == 'w' && n > 0) {
        VChar& L = w[n - 1];
        if (L.base == 'a' && !L.stroke && L.mod == 0) { L.mod = 2; xong = true; }              // aw -> ă
        else if (L.base == 'o' && L.mod == 0) {                                                   // ow -> ơ
            L.mod = 3;
            if (n >= 2 && w[n - 2].base == 'u' && w[n - 2].mod == 0 && !(n >= 3 && w[n - 3].base == 'q')) w[n - 2].mod = 3;   // uow -> ươ
            xong = true;
        } else if (L.base == 'u' && L.mod == 0) { L.mod = 3; xong = true; }                       // uw -> ư
    } else if ((k == 'a' || k == 'e' || k == 'o') && n > 0 && w[n - 1].base == k && !w[n - 1].stroke && w[n - 1].mod == 0) {
        w[n - 1].mod = 1;                                                                          // aa -> â, ee -> ê, oo -> ô
        xong = true;
    } else if (k == 'd' && n > 0 && w[n - 1].base == 'd' && !w[n - 1].stroke) {
        w[n - 1].stroke = true;                                                                    // dd -> đ
        xong = true;
    }

    if (!xong) themChu(k, hoa);

    // Cụm nguyên âm thay đổi thì đặt lại dấu thanh cho đúng vị trí
    int t = dauHienCo();
    if (t != 0) {
        xoaDau();
        int p = ViTriDau(w);
        if (p >= 0) w[p].tone = t;
    }
}

// Từ có phải MỘT âm tiết tiếng Việt hợp lệ? Kiểm tra phụ âm đầu, quy tắc chính tả (c/k, g/gh, ng/ngh),
// cụm nguyên âm và phụ âm cuối. Từ chưa có nguyên âm thì hợp lệ nếu là phần đầu của một phụ âm đầu.
static bool AmTietHopLe(const vector<VChar>& w) {
    int n = (int)w.size();
    if (n == 0) return true;
    for (int i = 0; i < n; ++i) {
        char c = w[i].base;
        if (c == 'f' || c == 'j' || c == 'w' || c == 'z') return false;       // không thuộc bảng chữ cái tiếng Việt
    }

    vector<bool> nguyen(n, false);
    for (int i = 0; i < n; ++i) {
        bool v = ChiSoNguyenAm(w[i].base) >= 0 && !w[i].stroke;
        if (v && w[i].base == 'u' && i > 0 && w[i - 1].base == 'q') v = false;                        // qu: u thuộc phụ âm đầu
        if (v && w[i].base == 'i' && i > 0 && w[i - 1].base == 'g' && i + 1 < n &&
            ChiSoNguyenAm(w[i + 1].base) >= 0) v = false;                                              // gi + nguyên âm: i thuộc phụ âm đầu
        nguyen[i] = v;
    }
    int iv = -1;
    for (int i = 0; i < n; ++i) if (nguyen[i]) { iv = i; break; }

    string dau;
    int cuoiDau = (iv < 0) ? n : iv;
    for (int i = 0; i < cuoiDau; ++i) dau += w[i].stroke ? 'D' : w[i].base;      // 'D' = đ

    static const char* DAU_HOP_LE[] = {"", "b", "c", "ch", "d", "D", "g", "gh", "gi", "h", "k", "kh", "l", "m", "n", "ng", "ngh",
                                       "nh", "ph", "qu", "r", "s", "t", "th", "tr", "v", "x"};
    bool dauOk = false;
    for (size_t k = 0; k < sizeof(DAU_HOP_LE) / sizeof(DAU_HOP_LE[0]); ++k) if (dau == DAU_HOP_LE[k]) dauOk = true;

    if (iv < 0) {                                  // chưa có nguyên âm: đang gõ dở phụ âm đầu (p -> ph, q -> qu)
        return dauOk || dau == "p" || dau == "q";
    }
    if (!dauOk) return false;

    // Quy tắc chính tả theo nguyên âm đầu tiên: e, ê, i, y là nguyên âm "trước"
    bool nguyenAmTruoc = (w[iv].base == 'e' || w[iv].base == 'i' || w[iv].base == 'y');
    if (dau == "c" && nguyenAmTruoc) return false;
    if (dau == "k" && !nguyenAmTruoc) return false;
    if (dau == "g" && nguyenAmTruoc && !(iv == 1 && w[iv].base == 'i' && w[iv].mod == 0)) return false;   // gi/gì/gìn: i dùng chung
    if (dau == "gh" && !(w[iv].base == 'e' || w[iv].base == 'i')) return false;
    if (dau == "ng" && nguyenAmTruoc) return false;
    if (dau == "ngh" && !(w[iv].base == 'e' || w[iv].base == 'i')) return false;

    // Cụm nguyên âm (a, ă=1, â=2, e, ê=3, i, o, ô=4, ơ=5, u, ư=6, y)
    int ie = iv;
    while (ie < n && nguyen[ie]) ++ie;
    string cum;
    for (int i = iv; i < ie; ++i) {
        const VChar& v = w[i];
        char m = v.base;
        if (v.base == 'a') m = (v.mod == 2) ? '1' : (v.mod == 1 ? '2' : 'a');
        else if (v.base == 'e') m = (v.mod == 1) ? '3' : 'e';
        else if (v.base == 'o') m = (v.mod == 1) ? '4' : (v.mod == 3 ? '5' : 'o');
        else if (v.base == 'u') m = (v.mod == 3) ? '6' : 'u';
        cum += m;
    }
    static const char* CUM_HOP_LE[] = {
        "a", "1", "2", "e", "3", "i", "o", "4", "5", "u", "6", "y",
        "ai", "ao", "au", "ay", "2u", "2y", "eo", "3u", "ia", "i3", "y3", "iu", "oa", "o1", "oe", "oi", "4i", "5i",
        "ua", "u2", "u3", "ui", "u4", "u5", "uy", "6a", "6i", "6u", "65", "oo",
        "oai", "oay", "oeo", "u2y", "u4i", "uy3", "uya", "uyu", "65i", "65u", "i3u", "y3u"};
    bool cumOk = false;
    for (size_t k = 0; k < sizeof(CUM_HOP_LE) / sizeof(CUM_HOP_LE[0]); ++k) if (cum == CUM_HOP_LE[k]) cumOk = true;
    if (!cumOk) return false;

    // Phụ âm cuối: chỉ c, ch, m, n, ng, nh, p, t (có nguyên âm nào sau đó nghĩa là nhiều âm tiết)
    string cuoi;
    for (int i = ie; i < n; ++i) cuoi += w[i].stroke ? 'D' : w[i].base;
    static const char* CUOI_HOP_LE[] = {"", "c", "ch", "m", "n", "ng", "nh", "p", "t"};
    for (size_t k = 0; k < sizeof(CUOI_HOP_LE) / sizeof(CUOI_HOP_LE[0]); ++k) if (cuoi == CUOI_HOP_LE[k]) return true;
    return false;
}

// Ghép chuỗi phím thô của MỘT từ (chỉ chữ cái ASCII) thành chữ tiếng Việt.
// Nếu kết quả không phải âm tiết tiếng Việt hợp lệ (tên thuốc Latinh như Paracetamol, Berberin, Aspirin...)
// thì giữ NGUYÊN chữ đã gõ.
static string GhepTuTelex(const string& raw) {
    vector<VChar> w;
    for (size_t i = 0; i < raw.size(); ++i) ApDungPhimTelex(w, raw[i]);
    if (!AmTietHopLe(w)) return raw;
    string out;
    VietGhiRa(w, out);
    return out;
}

// ---------------- Trạng thái bộ gõ của từng ô (bộ đệm "từ đang gõ") ----------------
struct TrangThaiIme {
    string tienTo;          // phần đã chốt (các từ phía trước)
    string tuTho;           // phím thô của từ đang gõ
    string hienThiCuoi;     // chuỗi hiển thị do bộ gõ tạo ra lần cuối; khác nội dung ô nghĩa là ô bị sửa từ bên ngoài
};
static vector<pair<const string*, TrangThaiIme> > g_ime;

static TrangThaiIme& ImeCua(const string& s) {            // mỗi ô được nhận ra theo địa chỉ biến chuỗi của nó
    for (size_t i = 0; i < g_ime.size(); ++i) if (g_ime[i].first == &s) return g_ime[i].second;
    g_ime.push_back(make_pair(&s, TrangThaiIme()));
    return g_ime.back().second;
}

static void ImeDongBo(TrangThaiIme& st, const string& s) {
    if (st.hienThiCuoi != s) {                           // ô bị xóa/đặt lại từ bên ngoài: coi toàn bộ là đã chốt
        st.tienTo = s;
        st.tuTho.clear();
        st.hienThiCuoi = s;
    }
}

// Gõ một chữ cái ASCII: thêm vào từ đang gõ rồi ghép lại cả từ
static bool ImeGoPhim(string& s, char c, int maxLen) {
    TrangThaiIme& st = ImeCua(s);
    ImeDongBo(st, s);
    st.tuTho.push_back(c);
    string moi = st.tienTo + GhepTuTelex(st.tuTho);
    if ((int)moi.size() > maxLen) {
        st.tuTho.erase(st.tuTho.size() - 1);
        return false;
    }
    s = moi;
    st.hienThiCuoi = s;
    return true;
}

// Chốt từ đang gõ (khi gõ dấu cách, số, dấu câu, chữ có dấu do bộ gõ hệ điều hành gửi tới, hoặc sau khi dán)
static void ImeChot(string& s) {
    TrangThaiIme& st = ImeCua(s);
    st.tienTo = s;
    st.tuTho.clear();
    st.hienThiCuoi = s;
}

// Backspace: đang gõ dở một từ thì lùi MỘT phím (rồi ghép lại), ngược lại xóa một ký tự
static void ImeXoaMotKyTu(string& s) {
    TrangThaiIme& st = ImeCua(s);
    ImeDongBo(st, s);
    if (!st.tuTho.empty()) {
        st.tuTho.erase(st.tuTho.size() - 1);
        s = st.tienTo + GhepTuTelex(st.tuTho);
    } else if (!s.empty()) {
        XoaKyTuCuoiUTF8(s);
        st.tienTo = s;
    }
    st.hienThiCuoi = s;
}

// Chuỗi người dùng THỰC SỰ đã gõ (các từ trước + phím thô của từ đang gõ). Dùng để tìm kiếm cả theo chữ chưa ghép dấu.
static string ImeChuoiTho(const string& s) {
    TrangThaiIme& st = ImeCua(s);
    if (st.hienThiCuoi == s) return st.tienTo + st.tuTho;
    return s;
}

// ---------------- Ô nhập văn bản dùng chung ----------------
// Một bộ xử lý bàn phím duy nhất cho MỌI ô nhập (cả ô tìm kiếm ở trang Bán hàng lẫn các ô trong hộp thoại)
enum KieuO { O_CHU = 0, O_SO = 1, O_NGAY = 2, O_MA = 3, O_DUONG = 4, O_NHOM = 5, O_TV = 6, O_TIM = 7 };   // O_TV: chữ có Telex tiếng Việt

static int g_oFocus = -1;
static float g_oBsTimer = 0.0f;
static bool g_oBsRepeat = false;
static bool g_oClickTrungO = false;

// Thêm một ký tự theo kiểu ô, KHÔNG qua bộ gõ Telex
static void ThemKyTuThuong(string& s, int cp, int kieu, int maxLen) {
    if (cp < 32 || cp == 127) return;
    if (kieu == O_SO && !(cp >= '0' && cp <= '9')) return;
    if (kieu == O_NGAY && !((cp >= '0' && cp <= '9') || cp == '/')) return;
    if (kieu == O_MA) {
        if (cp > 126) return;
        if (!(isalnum(cp) || cp == '_' || cp == '-' || cp == '.')) return;
        cp = toupper(cp);   // mã luôn viết hoa cho thống nhất
    }
    if (kieu == O_NHOM && (cp == ' ' || cp == ',')) return;
    if ((kieu == O_CHU || kieu == O_TV) && cp == ',') return;   // dấu phẩy sẽ làm hỏng định dạng file CSV

    if (cp <= 126) {
        if ((int)s.size() + 1 > maxLen) return;
        s += (char)cp;
    } else {
        int utf8Size = 0;
        const char* utf8Bytes = CodepointToUTF8(cp, &utf8Size);
        if (utf8Bytes == NULL || utf8Size <= 0) return;
        if ((int)s.size() + utf8Size > maxLen) return;
        s.append(utf8Bytes, utf8Size);
    }
}

// Các ô chữ (tên thuốc, đơn vị) và MỌI ô tìm kiếm dùng bộ gõ Telex trong ứng dụng
static bool KieuODungTelex(int kieu) { return kieu == O_TV || kieu == O_TIM; }

static void ThemKyTuVaoO(string& s, int cp, int kieu, int maxLen) {
    bool ime = KieuODungTelex(kieu) && g_telexTrongO && !g_boQuaTelex;
    if (ime && cp < 128 && isalpha(cp)) {            // chữ cái: đưa vào từ đang gõ
        ImeGoPhim(s, (char)cp, maxLen);
        return;
    }
    ThemKyTuThuong(s, cp, kieu, maxLen);
    if (KieuODungTelex(kieu)) ImeChot(s);            // dấu cách, số, dấu câu, chữ có dấu sẵn: kết thúc từ đang gõ
}

// Xử lý bàn phím cho ô đang focus. Thứ tự: xóa trước, nhận ký tự mới sau
static void NhapVaoO(string& s, int kieu, int maxLen) {
    bool coCmdCtrl = IsKeyDown(KEY_LEFT_SUPER) || IsKeyDown(KEY_RIGHT_SUPER) ||
                     IsKeyDown(KEY_LEFT_CONTROL) || IsKeyDown(KEY_RIGHT_CONTROL);
    bool dungIme = KieuODungTelex(kieu) && g_telexTrongO;

    // Cmd/Ctrl + Backspace: xóa sạch ô
    if (coCmdCtrl && (IsKeyPressed(KEY_BACKSPACE) || IsKeyPressed(KEY_DELETE))) {
        s.clear();
        if (KieuODungTelex(kieu)) ImeChot(s);
        while (GetKeyPressed() > 0) {}
        while (GetCharPressed() > 0) {}
        return;
    }

    // Cmd/Ctrl + V: dán (chỉ lấy dòng đầu tiên, giữ nguyên chữ dán vào, không ghép dấu)
    if (coCmdCtrl && IsKeyPressed(KEY_V)) {
        const char* clip = GetClipboardText();
        g_boQuaTelex = true;
        if (clip != NULL) {
            int len = (int)strlen(clip);
            for (int i = 0; i < len; ) {
                int bytes = 0;
                int cp = GetCodepointNext(&clip[i], &bytes);
                if (bytes <= 0) break;
                i += bytes;
                if (cp == '\n' || cp == '\r') break;
                if (cp == '\t') cp = ' ';
                ThemKyTuVaoO(s, cp, kieu, maxLen);
            }
        }
    }

    int soLanXoa = 0;
    int kPressed = GetKeyPressed();
    while (kPressed > 0) {
        if (kPressed == KEY_BACKSPACE || kPressed == KEY_DELETE) soLanXoa++;
        kPressed = GetKeyPressed();
    }
    if (soLanXoa == 0 && (IsKeyPressed(KEY_BACKSPACE) || IsKeyPressed(KEY_DELETE))) soLanXoa = 1;
    for (int x = 0; x < soLanXoa; ++x) {
        if (dungIme) ImeXoaMotKyTu(s);
        else if (!s.empty()) XoaKyTuCuoiUTF8(s);
    }

    g_boQuaTelex = false;

    // Giữ phím xóa để xóa liên tục
    const float BS_DELAY = 0.25f;
    const float BS_RATE = 0.035f;
    bool giuXoa = IsKeyDown(KEY_BACKSPACE) || IsKeyDown(KEY_DELETE);
    if (soLanXoa > 0) {
        g_oBsTimer = 0.0f;
        g_oBsRepeat = false;
    } else if (giuXoa) {
        g_oBsTimer += GetFrameTime();
        float nguong = g_oBsRepeat ? BS_RATE : BS_DELAY;
        if (g_oBsTimer >= nguong) {
            if (dungIme) ImeXoaMotKyTu(s);
            else if (!s.empty()) XoaKyTuCuoiUTF8(s);
            g_oBsTimer = 0.0f;
            g_oBsRepeat = true;
        }
    } else {
        g_oBsTimer = 0.0f;
        g_oBsRepeat = false;
    }

    int key = GetCharPressed();
    bool coKyTuMoi = (key > 0);
    while (key > 0) {
        ThemKyTuVaoO(s, key, kieu, maxLen);
        key = GetCharPressed();
    }
    if (coKyTuMoi) {
        g_oBsTimer = 0.0f;
        g_oBsRepeat = false;
    }
}

static string CatChuoiTheoRong(string s, float fontSize, float maxW, bool bold = false) {
    if (DoDoRongChu(s.c_str(), fontSize, bold) <= maxW) return s;
    while (!s.empty()) {
        XoaKyTuCuoiUTF8(s);
        if (DoDoRongChu((s + "...").c_str(), fontSize, bold) <= maxW) break;
    }
    return s + "...";
}

// Chuỗi dài hơn khung: hiển thị phần đuôi (nơi đang gõ)
static string PhanDuoiVuaKhung(string s, float fontSize, float maxW, bool bold) {
    while (!s.empty() && DoDoRongChu(s.c_str(), fontSize, bold) > maxW) {
        size_t i = 1;
        while (i < s.size() && (((unsigned char)s[i]) & 0xC0) == 0x80) ++i;
        s.erase(0, i);
    }
    return s;
}

static void VeO(int id, Rectangle r, string& text, const char* goiY, int kieu, int maxLen, bool coLoi = false) {
    if (CheckCollisionPointRec(GetMousePosition(), r) && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        g_oFocus = id;
        g_oClickTrungO = true;
        g_oBsTimer = 0.0f;
        g_oBsRepeat = false;
    }
    bool focus = (g_oFocus == id);
    DrawRectangleRounded(r, 0.15f, 4, focus ? Color{250, 253, 255, 255} : WHITE);
    DrawRectangleRoundedLines(r, 0.15f, 4, coLoi ? PMC_RED : (focus ? PMC_BLUE : PMC_BORDER));

    if (focus) NhapVaoO(text, kieu, maxLen);

    float maxW = r.width - 22;
    float cx = r.x + 10;
    if (text.empty()) {
        VeChu(goiY, r.x + 10, r.y + (r.height - 13) / 2.0f, 13, PMC_TEXT_MUTED);
    } else {
        string hien = PhanDuoiVuaKhung(text, 14, maxW, true);
        VeChu(hien.c_str(), r.x + 10, r.y + (r.height - 14) / 2.0f, 14, PMC_TEXT_DARK, true);
        cx = r.x + 12 + DoDoRongChu(hien.c_str(), 14, true);
    }
    if (focus && fmod(GetTime(), 1.0) < 0.5) {
        DrawRectangle((int)cx, (int)r.y + 7, 2, (int)r.height - 14, PMC_BLUE);
    }
}

static void VeNutVoHieu(Rectangle r, const char* text) {
    DrawRectangleRounded(r, 0.15f, 4, Color{205, 212, 222, 255});
    float tw = DoDoRongChu(text, 13, true);
    VeChu(text, r.x + (r.width - tw) / 2.0f, r.y + (r.height - 13) / 2.0f, 13, Color{245, 247, 250, 255}, true);
}

static void NhanTruong(const char* text, float x, float y) {
    VeChu(text, x, y, 12, PMC_TEXT_MUTED, true);
}

static bool BatDauBang(const string& s, const char* tienTo) {
    return s.rfind(tienTo, 0) == 0;
}

// ==============================================================================
// NHẬP KHO: NHẬP 1 LÔ / NHẬP HÀNG LOẠT TỪ FILE TXT / THÊM THUỐC MỚI
// Dữ liệu người dùng đang gõ (LoNhap, ThuocMoiNhap) là trạng thái tạm, chưa hợp lệ nên chưa thuộc kho.
// Chỉ khi qua kiểm tra mới được đẩy vào controller (nhapLoThuocMoi / themThuocMoiVaGhiFile).
// ==============================================================================

static string ChuThuongAscii(string s) {
    for (size_t i = 0; i < s.size(); ++i) s[i] = (char)tolower((unsigned char)s[i]);
    return s;
}

static bool CungMa(const string& a, const string& b) {
    return ChuThuongAscii(a) == ChuThuongAscii(b);
}

// Chỉ nhận số nguyên dương gồm toàn chữ số, trong khoảng [1, toiDa]
static bool ParseSoNguyen(const string& str, long long& out, long long toiDa) {
    string s = TrimStringUI(str);
    if (s.empty() || s.size() > 12) return false;
    long long v = 0;
    for (size_t i = 0; i < s.size(); ++i) {
        if (s[i] < '0' || s[i] > '9') return false;
        v = v * 10 + (s[i] - '0');
    }
    if (v < 1 || v > toiDa) return false;
    out = v;
    return true;
}

struct LoNhap {
    int soDong = 0;               // Số dòng trong file (nhập từ file)
    string raw;                   // Dòng gốc (nhập từ file)
    bool saiCauTruc = false;      // Dòng không đủ 6 trường
    string maLo, maThuoc, strSL, nsx, hsd, strGia;
    long long soLuong = 0;        // Đơn vị nhỏ nhất (viên)
    long long giaNhap = 0;        // đ / viên
    bool hopLe = false;
    vector<string> loi;           // Lỗi chặn nhập
    vector<string> canhBao;       // Cảnh báo: vẫn cho nhập
};

// Kiểm tra một lô theo dữ liệu hiện có của controller.
// truocDo/gioiHan: các dòng đứng trước (để phát hiện trùng mã lô ngay trong file)
static void KiemTraLo(LoNhap& lo, const QuanLyNhaThuoc& app, const vector<LoNhap>* truocDo, size_t gioiHan) {
    lo.loi.clear();
    lo.canhBao.clear();
    lo.hopLe = false;
    lo.soLuong = 0;
    lo.giaNhap = 0;
    lo.maLo = TrimStringUI(lo.maLo);
    lo.maThuoc = TrimStringUI(lo.maThuoc);
    const NgayThang homNay = app.ngayHienTai();

    // --- Mã lô ---
    if (lo.maLo.empty()) {
        lo.loi.push_back("Thiếu mã lô");
    } else if (lo.maLo.size() > 20) {
        lo.loi.push_back("Mã lô quá dài (tối đa 20 ký tự)");
    } else if (lo.maLo.find(' ') != string::npos || lo.maLo[0] == '#') {
        lo.loi.push_back("Mã lô không được chứa khoảng trắng hoặc bắt đầu bằng #");
    } else if (app.maLoDaTonTai(lo.maLo)) {
        lo.loi.push_back("Mã lô " + lo.maLo + " đã tồn tại trong kho");
    } else if (truocDo != NULL) {
        for (size_t i = 0; i < gioiHan && i < truocDo->size(); ++i) {
            const LoNhap& o = (*truocDo)[i];
            if (o.hopLe && CungMa(o.maLo, lo.maLo)) {
                lo.loi.push_back("Trùng mã lô với dòng " + to_string(o.soDong) + " trong file");
                break;
            }
        }
    }

    // --- Thuốc (tra bảng băm O(1)) ---
    const Thuoc* th = NULL;
    if (lo.maThuoc.empty()) {
        lo.loi.push_back("Thiếu mã thuốc");
    } else {
        th = app.timThuocKhongPhanBietHoa(lo.maThuoc);
        if (th == NULL) lo.loi.push_back("Mã thuốc " + lo.maThuoc + " chưa có trong danh mục (hãy thêm thuốc mới trước)");
        else lo.maThuoc = th->getMaThuoc();
    }

    // --- Số lượng, giá nhập ---
    long long sl = 0, gia = 0;
    bool slOk = false, giaOk = false;
    if (TrimStringUI(lo.strSL).empty()) lo.loi.push_back("Thiếu số lượng");
    else if (!(slOk = ParseSoNguyen(lo.strSL, sl, 10000000))) lo.loi.push_back("Số lượng phải là số nguyên từ 1 đến 10,000,000");
    if (TrimStringUI(lo.strGia).empty()) lo.loi.push_back("Thiếu giá nhập");
    else if (!(giaOk = ParseSoNguyen(lo.strGia, gia, 100000000))) lo.loi.push_back("Giá nhập phải là số nguyên từ 1 đến 100,000,000");

    // --- Ngày ---
    NgayThang dNSX = {0, 0, 0}, dHSD = {0, 0, 0};
    bool nsxOk = false, hsdOk = false;
    if (TrimStringUI(lo.nsx).empty()) {
        lo.loi.push_back("Thiếu ngày sản xuất");
    } else {
        dNSX = NgayThang::parse(lo.nsx);
        nsxOk = dNSX.hopLe();
        if (!nsxOk) lo.loi.push_back("Ngày sản xuất không hợp lệ (cần dd/mm/yyyy)");
    }
    if (TrimStringUI(lo.hsd).empty()) {
        lo.loi.push_back("Thiếu hạn sử dụng");
    } else {
        dHSD = NgayThang::parse(lo.hsd);
        hsdOk = dHSD.hopLe();
        if (!hsdOk) lo.loi.push_back("Hạn sử dụng không hợp lệ (cần dd/mm/yyyy)");
    }
    if (nsxOk && dNSX > homNay) lo.loi.push_back("Ngày sản xuất ở tương lai");
    if (nsxOk && hsdOk && dHSD <= dNSX) lo.loi.push_back("Hạn sử dụng phải sau ngày sản xuất");
    if (hsdOk && dHSD <= homNay) lo.loi.push_back("Lô đã hết hạn - không được nhập");

    // Chuẩn hóa định dạng ngày để ghi file thống nhất (1/1/2026 -> 01/01/2026)
    if (nsxOk) lo.nsx = dNSX.toString();
    if (hsdOk) lo.hsd = dHSD.toString();

    // --- Cảnh báo (không chặn) ---
    if (hsdOk && dHSD > homNay) {
        long long conLai = dHSD.soNgayTuMoc() - homNay.soNgayTuMoc();
        if (conLai <= app.soNgayCanhBao()) lo.canhBao.push_back("Cận hạn: chỉ còn " + to_string(conLai) + " ngày");
    }
    if (th != NULL && giaOk && gia >= GiaBanLe(th)) {
        lo.canhBao.push_back("Giá nhập " + DinhDangTien(gia) + " >= giá bán lẻ " + DinhDangTien(GiaBanLe(th)) + ": bán sẽ không có lãi");
    }
    if (th != NULL && slOk) {
        long long ton = th->tinhTongTonKho();
        if (ton > 0 && sl > 100 * ton) lo.canhBao.push_back("Số lượng gấp hơn 100 lần tồn hiện tại, kiểm tra lại");
    }

    if (slOk) lo.soLuong = sl;
    if (giaOk) lo.giaNhap = gia;
    lo.hopLe = lo.loi.empty();
}

// Đưa lô đã kiểm tra hợp lệ vào hệ thống: controller chèn vào BST_FEFO, BST cảnh báo hạn và cây phân loại.
// Giao diện không cần làm gì thêm: bộ nhớ đệm tự làm mới khi controller đổi phienBan().
static bool ApDungLoMoi(const LoNhap& lo, QuanLyNhaThuoc& app) {
    NgayThang dNSX = NgayThang::parse(lo.nsx);
    NgayThang dHSD = NgayThang::parse(lo.hsd);
    return app.nhapLoThuocMoi(lo.maThuoc, LoThuoc(lo.maLo, lo.maThuoc, (int)lo.soLuong, dNSX, dHSD, (double)lo.giaNhap));
}

// Gợi ý mã lô tiếp theo dạng LO001, LO002... (không trùng mã đã có). Duyệt mọi lô không sao chép.
static string GoiYMaLo(const QuanLyNhaThuoc& app) {
    long long lonNhat = 0;
    auto f = [&](const Thuoc&, const LoThuoc& lo) {
        string m = lo.getMaLo();
        if (m.size() > 2 && m.size() <= 11 && toupper((unsigned char)m[0]) == 'L' && toupper((unsigned char)m[1]) == 'O') {
            bool toanSo = true;
            for (size_t k = 2; k < m.size(); ++k) if (!isdigit((unsigned char)m[k])) { toanSo = false; break; }
            if (toanSo) lonNhat = max(lonNhat, (long long)atoll(m.c_str() + 2));
        }
    };
    app.duyetMoiLo(f);
    for (int thu = 0; thu < 100000; ++thu) {
        char buf[32];
        snprintf(buf, sizeof(buf), "LO%03lld", lonNhat + 1 + thu);
        if (!app.maLoDaTonTai(buf)) return string(buf);
    }
    return "LO001";
}

// ---------------- Thêm thuốc mới ----------------
struct ThuocMoiNhap {
    string ma, ten, nhom, dvLon, dvNho, strTyLe, strGia;
};

// Trả về danh sách lỗi (rỗng = hợp lệ) và dựng sẵn đối tượng Thuoc nếu hợp lệ
static vector<string> KiemTraThuocMoi(const QuanLyNhaThuoc& app, ThuocMoiNhap in, Thuoc& out) {
    vector<string> loi;
    in.ma = TrimStringUI(in.ma);
    in.ten = TrimStringUI(in.ten);
    in.nhom = TrimStringUI(in.nhom);
    in.dvLon = TrimStringUI(in.dvLon);
    in.dvNho = TrimStringUI(in.dvNho);

    // Tên mã/nhóm được dùng làm tên node trong cây phân loại nên không được trùng nhau
    if (in.ma.empty()) loi.push_back("Thiếu mã thuốc");
    else if (in.ma.size() > 15) loi.push_back("Mã thuốc quá dài (tối đa 15 ký tự)");
    else if (CungMa(in.ma, "KhoTong")) loi.push_back("Mã thuốc không được trùng tên gốc cây kho (KhoTong)");
    else {
        const Thuoc* daCo = app.timThuocKhongPhanBietHoa(in.ma);
        if (daCo != NULL) {
            loi.push_back("Mã thuốc " + in.ma + " đã tồn tại (" + daCo->getTenThuoc() + ")");
        } else {
            for (int i = 0; i < app.soNhom(); ++i) {
                if (CungMa(app.tenNhom(i), in.ma)) { loi.push_back("Mã thuốc trùng tên một nhóm thuốc đang có"); break; }
            }
        }
    }

    if (in.ten.empty()) loi.push_back("Thiếu tên thuốc");
    else if (in.ten.size() > 60) loi.push_back("Tên thuốc quá dài (tối đa 60 ký tự)");

    if (in.nhom.empty()) {
        loi.push_back("Thiếu nhóm thuốc (chọn nhóm có sẵn hoặc nhập nhóm mới)");
    } else if (in.nhom.size() > 30) {
        loi.push_back("Tên nhóm quá dài (tối đa 30 ký tự)");
    } else if (CungMa(in.nhom, "KhoTong") || CungMa(in.nhom, in.ma)) {
        loi.push_back("Tên nhóm không được trùng KhoTong hoặc mã thuốc");
    } else {
        const Thuoc* trungMa = app.timThuocKhongPhanBietHoa(in.nhom);
        if (trungMa != NULL) loi.push_back("Tên nhóm trùng với mã thuốc " + trungMa->getMaThuoc());
        // Nhóm đã có (khác hoa/thường) thì dùng đúng tên cũ để không sinh nhóm trùng
        for (int i = 0; i < app.soNhom(); ++i) {
            if (CungMa(app.tenNhom(i), in.nhom)) { in.nhom = app.tenNhom(i); break; }
        }
    }

    if (in.dvLon.empty()) loi.push_back("Thiếu đơn vị lớn");
    else if (in.dvLon.size() > 15) loi.push_back("Đơn vị lớn quá dài");
    if (in.dvNho.empty()) loi.push_back("Thiếu đơn vị nhỏ");
    else if (in.dvNho.size() > 15) loi.push_back("Đơn vị nhỏ quá dài");

    long long tyLe = 0, gia = 0;
    if (TrimStringUI(in.strTyLe).empty()) loi.push_back("Thiếu tỷ lệ quy đổi");
    else if (!ParseSoNguyen(in.strTyLe, tyLe, 100000)) loi.push_back("Tỷ lệ quy đổi phải là số nguyên từ 1 đến 100,000");
    if (TrimStringUI(in.strGia).empty()) loi.push_back("Thiếu giá bán lẻ");
    else if (!ParseSoNguyen(in.strGia, gia, 100000000)) loi.push_back("Giá bán lẻ phải là số nguyên từ 1 đến 100,000,000");

    if (loi.empty()) out = Thuoc(in.ma, in.ten, in.nhom, in.dvLon, in.dvNho, (int)tyLe, (double)gia);
    return loi;
}

// ---------------- Trạng thái hộp thoại ----------------
struct NhapKhoState {
    bool mo = false;
    bool vuaMo = false;              // khung hình đầu sau khi mở: bỏ qua để cú bấm mở không bấm xuyên vào nút bên trong
    int tab = 0;                     // 0: nhập 1 lô, 1: nhập từ file, 2: thêm thuốc mới
    string tbOk, tbLoi;              // Thông báo kết quả

    // Tab 0
    string timThuoc, maThuocChon;
    string maLo, soLuong, nsx, hsd, giaNhap;
    bool donViLon = false;
    vector<const Thuoc*> ketQuaTim;  // bộ nhớ đệm danh sách thuốc khớp từ khóa (chỉ tính lại khi từ khóa/dữ liệu đổi)
    string tuKhoaDaTim;
    unsigned long phienBanDaTim = 0;
    bool daCoKetQuaTim = false;
    int dauTim = 0;                  // vị trí cuộn của danh sách thuốc khớp từ khóa

    // Tab 3 (Sửa giá)
    string sgGia, sgLyDo;

    // Tab 1
    string duongDan;
    vector<LoNhap> dongFile;
    bool daDocFile = false;
    int soHopLe = 0, soLoi = 0, soCanhBao = 0;
    bool chiNhapNeuTatCa = true;
    bool chiXemLoi = false;
    int dauDanhSach = 0;
    int dongChon = -1;

    // Tab 2
    string tMa, tTen, tNhomChon, tNhomMoi, tDvLon, tDvNho, tTyLe, tGia;
};

static NhapKhoState g_nk;

static void LamMoiTimThuocHopThoai(NhapKhoState& st, const QuanLyNhaThuoc& app) {
    if (st.daCoKetQuaTim && st.tuKhoaDaTim == st.timThuoc && st.phienBanDaTim == app.phienBan()) return;
    st.daCoKetQuaTim = true;
    st.tuKhoaDaTim = st.timThuoc;
    st.phienBanDaTim = app.phienBan();
    st.dauTim = 0;
    st.ketQuaTim.clear();
    const string khoaTho = ImeChuoiTho(st.timThuoc);
    for (int i = 0; i < app.soThuoc(); ++i) {
        const Thuoc* t = app.thuocThu(i);
        if (st.timThuoc.empty() || KhopTuKhoa(t->getTenThuoc(), st.timThuoc, khoaTho) ||
            KhopTuKhoa(t->getMaThuoc(), st.timThuoc, khoaTho) || KhopTuKhoa(t->getPhanLoai(), st.timThuoc, khoaTho)) {
            st.ketQuaTim.push_back(t);
        }
    }
}

static void MoHopThoaiNhapKho(int tab, QuanLyNhaThuoc& app, const string& maThuocDangChon) {
    NhapKhoState& st = g_nk;
    st.mo = true;
    st.tab = tab;
    st.vuaMo = true;
    st.tbOk.clear();
    st.tbLoi.clear();
    if (app.timThuocKhongPhanBietHoa(st.maThuocChon) == NULL && !maThuocDangChon.empty()) {
        st.maThuocChon = maThuocDangChon;
    }
    if (st.maLo.empty()) st.maLo = GoiYMaLo(app);
    g_oFocus = -1;
    while (GetCharPressed() > 0) {}
}

// ---------------- Đọc & kiểm tra file nhập hàng loạt ----------------
static vector<string> TachTruong(const string& s) {
    vector<string> r;
    string cur;
    for (size_t i = 0; i < s.size(); ++i) {
        if (s[i] == ',') {
            r.push_back(TrimStringUI(cur));
            cur.clear();
        } else {
            cur += s[i];
        }
    }
    r.push_back(TrimStringUI(cur));
    return r;
}

static void KiemTraToanBoFile(NhapKhoState& st, const QuanLyNhaThuoc& app) {
    st.soHopLe = 0;
    st.soLoi = 0;
    st.soCanhBao = 0;
    for (size_t i = 0; i < st.dongFile.size(); ++i) {
        LoNhap& lo = st.dongFile[i];
        if (!lo.saiCauTruc) KiemTraLo(lo, app, &st.dongFile, i);
        if (lo.hopLe) {
            st.soHopLe++;
            if (!lo.canhBao.empty()) st.soCanhBao++;
        } else {
            st.soLoi++;
        }
    }
}

static void DocFileNhap(NhapKhoState& st, const QuanLyNhaThuoc& app) {
    st.dongFile.clear();
    st.daDocFile = false;
    st.dauDanhSach = 0;
    st.dongChon = -1;
    st.soHopLe = st.soLoi = st.soCanhBao = 0;
    st.tbOk.clear();
    st.tbLoi.clear();

    string duong = TrimStringUI(st.duongDan);
    if (duong.empty()) { st.tbLoi = "Chưa nhập đường dẫn file."; return; }
    ifstream f(duong.c_str(), ios::binary);
    if (!f.is_open()) { st.tbLoi = "Không mở được file: " + duong; return; }

    f.seekg(0, ios::end);
    streamoff kichThuoc = f.tellg();
    f.seekg(0, ios::beg);
    if (kichThuoc > 5 * 1024 * 1024) { st.tbLoi = "File quá lớn (tối đa 5 MB)."; return; }

    string noiDung((istreambuf_iterator<char>(f)), istreambuf_iterator<char>());
    if (noiDung.find('\0') != string::npos) { st.tbLoi = "Đây không phải file văn bản (.txt)."; return; }
    if (noiDung.size() >= 3 && (unsigned char)noiDung[0] == 0xEF && (unsigned char)noiDung[1] == 0xBB && (unsigned char)noiDung[2] == 0xBF) {
        noiDung.erase(0, 3);   // bỏ BOM UTF-8 do Notepad thêm vào
    }

    stringstream ss(noiDung);
    string line;
    int soDong = 0;
    bool catBot = false;
    while (getline(ss, line)) {
        soDong++;
        string t = TrimStringUI(line);
        if (t.empty() || t[0] == '#') continue;
        if (st.dongFile.size() >= 20000) { catBot = true; break; }

        LoNhap lo;
        lo.soDong = soDong;
        lo.raw = t;
        vector<string> tr = TachTruong(t);
        if (tr.size() == 7 && tr[6].empty()) tr.pop_back();   // cho phép dấu phẩy thừa ở cuối dòng
        if (tr.size() != 6) {
            lo.saiCauTruc = true;
            lo.loi.push_back("Sai định dạng: cần đúng 6 trường, dòng này có " + to_string(tr.size()) + " (tên/mã không được chứa dấu phẩy)");
        } else {
            lo.maLo = tr[0];
            lo.maThuoc = tr[1];
            lo.strSL = tr[2];
            lo.nsx = tr[3];
            lo.hsd = tr[4];
            lo.strGia = tr[5];
        }
        st.dongFile.push_back(lo);
    }

    st.daDocFile = true;
    KiemTraToanBoFile(st, app);
    if (st.dongFile.empty()) {
        st.daDocFile = false;
        st.tbLoi = "File không có dòng dữ liệu nào (chỉ có dòng trống hoặc chú thích #).";
    } else if (catBot) {
        st.tbLoi = "File quá nhiều dòng: chỉ đọc 20,000 dòng dữ liệu đầu tiên.";
    }
}

static bool TaoFileMauNhapLo(const string& duong, const QuanLyNhaThuoc& app, bool& daTonTai) {
    daTonTai = false;
    {
        ifstream t(duong.c_str());
        if (t.is_open()) { daTonTai = true; return true; }
    }
    ofstream f(duong.c_str());
    if (!f.is_open()) return false;

    const Thuoc* t0 = (app.soThuoc() > 0) ? app.thuocThu(0) : NULL;
    string maMau = t0 ? t0->getMaThuoc() : string("TH01");
    int giaMau = t0 ? max(1, (int)(GiaBanLe(t0) * 0.6)) : 1000;
    string nsxMau = app.ngayHienTai().congThang(-2).toString();
    string hsdMau = app.ngayHienTai().congThang(22).toString();

    f << "# FILE NHAP LO HANG LOAT - moi dong la 1 lo, 6 truong cach nhau bang dau phay:\n";
    f << "#   MaLo, MaThuoc, SoLuong(vien), NgaySanXuat(dd/mm/yyyy), HanSuDung(dd/mm/yyyy), GiaNhap(dong/vien)\n";
    f << "# Dong trong hoac bat dau bang # se duoc bo qua. Ma lo khong duoc trung voi lo da co.\n";
    f << "# Vi du (xoa dau # o dau dong de dung):\n";
    f << "# LO101, " << maMau << ", 500, " << nsxMau << ", " << hsdMau << ", " << giaMau << "\n";
    f << "# LO102, " << maMau << ", 300, " << nsxMau << ", " << hsdMau << ", " << giaMau << "\n";
    f.flush();
    return f.good();
}

// ---------------- Thực hiện nhập ----------------
static void NhapHangLoatTuFile(NhapKhoState& st, QuanLyNhaThuoc& app, string& maThuocChon, string& thongBao) {
    st.tbOk.clear();
    st.tbLoi.clear();
    if (!app.choPhepGhiFile()) {
        st.tbLoi = "Không thể nhập: dữ liệu chưa nạp đủ nên ứng dụng đang ở chế độ chỉ đọc.";
        return;
    }
    KiemTraToanBoFile(st, app);   // kiểm tra lại lần cuối ngay trước khi ghi
    if (st.chiNhapNeuTatCa && st.soLoi > 0) {
        st.tbLoi = "Còn " + to_string(st.soLoi) + " dòng lỗi: sửa file rồi kiểm tra lại (hoặc tắt \"Chỉ nhập khi tất cả hợp lệ\").";
        return;
    }
    if (st.soHopLe == 0) {
        st.tbLoi = "Không có dòng hợp lệ nào để nhập.";
        return;
    }

    int daNhap = 0;
    long long tongVien = 0;
    int boQua = st.soLoi;
    for (size_t i = 0; i < st.dongFile.size(); ++i) {
        const LoNhap& lo = st.dongFile[i];
        if (!lo.hopLe) continue;
        if (ApDungLoMoi(lo, app)) {
            daNhap++;
            tongVien += lo.soLuong;
            maThuocChon = lo.maThuoc;
        }
    }
    bool luu = app.luuTatCa();

    string kq = "Đã nhập " + to_string(daNhap) + " lô (tổng " + to_string(tongVien) + " đơn vị nhỏ)";
    if (boQua > 0) kq += ", bỏ qua " + to_string(boQua) + " dòng lỗi";
    kq += ".";
    if (luu) {
        st.tbOk = kq + " Đã ghi data/lothuoc.txt.";
    } else {
        st.tbLoi = kq + " NHƯNG KHÔNG ghi được data/lothuoc.txt!";
    }
    thongBao = kq;

    // Xóa kết quả cũ: kiểm tra lại cùng file sẽ báo "mã lô đã tồn tại" nên không thể nhập trùng lần 2
    st.dongFile.clear();
    st.daDocFile = false;
    st.soHopLe = st.soLoi = st.soCanhBao = 0;
    st.dongChon = -1;
}

// Khối chọn thuốc dùng chung cho các tab Nhập 1 lô và Sửa giá: ô tìm + danh sách cuộn được + dòng thông tin thuốc đã chọn.
// Trả về thuốc đang được chọn (hoặc NULL).
static const Thuoc* ChonThuocTrongHopThoai(NhapKhoState& st, QuanLyNhaThuoc& app, int idO) {
    const float X = 200;
    const Thuoc* th = app.timThuocKhongPhanBietHoa(st.maThuocChon);

    // 1. Chọn thuốc
    NhanTruong("1. Chọn thuốc (gõ tên, mã hoặc nhóm để lọc)", X, 168);
    VeO(idO, Rectangle{X, 188, 440, 32}, st.timThuoc, "Gõ tên, mã hoặc nhóm thuốc...", O_TIM, 40);

    LamMoiTimThuocHopThoai(st, app);        // chỉ tính lại khi từ khóa hoặc dữ liệu đổi
    float y = 226;
    int dem = 0, tongKhop = (int)st.ketQuaTim.size();
    VeThanhTruot(10, Rectangle{644, 226, 6, 102}, Rectangle{X, 226, 440, 104}, tongKhop, 4, st.dauTim);
    for (size_t i = (size_t)st.dauTim; i < st.ketQuaTim.size() && dem < 4; ++i) {
        const Thuoc* t = st.ketQuaTim[i];
        Rectangle rr = Rectangle{X, y, 440, 24};
        bool dangChon = (th != NULL && t == th);
        bool hover = CheckCollisionPointRec(GetMousePosition(), rr);
        DrawRectangleRounded(rr, 0.2f, 4, dangChon ? Color{225, 240, 255, 255} : (hover ? Color{240, 246, 252, 255} : WHITE));
        DrawRectangleRoundedLines(rr, 0.2f, 4, dangChon ? PMC_BLUE : PMC_BORDER);

        string ton = "Tồn " + to_string(app.tonBanDuoc(t));
        float tw = DoDoRongChu(ton.c_str(), 11);
        string dong = t->getMaThuoc() + "  -  " + t->getTenThuoc();
        VeChu(CatChuoiTheoRong(dong, 12, 440 - tw - 30, dangChon).c_str(), X + 8, y + 5, 12, dangChon ? PMC_BLUE : PMC_TEXT_DARK, dangChon);
        VeChu(ton.c_str(), X + 440 - tw - 8, y + 6, 11, PMC_TEXT_MUTED);

        if (hover && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            st.maThuocChon = t->getMaThuoc();
            th = t;
            g_oClickTrungO = true;
        }
        y += 26;
        dem++;
    }
    if (tongKhop == 0) VeChu("Không có thuốc nào khớp từ khóa.", X + 4, 232, 12, PMC_RED);
    else if (tongKhop > 4) VeChu(("Thuốc " + to_string(st.dauTim + 1) + "-" + to_string(min(tongKhop, st.dauTim + 4)) + " / " + to_string(tongKhop) + " (cuộn chuột hoặc kéo thanh bên phải)").c_str(), X + 4, 331, 11, PMC_TEXT_MUTED);

    if (th != NULL) {
        string info = "Đã chọn: " + th->getTenThuoc() + " (" + th->getMaThuoc() + ")  |  1 " + th->getDonViLon() + " = " + to_string(th->getTyLeQuyDoi()) + " " +
                      th->getDonViNho() + "  |  Giá bán lẻ " + DinhDangTien(GiaBanLe(th)) + "/" + th->getDonViNho();
        VeChuTuDongXuongDong(info, X, 350, 440, 12, PMC_BLUE, true);
    } else {
        VeChu("Chưa chọn thuốc.", X, 350, 12, PMC_RED, true);
    }
    return th;
}

// ---------------- TAB 0: NHẬP 1 LÔ ----------------
static void VeTabNhapMotLo(NhapKhoState& st, QuanLyNhaThuoc& app,
                           string& maThuocChon, string& thongBao, bool enter) {
    const float X = 200;
    const Thuoc* th = ChonThuocTrongHopThoai(st, app, 10);

    // 2. Mã lô + số lượng
    NhanTruong("2. Mã lô", X, 392);
    NhanTruong("Số lượng", 456, 392);
    VeO(11, Rectangle{X, 412, 170, 32}, st.maLo, "VD: LO010", O_MA, 20);
    if (VeNut(Rectangle{376, 412, 64, 32}, "Gợi ý", Color{235, 242, 250, 255}, PMC_BLUE, 12, true)) {
        st.maLo = GoiYMaLo(app);
        g_oClickTrungO = true;
    }
    VeO(12, Rectangle{456, 412, 184, 32}, st.soLuong, "Số lượng", O_SO, 8);

    // Đơn vị nhập
    string tenNho = th ? th->getDonViNho() : "Đơn vị nhỏ";
    string tenLon = th ? (th->getDonViLon() + " (x" + to_string(th->getTyLeQuyDoi()) + ")") : "Đơn vị lớn";
    NhanTruong("Đơn vị nhập (áp dụng cho cả số lượng và giá nhập)", X, 456);
    if (VeNut(Rectangle{X, 476, 130, 32}, tenNho.c_str(), !st.donViLon ? PMC_BLUE : Color{240, 240, 245, 255}, !st.donViLon ? WHITE : PMC_TEXT_DARK, 12, true)) {
        st.donViLon = false;
        g_oClickTrungO = true;
    }
    if (VeNut(Rectangle{336, 476, 304, 32}, tenLon.c_str(), st.donViLon ? PMC_BLUE : Color{240, 240, 245, 255}, st.donViLon ? WHITE : PMC_TEXT_DARK, 12, true)) {
        st.donViLon = true;
        g_oClickTrungO = true;
    }

    // 3. Ngày
    NhanTruong("3. Ngày sản xuất", X, 520);
    NhanTruong("Hạn sử dụng", 360, 520);
    VeO(13, Rectangle{X, 540, 150, 32}, st.nsx, "dd/mm/yyyy", O_NGAY, 10);
    VeO(14, Rectangle{360, 540, 150, 32}, st.hsd, "dd/mm/yyyy", O_NGAY, 10);
    const int thangNhanh[3] = {12, 24, 36};
    const char* nhanNhanh[3] = {"+12T", "+24T", "+36T"};
    for (int k = 0; k < 3; ++k) {
        if (VeNut(Rectangle{514.0f + 42.0f * k, 540, 38, 32}, nhanNhanh[k], Color{235, 242, 250, 255}, PMC_BLUE, 11, true)) {
            g_oClickTrungO = true;
            NgayThang n = NgayThang::parse(st.nsx);
            if (n.hopLe()) st.hsd = n.congThang(thangNhanh[k]).toString();
            else { st.tbLoi = "Hãy nhập ngày sản xuất hợp lệ trước khi dùng nút +12T/+24T/+36T."; st.tbOk.clear(); }
        }
    }
    VeChu("Nút +12T/+24T/+36T: hạn = ngày sản xuất + 12/24/36 tháng", X, 576, 11, PMC_TEXT_MUTED);

    // 4. Giá nhập
    string donViGia = st.donViLon ? (th ? th->getDonViLon() : "đơn vị lớn") : (th ? th->getDonViNho() : "đơn vị nhỏ");
    NhanTruong(("4. Giá nhập (đ cho 1 " + donViGia + ")").c_str(), X, 598);
    VeO(15, Rectangle{X, 618, 200, 32}, st.giaNhap, "Giá nhập", O_SO, 10);

    // --- Dựng lô và kiểm tra theo thời gian thực ---
    LoNhap lo;
    lo.maLo = st.maLo;
    lo.maThuoc = th ? th->getMaThuoc() : "";
    lo.nsx = st.nsx;
    lo.hsd = st.hsd;
    long long q = 0, g = 0;
    int tyLe = th ? th->getTyLeQuyDoi() : 1;
    bool qOk = ParseSoNguyen(st.soLuong, q, 10000000);
    bool gOk = ParseSoNguyen(st.giaNhap, g, 100000000);
    long long giaVien = 0;
    bool lamTron = false;
    if (gOk) {
        if (st.donViLon) {
            giaVien = (g + tyLe / 2) / tyLe;
            lamTron = (g % tyLe != 0);
        } else {
            giaVien = g;
        }
    }
    lo.strSL = qOk ? to_string(st.donViLon ? q * tyLe : q) : st.soLuong;
    lo.strGia = gOk ? to_string(giaVien) : st.giaNhap;
    KiemTraLo(lo, app, NULL, 0);
    if (gOk && lamTron) lo.canhBao.push_back("Giá nhập theo " + (th ? th->getDonViLon() : string("đơn vị lớn")) + " không chia hết cho " + to_string(tyLe) + ": giá/viên được làm tròn");

    if (gOk && st.donViLon && giaVien > 0) {
        VeChu(("= " + DinhDangTien(giaVien) + " / " + (th ? th->getDonViNho() : string("đơn vị nhỏ"))).c_str(), 412, 626, 13, PMC_BLUE, true);
    }

    // --- Khung xem trước ---
    DrawRectangleRounded(Rectangle{680, 168, 460, 482}, 0.02f, 4, Color{246, 249, 253, 255});
    DrawRectangleRoundedLines(Rectangle{680, 168, 460, 482}, 0.02f, 4, PMC_BORDER);
    VeChu("XEM TRƯỚC & KIỂM TRA", 700, 182, 13, PMC_BLUE, true);
    float yp = 210;
    auto dongXT = [&](const string& s, Color c, bool bold) {
        VeChu(CatChuoiTheoRong(s, 12, 425, bold).c_str(), 700, yp, 12, c, bold);
        yp += 21;
    };
    if (th != NULL) {
        dongXT("Thuốc: " + th->getTenThuoc() + " (" + th->getMaThuoc() + ")", PMC_TEXT_DARK, true);
        dongXT("Tồn bán được hiện tại: " + to_string(app.tonBanDuoc(th)) + " " + th->getDonViNho(), PMC_TEXT_DARK, false);
        if (qOk) {
            long long vien = st.donViLon ? q * tyLe : q;
            string nhap = "Nhập thêm: " + to_string(vien) + " " + th->getDonViNho();
            if (st.donViLon) nhap += " (" + to_string(q) + " " + th->getDonViLon() + ")";
            dongXT(nhap, PMC_TEXT_DARK, false);
            dongXT("Tồn sau khi nhập: " + to_string(app.tonBanDuoc(th) + vien) + " " + th->getDonViNho(), PMC_GREEN, true);
        }
        if (gOk && giaVien > 0) {
            dongXT("Giá vốn: " + DinhDangTien(giaVien) + "/" + th->getDonViNho() + "  |  Giá bán lẻ: " + DinhDangTien(GiaBanLe(th)) + "/" + th->getDonViNho(), PMC_TEXT_DARK, false);
            if (GiaBanLe(th) > 0) {
                long long bien = (GiaBanLe(th) - giaVien) * 100 / GiaBanLe(th);
                dongXT("Biên lợi nhuận gộp: " + to_string(bien) + "%", bien > 0 ? PMC_GREEN : PMC_RED, true);
            }
        }
        NgayThang dHSD = NgayThang::parse(st.hsd);
        if (dHSD.hopLe()) {
            long long conLai = dHSD.soNgayTuMoc() - app.ngayHienTai().soNgayTuMoc();
            if (conLai > 0) dongXT("Hạn dùng: còn " + to_string(conLai) + " ngày", conLai <= app.soNgayCanhBao() ? PMC_ORANGE : PMC_TEXT_DARK, false);
        }
    } else {
        dongXT("Hãy chọn một thuốc ở bên trái.", PMC_TEXT_MUTED, false);
    }

    yp += 8;
    int thieu = 0;
    for (size_t i = 0; i < lo.loi.size(); ++i) {
        if (BatDauBang(lo.loi[i], "Thiếu")) { thieu++; continue; }
        VeChuTuDongXuongDong("- LỖI: " + lo.loi[i], 700, yp, 425, 12, PMC_RED, true);
        yp += 21;
    }
    for (size_t i = 0; i < lo.canhBao.size(); ++i) {
        VeChuTuDongXuongDong("- Cảnh báo: " + lo.canhBao[i], 700, yp, 425, 12, PMC_ORANGE, true);
        yp += 21;
    }
    if (thieu > 0) {
        dongXT("Còn thiếu thông tin: điền đủ các ô bên trái để nhập kho.", PMC_TEXT_MUTED, false);
    } else if (lo.hopLe && lo.canhBao.empty()) {
        dongXT("Thông tin hợp lệ. Sẵn sàng nhập kho.", PMC_GREEN, true);
    }

    // --- Nút ---
    bool duDieuKien = (th != NULL && lo.hopLe);
    if (VeNut(Rectangle{X, 664, 120, 40}, "Đóng", Color{235, 238, 244, 255}, PMC_TEXT_DARK, 13, true)) {
        st.mo = false;
        g_oFocus = -1;
    }
    string nhanNhap = lo.canhBao.empty() ? "NHẬP KHO" : "NHẬP KHO (BỎ QUA CẢNH BÁO)";
    bool nhan = false;
    if (duDieuKien) {
        nhan = VeNut(Rectangle{330, 664, 310, 40}, nhanNhap.c_str(), lo.canhBao.empty() ? PMC_GREEN : PMC_ORANGE, WHITE, 14, true);
        if (enter) nhan = true;
    } else {
        VeNutVoHieu(Rectangle{330, 664, 310, 40}, "NHẬP KHO");
    }

    if (nhan && duDieuKien) {
        st.tbOk.clear();
        st.tbLoi.clear();
        if (!app.choPhepGhiFile()) {
            st.tbLoi = "Không thể nhập: dữ liệu chưa nạp đủ nên ứng dụng đang ở chế độ chỉ đọc.";
        } else if (ApDungLoMoi(lo, app)) {
            bool luu = app.luuTatCa();                // lothuoc.txt được ghi từ các cây BST_FEFO
            string kq = "Đã nhập lô " + lo.maLo + " (" + to_string(lo.soLuong) + " " + th->getDonViNho() + ") cho " + th->getTenThuoc() + ".";
            if (luu) st.tbOk = kq + " Đã ghi data/lothuoc.txt.";
            else st.tbLoi = kq + " NHƯNG KHÔNG ghi được data/lothuoc.txt!";
            thongBao = kq;
            maThuocChon = lo.maThuoc;
            st.maLo = GoiYMaLo(app);
            st.soLuong.clear();
            st.nsx.clear();
            st.hsd.clear();
            st.giaNhap.clear();
        } else {
            st.tbLoi = "Không tìm thấy thuốc để nhập lô.";
        }
    }
}

// ---------------- TAB 1: NHẬP HÀNG LOẠT TỪ FILE ----------------
static void VeTabNhapTuFile(NhapKhoState& st, QuanLyNhaThuoc& app,
                            string& maThuocChon, string& thongBao, bool enter) {
    const float X = 200;

    NhanTruong("Đường dẫn file TXT (gõ/dán đường dẫn, hoặc kéo-thả file vào cửa sổ)", X, 168);
    VeO(20, Rectangle{X, 190, 690, 34}, st.duongDan, "VD: data/nhap_lo.txt", O_DUONG, 260);
    bool kiemTra = VeNut(Rectangle{898, 190, 120, 34}, "Kiểm tra file", PMC_BLUE, WHITE, 13, true);
    if (VeNut(Rectangle{1024, 190, 116, 34}, "Tạo file mẫu", Color{235, 242, 250, 255}, PMC_BLUE, 12, true)) {
        string mau = FILE_MAU_NHAP_LO;
        bool daTonTai = false;
        if (TaoFileMauNhapLo(mau, app, daTonTai)) {
            st.duongDan = mau;
            st.tbLoi.clear();
            st.tbOk = daTonTai ? "File mẫu data/mau_nhap_lo.txt đã có sẵn (không ghi đè). Mở file, điền dữ liệu rồi bấm Kiểm tra."
                               : "Đã tạo data/mau_nhap_lo.txt. Mở file, điền dữ liệu (bỏ dấu # đầu dòng ví dụ) rồi bấm Kiểm tra.";
        } else {
            st.tbOk.clear();
            st.tbLoi = "Không tạo được data/mau_nhap_lo.txt (thư mục data có tồn tại không?).";
        }
    }
    if (kiemTra || (enter && g_oFocus == 20)) DocFileNhap(st, app);

    VeChuTuDongXuongDong("Mỗi dòng 1 lô, 6 trường cách nhau dấu phẩy:  MaLo, MaThuoc, SoLuong (viên), NgaySanXuat (dd/mm/yyyy), "
                         "HanSuDung (dd/mm/yyyy), GiaNhap (đ/viên).  Dòng trống hoặc bắt đầu bằng # được bỏ qua. "
                         "Mã lô không được trùng và mã thuốc phải có sẵn trong danh mục.",
                         X, 232, 940, 12, PMC_TEXT_MUTED);

    // Tổng kết + tùy chọn
    float yTK = 270;
    if (st.daDocFile) {
        float x = X;
        string s1 = "Tổng: " + to_string(st.dongFile.size()) + " dòng";
        VeChu(s1.c_str(), x, yTK + 6, 13, PMC_TEXT_DARK, true);
        x += DoDoRongChu(s1.c_str(), 13, true) + 18;
        string s2 = "Hợp lệ: " + to_string(st.soHopLe);
        VeChu(s2.c_str(), x, yTK + 6, 13, PMC_GREEN, true);
        x += DoDoRongChu(s2.c_str(), 13, true) + 18;
        string s3 = "Lỗi: " + to_string(st.soLoi);
        VeChu(s3.c_str(), x, yTK + 6, 13, st.soLoi > 0 ? PMC_RED : PMC_TEXT_MUTED, true);
        x += DoDoRongChu(s3.c_str(), 13, true) + 18;
        string s4 = "Cảnh báo: " + to_string(st.soCanhBao);
        VeChu(s4.c_str(), x, yTK + 6, 13, st.soCanhBao > 0 ? PMC_ORANGE : PMC_TEXT_MUTED, true);
    } else {
        VeChu("Chưa có file nào được kiểm tra.", X, yTK + 6, 13, PMC_TEXT_MUTED);
    }
    string nhanTat = string(st.chiNhapNeuTatCa ? "[x]" : "[  ]") + " Chỉ nhập khi TẤT CẢ dòng hợp lệ";
    if (VeNut(Rectangle{690, yTK, 280, 28}, nhanTat.c_str(), Color{240, 244, 250, 255}, PMC_TEXT_DARK, 12, st.chiNhapNeuTatCa)) {
        st.chiNhapNeuTatCa = !st.chiNhapNeuTatCa;
    }
    string nhanLoi = string(st.chiXemLoi ? "[x]" : "[  ]") + " Chỉ xem dòng lỗi";
    if (VeNut(Rectangle{976, yTK, 164, 28}, nhanLoi.c_str(), Color{240, 244, 250, 255}, PMC_TEXT_DARK, 12, st.chiXemLoi)) {
        st.chiXemLoi = !st.chiXemLoi;
        st.dauDanhSach = 0;
    }

    // Bảng kết quả
    const float xCot[8] = {206, 256, 372, 470, 560, 660, 760, 868};
    DrawRectangle(200, 306, 940, 28, PMC_BLUE_LIGHT);
    VeChu("Dòng", xCot[0], 313, 12, PMC_BLUE, true);
    VeChu("Mã lô", xCot[1], 313, 12, PMC_BLUE, true);
    VeChu("Mã thuốc", xCot[2], 313, 12, PMC_BLUE, true);
    VeChu("SL (viên)", xCot[3], 313, 12, PMC_BLUE, true);
    VeChu("Ngày SX", xCot[4], 313, 12, PMC_BLUE, true);
    VeChu("Hạn SD", xCot[5], 313, 12, PMC_BLUE, true);
    VeChu("Giá nhập", xCot[6], 313, 12, PMC_BLUE, true);
    VeChu("Kết quả", xCot[7], 313, 12, PMC_BLUE, true);

    vector<int> hien;
    for (size_t i = 0; i < st.dongFile.size(); ++i) {
        if (st.chiXemLoi && st.dongFile[i].hopLe) continue;
        hien.push_back((int)i);
    }
    const int SO_DONG = 12;
    VeThanhTruot(11, Rectangle{1146, 336, 6, 288}, Rectangle{200, 306, 940, 316}, (int)hien.size(), SO_DONG, st.dauDanhSach);

    if (hien.empty() && st.daDocFile) {
        VeChu(st.chiXemLoi ? "Không có dòng lỗi nào." : "File không có dòng dữ liệu.", 214, 346, 13, PMC_GREEN, true);
    }

    float yR = 336;
    for (int v = st.dauDanhSach; v < (int)hien.size() && v < st.dauDanhSach + SO_DONG; ++v) {
        int idx = hien[v];
        const LoNhap& lo = st.dongFile[idx];
        Rectangle rr = Rectangle{200, yR, 940, 24};
        Color nen = WHITE;
        if (!lo.hopLe) nen = Color{255, 238, 238, 255};
        else if (!lo.canhBao.empty()) nen = Color{255, 248, 225, 255};
        DrawRectangleRec(rr, nen);
        if (idx == st.dongChon) DrawRectangleLinesEx(rr, 2, PMC_BLUE);
        if (CheckCollisionPointRec(GetMousePosition(), rr) && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            st.dongChon = idx;
            g_oClickTrungO = true;
        }

        VeChu(to_string(lo.soDong).c_str(), xCot[0], yR + 6, 12, PMC_TEXT_MUTED);
        if (lo.saiCauTruc) {
            VeChu(CatChuoiTheoRong(lo.raw, 12, 600).c_str(), xCot[1], yR + 6, 12, PMC_TEXT_DARK);
        } else {
            VeChu(CatChuoiTheoRong(lo.maLo, 12, 108).c_str(), xCot[1], yR + 6, 12, PMC_BLUE, true);
            VeChu(CatChuoiTheoRong(lo.maThuoc, 12, 92).c_str(), xCot[2], yR + 6, 12, PMC_TEXT_DARK);
            VeChu(CatChuoiTheoRong(lo.strSL, 12, 84).c_str(), xCot[3], yR + 6, 12, PMC_TEXT_DARK);
            VeChu(CatChuoiTheoRong(lo.nsx, 12, 94).c_str(), xCot[4], yR + 6, 12, PMC_TEXT_DARK);
            VeChu(CatChuoiTheoRong(lo.hsd, 12, 94).c_str(), xCot[5], yR + 6, 12, PMC_TEXT_DARK);
            VeChu(CatChuoiTheoRong(lo.strGia, 12, 94).c_str(), xCot[6], yR + 6, 12, PMC_TEXT_DARK);
        }
        string kq;
        Color mauKq = PMC_GREEN;
        if (!lo.hopLe) {
            kq = "LỖI: " + (lo.loi.empty() ? string("không rõ") : lo.loi[0]);
            if (lo.loi.size() > 1) kq += " (+" + to_string(lo.loi.size() - 1) + ")";
            mauKq = PMC_RED;
        } else if (!lo.canhBao.empty()) {
            kq = "Cảnh báo: " + lo.canhBao[0];
            mauKq = PMC_ORANGE;
        } else {
            kq = "Hợp lệ";
        }
        VeChu(CatChuoiTheoRong(kq, 12, 268, true).c_str(), xCot[7], yR + 6, 12, mauKq, true);
        DrawLine(200, (int)yR + 24, 1140, (int)yR + 24, Color{236, 240, 245, 255});
        yR += 24;
    }
    if ((int)hien.size() > SO_DONG) {
        string pt = "Hiển thị " + to_string(st.dauDanhSach + 1) + "-" + to_string(min((int)hien.size(), st.dauDanhSach + SO_DONG)) +
                    " / " + to_string(hien.size()) + " (cuộn chuột để xem thêm)";
        VeChu(pt.c_str(), 860, 272, 11, PMC_TEXT_MUTED);
    }

    // Chi tiết dòng đang chọn
    if (st.dongChon >= 0 && st.dongChon < (int)st.dongFile.size()) {
        const LoNhap& lo = st.dongFile[st.dongChon];
        string ct = "Dòng " + to_string(lo.soDong) + ": ";
        if (lo.loi.empty() && lo.canhBao.empty()) ct += "hợp lệ.";
        for (size_t i = 0; i < lo.loi.size(); ++i) ct += "[LỖI] " + lo.loi[i] + "  ";
        for (size_t i = 0; i < lo.canhBao.size(); ++i) ct += "[Cảnh báo] " + lo.canhBao[i] + "  ";
        VeChuTuDongXuongDong(ct, X, 634, 940, 12, lo.hopLe ? PMC_TEXT_DARK : PMC_RED, true);
    }

    // Nút
    if (VeNut(Rectangle{X, 664, 120, 40}, "Đóng", Color{235, 238, 244, 255}, PMC_TEXT_DARK, 13, true)) {
        st.mo = false;
        g_oFocus = -1;
    }
    bool chan = st.chiNhapNeuTatCa && st.soLoi > 0;
    bool duDieuKien = st.daDocFile && st.soHopLe > 0 && !chan;
    string nhanNhap;
    if (!st.daDocFile) nhanNhap = "Hãy kiểm tra file trước khi nhập";
    else if (chan) nhanNhap = "Còn " + to_string(st.soLoi) + " dòng lỗi: sửa file rồi kiểm tra lại";
    else if (st.soHopLe == 0) nhanNhap = "Không có dòng hợp lệ để nhập";
    else {
        nhanNhap = "NHẬP " + to_string(st.soHopLe) + " DÒNG HỢP LỆ";
        if (st.soLoi > 0) nhanNhap += " (BỎ QUA " + to_string(st.soLoi) + " DÒNG LỖI)";
    }
    if (duDieuKien) {
        if (VeNut(Rectangle{330, 664, 810, 40}, nhanNhap.c_str(), st.soLoi > 0 ? PMC_ORANGE : PMC_GREEN, WHITE, 14, true)) {
            NhapHangLoatTuFile(st, app, maThuocChon, thongBao);
        }
    } else {
        VeNutVoHieu(Rectangle{330, 664, 810, 40}, nhanNhap.c_str());
    }
}

// ---------------- TAB 2: THÊM THUỐC MỚI ----------------
static void VeTabThuocMoi(NhapKhoState& st, QuanLyNhaThuoc& app,
                          string& maThuocChon, string& thongBao, bool enter) {
    const float X = 200;

    NhanTruong("1. Mã thuốc", X, 168);
    NhanTruong("Tên thuốc", 380, 168);
    VeO(30, Rectangle{X, 188, 170, 32}, st.tMa, "VD: TH05", O_MA, 15);
    VeO(31, Rectangle{380, 188, 260, 32}, st.tTen, "VD: Vitamin C 500mg", O_TV, 60);

    // Nhóm: chọn nhóm có sẵn hoặc nhập nhóm mới
    NhanTruong("2. Nhóm thuốc: chọn nhóm có sẵn hoặc nhập nhóm mới", X, 232);
    float cx = X, cy = 252;
    int soHang = 0;
    for (size_t k = 0; k < (size_t)app.soNhom(); ++k) {
        string ten = TenNhomHienThi(app.tenNhom((int)k));
        float w = DoDoRongChu(ten.c_str(), 12, true) + 24;
        if (cx + w > X + 440) {
            cx = X;
            cy += 34;
            soHang++;
        }
        if (soHang >= 2) break;   // tối đa 2 hàng, nhóm còn lại nhập tay ở ô bên dưới
        bool chon = (st.tNhomMoi.empty() && st.tNhomChon == app.tenNhom((int)k));
        if (VeNut(Rectangle{cx, cy, w, 28}, ten.c_str(), chon ? PMC_BLUE : Color{240, 244, 250, 255}, chon ? WHITE : PMC_TEXT_DARK, 12, chon)) {
            st.tNhomChon = app.tenNhom((int)k);
            st.tNhomMoi.clear();
            g_oClickTrungO = true;
        }
        cx += w + 8;
    }
    VeO(32, Rectangle{X, 326, 440, 32}, st.tNhomMoi, "Hoặc nhập nhóm mới, viết liền không dấu cách (VD: ThuocHoXi)", O_NHOM, 30);

    NhanTruong("3. Đơn vị lớn", X, 372);
    NhanTruong("Đơn vị nhỏ", 360, 372);
    NhanTruong("1 lớn = ? nhỏ", 520, 372);
    VeO(33, Rectangle{X, 392, 150, 32}, st.tDvLon, "Hộp", O_TV, 15);
    VeO(34, Rectangle{360, 392, 150, 32}, st.tDvNho, "Viên", O_TV, 15);
    VeO(35, Rectangle{520, 392, 120, 32}, st.tTyLe, "VD: 100", O_SO, 6);

    NhanTruong("4. Giá bán lẻ (đ cho 1 đơn vị nhỏ)", X, 440);
    VeO(36, Rectangle{X, 460, 200, 32}, st.tGia, "VD: 1500", O_SO, 9);

    // Kiểm tra theo thời gian thực
    ThuocMoiNhap in;
    in.ma = st.tMa;
    in.ten = st.tTen;
    in.nhom = st.tNhomMoi.empty() ? st.tNhomChon : st.tNhomMoi;
    in.dvLon = st.tDvLon;
    in.dvNho = st.tDvNho;
    in.strTyLe = st.tTyLe;
    in.strGia = st.tGia;
    Thuoc moi;
    vector<string> loi = KiemTraThuocMoi(app, in, moi);

    DrawRectangleRounded(Rectangle{680, 168, 460, 482}, 0.02f, 4, Color{246, 249, 253, 255});
    DrawRectangleRoundedLines(Rectangle{680, 168, 460, 482}, 0.02f, 4, PMC_BORDER);
    VeChu("XEM TRƯỚC & KIỂM TRA", 700, 182, 13, PMC_BLUE, true);
    float yp = 210;
    auto dongXT = [&](const string& s, Color c, bool bold) {
        VeChu(CatChuoiTheoRong(s, 12, 425, bold).c_str(), 700, yp, 12, c, bold);
        yp += 21;
    };
    if (loi.empty()) {
        dongXT("Thuốc: " + moi.getTenThuoc() + " (" + moi.getMaThuoc() + ")", PMC_TEXT_DARK, true);
        dongXT("Nhóm: " + TenNhomHienThi(moi.getPhanLoai()), PMC_TEXT_DARK, false);
        dongXT("1 " + moi.getDonViLon() + " = " + to_string(moi.getTyLeQuyDoi()) + " " + moi.getDonViNho(), PMC_TEXT_DARK, false);
        dongXT("Giá bán lẻ: " + DinhDangTien(GiaBanLe(&moi)) + " / " + moi.getDonViNho(), PMC_TEXT_DARK, false);
        dongXT("Giá bán 1 " + moi.getDonViLon() + ": " + DinhDangTien((long long)GiaBanLe(&moi) * moi.getTyLeQuyDoi()), PMC_TEXT_DARK, false);
        bool nhomMoi = true;
        for (int i = 0; i < app.soNhom(); ++i) if (app.tenNhom(i) == moi.getPhanLoai()) { nhomMoi = false; break; }
        if (nhomMoi) dongXT("Nhóm \"" + moi.getPhanLoai() + "\" chưa có: sẽ được tạo mới trong cây phân loại.", PMC_ORANGE, true);
        yp += 8;
        dongXT("Thông tin hợp lệ. Thuốc được ghi vào data/thuoc.txt.", PMC_GREEN, true);
    } else {
        int thieu = 0;
        for (size_t i = 0; i < loi.size(); ++i) {
            if (BatDauBang(loi[i], "Thiếu")) { thieu++; continue; }
            VeChuTuDongXuongDong("- LỖI: " + loi[i], 700, yp, 425, 12, PMC_RED, true);
            yp += 21;
        }
        if (thieu > 0) {
            string s = "Còn thiếu:";
            for (size_t i = 0; i < loi.size(); ++i) if (BatDauBang(loi[i], "Thiếu")) s += " [" + loi[i].substr(string("Thiếu ").size()) + "]";
            VeChuTuDongXuongDong(s, 700, yp, 425, 12, PMC_TEXT_MUTED, true);
        }
    }
    VeChuTuDongXuongDong("Sau khi thêm, hệ thống mở sẵn tab \"Nhập 1 lô mới\" với thuốc vừa tạo để bạn nhập tồn kho đầu tiên.",
                         700, 600, 425, 12, PMC_TEXT_MUTED);

    if (VeNut(Rectangle{X, 664, 120, 40}, "Đóng", Color{235, 238, 244, 255}, PMC_TEXT_DARK, 13, true)) {
        st.mo = false;
        g_oFocus = -1;
    }
    bool nhan = false;
    if (loi.empty()) {
        nhan = VeNut(Rectangle{330, 664, 310, 40}, "THÊM THUỐC MỚI", PMC_GREEN, WHITE, 14, true);
        if (enter) nhan = true;
    } else {
        VeNutVoHieu(Rectangle{330, 664, 310, 40}, "THÊM THUỐC MỚI");
    }

    if (nhan && loi.empty()) {
        st.tbOk.clear();
        st.tbLoi.clear();
        if (!app.choPhepGhiFile()) {
            st.tbLoi = "Không thể thêm: dữ liệu chưa nạp đủ nên ứng dụng đang ở chế độ chỉ đọc.";
        } else if (!app.themThuocMoiVaGhiFile(moi, moi.getPhanLoai(), FILE_THUOC)) {
            st.tbLoi = "Không ghi được data/thuoc.txt, thuốc CHƯA được thêm.";
        } else {
            maThuocChon = moi.getMaThuoc();
            thongBao = "Đã thêm thuốc mới " + moi.getTenThuoc() + " (" + moi.getMaThuoc() + ").";

            st.tab = 0;
            st.maThuocChon = moi.getMaThuoc();
            st.timThuoc.clear();
            st.maLo = GoiYMaLo(app);
            st.soLuong.clear();
            st.nsx.clear();
            st.hsd.clear();
            st.giaNhap.clear();
            string tenDaThem = moi.getTenThuoc(), maDaThem = moi.getMaThuoc();
            st.tMa.clear(); st.tTen.clear(); st.tNhomChon.clear(); st.tNhomMoi.clear();
            st.tDvLon.clear(); st.tDvNho.clear(); st.tTyLe.clear(); st.tGia.clear();
            st.tbOk = "Đã thêm thuốc " + tenDaThem + " (" + maDaThem + ") và ghi data/thuoc.txt. Hãy nhập lô đầu tiên cho thuốc này.";
            g_oFocus = 11;
        }
    }
}

// ---------------- TAB 3: SỬA GIÁ BÁN LẺ ----------------
static void VeTabSuaGia(NhapKhoState& st, QuanLyNhaThuoc& app, string& maThuocChon, string& thongBao, bool enter) {
    const float X = 200;
    const Thuoc* th = ChonThuocTrongHopThoai(st, app, 50);

    // 2. Giá mới
    NhanTruong("2. Giá bán lẻ mới (đ cho 1 đơn vị nhỏ)", X, 392);
    VeO(51, Rectangle{X, 412, 200, 32}, st.sgGia, "VD: 2500", O_SO, 9);
    if (th != NULL) {
        VeChu(("Hiện tại: " + DinhDangTien(GiaBanLe(th)) + "/" + th->getDonViNho()).c_str(), 412, 420, 13, PMC_BLUE, true);
    }

    // 3. Lý do
    NhanTruong("3. Lý do đổi giá (bắt buộc, lưu vào lịch sử)", X, 460);
    VeO(52, Rectangle{X, 480, 440, 32}, st.sgLyDo, "VD: Nhà cung cấp tăng giá", O_TV, 100);

    // ---- Kiểm tra theo thời gian thực (controller kiểm tra, giao diện chỉ hiển thị) ----
    long long giaMoi = 0;
    bool coGia = ParseSoNguyen(st.sgGia, giaMoi, 100000000);
    bool thieuLy = TrimStringUI(st.sgLyDo).empty();
    KetQuaDoiGia kt;
    string loiHienThi;
    if (th != NULL && coGia) {
        kt = app.kiemTraDoiGia(th->getMaThuoc(), giaMoi, thieuLy ? string("-") : st.sgLyDo);
        if (!kt.thanhCong) loiHienThi = kt.loi;
    } else if (th != NULL && !st.sgGia.empty()) {
        loiHienThi = "Giá phải là số nguyên từ 1 đến 100,000,000 đ.";
    }
    bool duDieuKien = (th != NULL && coGia && kt.thanhCong && !thieuLy);

    // ---- Khung xem trước ----
    DrawRectangleRounded(Rectangle{680, 168, 460, 482}, 0.02f, 4, Color{246, 249, 253, 255});
    DrawRectangleRoundedLines(Rectangle{680, 168, 460, 482}, 0.02f, 4, PMC_BORDER);
    VeChu("XEM TRƯỚC & KIỂM TRA", 700, 182, 13, PMC_BLUE, true);
    float yp = 210;
    auto dongXT = [&](const string& txt, Color c, bool bold) {
        VeChu(CatChuoiTheoRong(txt, 12, 425, bold).c_str(), 700, yp, 12, c, bold);
        yp += 21;
    };
    if (th != NULL) {
        long long giaCu = GiaBanLe(th);
        int tyLe = th->getTyLeQuyDoi();
        dongXT("Thuốc: " + th->getTenThuoc() + " (" + th->getMaThuoc() + ")", PMC_TEXT_DARK, true);
        dongXT("Giá hiện tại: " + DinhDangTien(giaCu) + "/" + th->getDonViNho() + "  =  " + DinhDangTien(giaCu * tyLe) + "/" + th->getDonViLon(), PMC_TEXT_DARK, false);
        double von = 0.0;
        bool coVon = app.giaVonLoXuatTruoc(th, von);
        if (coVon) dongXT("Giá vốn lô xuất trước (FEFO): " + DinhDangTien((long long)(von + 0.5)) + "/" + th->getDonViNho(), PMC_TEXT_DARK, false);
        if (coGia && giaMoi != giaCu) {
            long long chenh = giaMoi - giaCu;
            char pc[48];
            snprintf(pc, sizeof(pc), " (%+.1f%%)", giaCu > 0 ? chenh * 100.0 / giaCu : 0.0);
            dongXT("Giá mới: " + DinhDangTien(giaMoi) + "/" + th->getDonViNho() + "  =  " + DinhDangTien(giaMoi * tyLe) + "/" + th->getDonViLon(), PMC_GREEN, true);
            dongXT(string("Chênh lệch: ") + (chenh > 0 ? "+" : "-") + DinhDangTien(chenh > 0 ? chenh : -chenh) + pc, chenh > 0 ? PMC_ORANGE : PMC_BLUE, true);
            if (coVon && giaMoi > 0) {
                char bien[96];
                snprintf(bien, sizeof(bien), "Biên lãi trên lô xuất trước: %.1f%%  ->  %.1f%%",
                         giaCu > 0 ? (giaCu - von) * 100.0 / giaCu : 0.0, (giaMoi - von) * 100.0 / giaMoi);
                dongXT(bien, (giaMoi - von) > 0 ? PMC_TEXT_DARK : PMC_RED, false);
            }
        }
        yp += 6;
        if (!loiHienThi.empty()) {
            VeChuTuDongXuongDong("- LỖI: " + loiHienThi, 700, yp, 425, 12, PMC_RED, true);
            yp += 21;
        }
        for (int i = 0; i < kt.canhBao.size(); ++i) {
            VeChuTuDongXuongDong("- Cảnh báo: " + kt.canhBao[i], 700, yp, 425, 12, PMC_ORANGE, true);
            yp += 34;
        }
        if (loiHienThi.empty() && (!coGia || thieuLy)) {
            dongXT(!coGia ? "Nhập giá mới và lý do để đổi giá." : "Nhập lý do đổi giá.", PMC_TEXT_MUTED, false);
        } else if (duDieuKien && kt.canhBao.size() == 0) {
            dongXT("Thông tin hợp lệ. Sẵn sàng đổi giá.", PMC_GREEN, true);
        }

        // Lịch sử đổi giá gần đây của thuốc này
        DynamicArray<BanGhiGia> ls;
        app.layLichSuGia(th->getMaThuoc(), 5, ls);
        float yLs = 520;
        DrawLine(700, (int)yLs - 8, 1120, (int)yLs - 8, PMC_BORDER);
        VeChu("Lịch sử đổi giá gần đây", 700, yLs, 12, PMC_TEXT_MUTED, true);
        yLs += 20;
        if (ls.size() == 0) {
            VeChu("Chưa có lần đổi giá nào.", 700, yLs, 12, PMC_TEXT_MUTED);
        }
        for (int i = 0; i < ls.size(); ++i) {
            const BanGhiGia& bg = ls[i];
            string dong = bg.ngay.toString() + "   " + DinhDangTien(bg.giaCu) + " -> " + DinhDangTien(bg.giaMoi) + "   " + bg.lyDo;
            VeChu(CatChuoiTheoRong(dong, 11, 425).c_str(), 700, yLs, 11, bg.giaMoi > bg.giaCu ? PMC_ORANGE : PMC_TEXT_DARK);
            yLs += 20;
        }
    } else {
        dongXT("Hãy chọn một thuốc ở bên trái.", PMC_TEXT_MUTED, false);
    }

    // ---- Nút ----
    if (VeNut(Rectangle{X, 664, 120, 40}, "Đóng", Color{235, 238, 244, 255}, PMC_TEXT_DARK, 13, true)) {
        st.mo = false;
        g_oFocus = -1;
    }
    bool nhan = false;
    if (duDieuKien) {
        nhan = VeNut(Rectangle{330, 664, 310, 40}, kt.canhBao.size() == 0 ? "ĐỔI GIÁ" : "ĐỔI GIÁ (BỎ QUA CẢNH BÁO)", kt.canhBao.size() == 0 ? PMC_GREEN : PMC_ORANGE, WHITE, 14, true);
        if (enter) nhan = true;
    } else {
        VeNutVoHieu(Rectangle{330, 664, 310, 40}, "ĐỔI GIÁ");
    }

    if (nhan && duDieuKien) {
        st.tbOk.clear();
        st.tbLoi.clear();
        long long giaCu = GiaBanLe(th);
        string tenThuoc = th->getTenThuoc();
        string ma = th->getMaThuoc();
        KetQuaDoiGia r = app.capNhatGiaBanLe(ma, giaMoi, st.sgLyDo);
        if (r.thanhCong) {
            string kq = "Đã đổi giá " + tenThuoc + ": " + DinhDangTien(giaCu) + " -> " + DinhDangTien(giaMoi) + ". Đã ghi data/thuoc.txt và lịch sử giá.";
            for (int i = 0; i < r.canhBao.size(); ++i) kq += " [" + r.canhBao[i] + "]";
            st.tbOk = kq;
            thongBao = "Đã đổi giá " + tenThuoc + " thành " + DinhDangTien(giaMoi) + "/" + th->getDonViNho();
            maThuocChon = ma;
            st.sgGia.clear();
            st.sgLyDo.clear();
            g_oFocus = 51;
        } else {
            st.tbLoi = r.loi;
        }
    }
}

// ---------------- Khung hộp thoại ----------------
static void VeHopThoaiNhapKho(QuanLyNhaThuoc& app, string& maThuocChon, string& thongBao) {
    NhapKhoState& st = g_nk;
    if (!st.mo) return;
    if (st.vuaMo) {
        st.vuaMo = false;
        return;
    }

    g_khoaNenUI = false;       // các nút trong hộp thoại phải nhận được chuột
    g_oClickTrungO = false;

    if (IsKeyPressed(KEY_ESCAPE)) {
        st.mo = false;
        g_oFocus = -1;
        return;
    }
    bool enter = IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER);

    if (IsKeyPressed(KEY_TAB)) {
        vector<int> ids;
        if (st.tab == 0) { int a[] = {10, 11, 12, 13, 14, 15}; ids.assign(a, a + 6); }
        else if (st.tab == 1) { ids.push_back(20); }
        else if (st.tab == 2) { int a[] = {30, 31, 32, 33, 34, 35, 36}; ids.assign(a, a + 7); }
        else { int a[] = {50, 51, 52}; ids.assign(a, a + 3); }
        int pos = -1;
        for (size_t i = 0; i < ids.size(); ++i) if (ids[i] == g_oFocus) pos = (int)i;
        bool shift = IsKeyDown(KEY_LEFT_SHIFT) || IsKeyDown(KEY_RIGHT_SHIFT);
        if (shift) pos = (pos <= 0) ? (int)ids.size() - 1 : pos - 1;
        else pos = (pos + 1) % (int)ids.size();
        g_oFocus = ids[pos];
    }
    if (g_oFocus < 0) {
        while (GetCharPressed() > 0) {}   // không có ô nào nhận chữ: bỏ chữ tồn trong hàng đợi
    }

    // Nền mờ + khung
    DrawRectangle(0, 0, 1340, 780, Color{20, 30, 45, 150});
    DrawRectangleRounded(Rectangle{170, 50, 1000, 700}, 0.02f, 6, PMC_PANEL);
    DrawRectangleRoundedLines(Rectangle{170, 50, 1000, 700}, 0.02f, 6, PMC_BORDER);
    DrawRectangleRounded(Rectangle{170, 50, 1000, 44}, 0.3f, 6, PMC_BLUE);
    VeChu("NHẬP KHO THUỐC", 195, 62, 17, WHITE, true);
    if (VeNut(Rectangle{1110, 56, 50, 32}, "X", Color{225, 70, 70, 255}, WHITE, 14, true)) {
        st.mo = false;
        g_oFocus = -1;
        return;
    }

    // Tab
    const char* tenTab[4] = {"Nhập 1 lô mới", "Nhập từ file TXT", "Thêm thuốc mới", "Sửa giá bán lẻ"};
    const float xTab[4] = {200, 396, 612, 808};
    const float wTab[4] = {190, 210, 190, 170};
    for (int t = 0; t < 4; ++t) {
        bool chon = (st.tab == t);
        if (VeNut(Rectangle{xTab[t], 102, wTab[t], 34}, tenTab[t], chon ? PMC_BLUE : Color{238, 242, 248, 255}, chon ? WHITE : PMC_TEXT_DARK, 13, true)) {
            if (st.tab != t) {
                st.tab = t;
                st.tbOk.clear();
                st.tbLoi.clear();
                g_oFocus = -1;
            }
        }
    }

    // Dải thông báo kết quả
    if (!st.tbLoi.empty()) VeChu(CatChuoiTheoRong(st.tbLoi, 13, 940, true).c_str(), 200, 144, 13, PMC_RED, true);
    else if (!st.tbOk.empty()) VeChu(CatChuoiTheoRong(st.tbOk, 13, 940, true).c_str(), 200, 144, 13, PMC_GREEN, true);

    if (st.tab == 0) VeTabNhapMotLo(st, app, maThuocChon, thongBao, enter);
    else if (st.tab == 1) VeTabNhapTuFile(st, app, maThuocChon, thongBao, enter);
    else if (st.tab == 2) VeTabThuocMoi(st, app, maThuocChon, thongBao, enter);
    else VeTabSuaGia(st, app, maThuocChon, thongBao, enter);

    VeChu("Esc: đóng  |  Tab: chuyển ô  |  Enter: xác nhận  |  Cmd/Ctrl+V: dán  |  Cmd/Ctrl+Backspace: xóa cả ô", 200, 722, 11, PMC_TEXT_MUTED);

    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && !g_oClickTrungO) {
        // Bấm ra ngoài mọi ô nhập: bỏ focus
        g_oFocus = -1;
    }
}

// Kéo-thả file .txt vào cửa sổ (đang ở trang Kho) = mở thẳng tab nhập từ file và kiểm tra luôn
static void XuLyKeoThaFile(const QuanLyNhaThuoc& app, int trang) {
    if (!IsFileDropped()) return;
    FilePathList f = LoadDroppedFiles();
    if (f.count > 0 && trang == TRANG_KHO) {
        NhapKhoState& st = g_nk;
        st.mo = true;
        st.tab = 1;
        st.duongDan = f.paths[0];
        g_oFocus = -1;
        DocFileNhap(st, app);
    }
    UnloadDroppedFiles(f);
}

// Thêm vào giỏ: gộp vào dòng cùng (mã thuốc, đơn vị) nếu đã có
static void ThemVaoGio(DynamicArray<DongDonHang>& gio, const string& ma, int soLuong, bool lon, long long donGia) {
    for (int i = 0; i < gio.size(); ++i) {
        if (gio[i].maThuoc == ma && gio[i].laDonViLon == lon) {
            gio[i].soLuong += soLuong;
            gio[i].donGiaKhiThem = donGia;      // thêm món lần nữa nghĩa là đã nhìn thấy giá hiện tại
            return;
        }
    }
    gio.push(DongDonHang(ma, soLuong, lon, donGia));
}

// ==============================================================================
// HÀM CHÍNH
// ==============================================================================
int main() {
    const int screenWidth = 1340;
    const int screenHeight = 780;

    SetConfigFlags(FLAG_WINDOW_HIGHDPI | FLAG_MSAA_4X_HINT);
    InitWindow(screenWidth, screenHeight, "PBL Pharmacity - Quản Lý Nhà Thuốc GPP");
    SetTargetFPS(60);
    SetExitKey(KEY_NULL);   // Esc chỉ dùng để xóa ô tìm kiếm / đóng hộp thoại, không được làm thoát ứng dụng

    NapFontThongMinh();

    // Controller là nguồn dữ liệu DUY NHẤT: nạp file vào các cấu trúc dữ liệu tự cài đặt.
    // Giao diện chỉ đọc lại qua các hàm truy vấn của controller, không giữ bản sao dữ liệu.
    QuanLyNhaThuoc app;
    app.datNgayHienTai(LayNgayHienTai());
    app.docDanhMucThuocTuFile(FILE_THUOC);
    app.docLoThuocTuFile(FILE_LO);
    app.docGiaoDichTuFile(FILE_GIAO_DICH);
    app.docLichSuGiaTuFile(FILE_LICH_SU_GIA);     // lịch sử đổi giá (chỉ thêm, không sửa/xóa)

    // ---- Trạng thái thao tác của giao diện ----
    int trang = TRANG_KHO;
    int trangTruoc = -1;
    string nhomLoc = "ALL";
    string tuKhoaKho;                     // ô tìm thuốc ở trang Kho
    const int ID_TIM_KHO = 41;
    string maThuocChon;                   // thuốc đang chọn ở trang Kho (xem lô); lưu theo MÃ nên không bị lệch khi dữ liệu đổi
    string thongBao = "Hệ thống PBL Pharmacity đã sẵn sàng phục vụ.";

    // Ô tìm kiếm thuốc ở trang Bán hàng (Style KiotViet / Pharmacity)
    const int ID_TIM_BAN_HANG = 40;
    string tuKhoaTimKiem = "";

    // Giỏ hàng bán hàng đa mặt hàng (POS Cart): chỉ gồm DongDonHang (mã thuốc, số lượng, đơn vị)
    DynamicArray<DongDonHang> gioHang;
    string maDangChonBan;                 // thuốc đang chọn để thêm vào giỏ
    int soLuongThem = 10;
    bool chonDonViLon = false;
    bool daThanhToanDon = false;
    string maHoaDonVuaBan;

    BoNhoDemGiaoDien boNho;               // bộ nhớ đệm truy vấn (tự làm mới theo app.phienBan())
    int namBaoCao = app.ngayHienTai().nam;   // kỳ báo cáo đang xem: năm...
    int thangBaoCao = 0;                     // ...và tháng (0 = cả năm)

    if (!app.choPhepGhiFile()) {
        thongBao = "[Lỗi] Không đọc đủ data/thuoc.txt và data/lothuoc.txt - ứng dụng sẽ KHÔNG ghi đè file lô.";
    } else {
        int soDongLoi = 0;
        app.layDongLoLoi(soDongLoi);
        if (soDongLoi > 0) {
            thongBao = "[Cảnh báo] " + to_string(soDongLoi) + " dòng lô lỗi/không khớp thuốc (HSD sai...) - đã giữ nguyên trong file.";
        }
    }

    // Đơn trước đã thanh toán mà nhân viên tiếp tục thêm hàng -> tự mở đơn mới (tránh bán lại món cũ)
    auto batDauDonMoiNeuCan = [&]() {
        if (daThanhToanDon) {
            gioHang.clear();
            daThanhToanDon = false;
        }
    };

    // ================= VÒNG LẶP ĐỒ HỌA CHÍNH =================
    while (!WindowShouldClose()) {

        // Sang ngày mới khi ứng dụng đang mở: cập nhật ngày làm việc (hạn dùng, tồn bán được, cảnh báo đổi theo)
        {
            NgayThang homNay = LayNgayHienTai();
            if (!(homNay == app.ngayHienTai())) app.datNgayHienTai(homNay);
        }

        // Vào trang Bán hàng: ô tìm kiếm nhận phím, bỏ các phím còn tồn trong hàng đợi
        if (trang != trangTruoc) {
            trangTruoc = trang;
            if (trang == TRANG_BAN_HANG) {
                g_oFocus = ID_TIM_BAN_HANG;
                while (GetCharPressed() > 0) {}
                while (GetKeyPressed() > 0) {}
            }
        }

        // Chỉ truy vấn lại controller khi dữ liệu hoặc bộ lọc đổi
        LamMoiBoNhoDem(boNho, app, nhomLoc, tuKhoaTimKiem, namBaoCao, thangBaoCao, tuKhoaKho);

        BeginDrawing();
        ClearBackground(PMC_BG);

        XuLyKeoThaFile(app, trang);           // kéo-thả file .txt vào cửa sổ để nhập hàng loạt
        g_khoaNenUI = g_nk.mo;                // hộp thoại mở: chặn thao tác lên màn hình phía sau

        // ================= 1. THANH HEADER PBL PHARMACITY =================
        DrawRectangle(0, 0, screenWidth, 58, PMC_BLUE);

        // Logo thương hiệu PBL Pharmacity
        VeChu("PBL", 25, 14, 25, WHITE, true);
        VeChu("Pharmacity", 78, 14, 25, PMC_GREEN, true);
        VeChu("|  Hệ Thống Nhà Thuốc Chuẩn GPP", 215, 20, 14, Color{220, 240, 255, 255});

        // 4 Nút Menu KiotViet / Pharmacity
        if (VeNut(Rectangle{580, 10, 175, 38}, "Kho Thuốc & Lô", (trang == TRANG_KHO ? PMC_BLUE_DARK : PMC_BLUE), WHITE, 14, true)) {
            trang = TRANG_KHO;
        }

        string textTabBan = "Bán Hàng (" + to_string(gioHang.size()) + " món)";
        if (VeNut(Rectangle{765, 10, 185, 38}, textTabBan.c_str(), (trang == TRANG_BAN_HANG ? PMC_BLUE_DARK : PMC_BLUE), WHITE, 14, true)) {
            trang = TRANG_BAN_HANG;
        }

        // Số lô cận hạn + đã hết hạn: đếm bằng BST cảnh báo (không duyệt toàn bộ kho)
        int soLoCanhBao = boNho.soHetHan + boNho.soSapHetHan;

        string textCanHan = "Cảnh Báo Hạn (" + to_string(soLoCanhBao) + ")";
        Color colCanHan = (soLoCanhBao > 0) ? Color{255, 230, 110, 255} : WHITE;
        if (VeNut(Rectangle{960, 10, 175, 38}, textCanHan.c_str(), (trang == TRANG_CANH_BAO ? PMC_BLUE_DARK : PMC_BLUE), colCanHan, 14, true)) {
            trang = TRANG_CANH_BAO;
        }

        if (VeNut(Rectangle{1145, 10, 175, 38}, "Báo Cáo Doanh Thu", (trang == TRANG_BAO_CAO ? PMC_BLUE_DARK : PMC_BLUE), WHITE, 14, true)) {
            trang = TRANG_BAO_CAO;
        }

        // ================= 2. NỘI DUNG TỪNG MÀN HÌNH =================
        switch (trang) {

            // -----------------------------------------------------------------
            // TRANG 1: KHO THUỐC & LÔ HÀNG (2 TẦNG CHI TIẾT)
            // -----------------------------------------------------------------
            case TRANG_KHO: {
                // Thuốc đang xem lô: tra bảng băm theo mã (mặc định là thuốc đầu danh sách)
                const Thuoc* thuocChon = app.timThuoc(maThuocChon);
                if (thuocChon == NULL && !boNho.dsKho.empty()) {
                    thuocChon = boNho.dsKho[0];
                    maThuocChon = thuocChon->getMaThuoc();
                }

                // SIDEBAR TRÁI
                DrawRectangleRounded(Rectangle{20, 72, 255, 680}, 0.02f, 4, PMC_PANEL);
                DrawRectangleRoundedLines(Rectangle{20, 72, 255, 680}, 0.02f, 4, PMC_BORDER);

                DrawRectangleRounded(Rectangle{20, 72, 255, 38}, 0.02f, 4, PMC_BLUE);
                VeChu("DANH MỤC NHÓM THUỐC", 40, 83, 13, WHITE, true);

                // Tồn theo nhóm đọc từ CÂY N-ARY của controller (đã cộng dồn từ lá lên gốc bằng duyệt hậu tự)
                Color nenNhom = Color{248, 250, 252, 255};
                if (VeNut(Rectangle{30, 125, 235, 38}, ("Tất Cả Thuốc (" + to_string(app.tonKhoToanKho()) + " viên)").c_str(), (nhomLoc == "ALL" ? PMC_BLUE_LIGHT : nenNhom), (nhomLoc == "ALL" ? PMC_BLUE : PMC_TEXT_DARK), 13, nhomLoc == "ALL")) {
                    nhomLoc = "ALL";
                }

                // Danh sách nhóm cuộn được: hiện 9 nhóm cùng lúc, lăn chuột hoặc kéo thanh trượt để xem các nhóm còn lại
                static int dauNhom = 0;
                const int SO_NHOM_HIEN = 9;
                VeThanhTruot(2, Rectangle{267, 172, 6, 47.0f * (SO_NHOM_HIEN - 1) + 38}, Rectangle{30, 172, 238, 47.0f * SO_NHOM_HIEN},
                             app.soNhom(), SO_NHOM_HIEN, dauNhom);
                for (int k = dauNhom; k < app.soNhom() && k < dauNhom + SO_NHOM_HIEN; ++k) {
                    const string& tenNhom = app.tenNhom(k);
                    bool chon = (nhomLoc == tenNhom);
                    string nhan = TenNhomHienThi(tenNhom) + " (" + to_string(app.xemTonKhoNhom(tenNhom)) + ")";
                    if (VeNut(Rectangle{30, 172.0f + 47.0f * (float)(k - dauNhom), 233, 38}, nhan.c_str(), (chon ? PMC_BLUE_LIGHT : nenNhom), (chon ? PMC_BLUE : PMC_TEXT_DARK), 13, chon)) {
                        nhomLoc = tenNhom;
                    }
                }
                if (app.soNhom() > SO_NHOM_HIEN) {
                    VeChu(("Nhóm " + to_string(dauNhom + 1) + "-" + to_string(min(app.soNhom(), dauNhom + SO_NHOM_HIEN)) + " / " + to_string(app.soNhom()) + " (cuộn chuột)").c_str(),
                          42, 598, 11, PMC_TEXT_MUTED);
                }

                // Trạng thái hạn dùng (đặt cố định ở đáy sidebar để không đè lên danh sách nhóm)
                float yBox = 632;
                DrawRectangleRounded(Rectangle{30, yBox, 235, 112}, 0.05f, 4, Color{248, 250, 252, 255});
                DrawRectangleRoundedLines(Rectangle{30, yBox, 235, 112}, 0.05f, 4, PMC_BORDER);
                VeChu("Trạng thái hạn dùng:", 42, yBox + 8, 12, PMC_TEXT_MUTED, true);
                if (soLoCanhBao > 0) {
                    float yDong = yBox + 28;
                    if (boNho.soHetHan > 0) {
                        VeChu(("Có " + to_string(boNho.soHetHan) + " lô ĐÃ HẾT HẠN (chặn bán)").c_str(), 42, yDong, 12, PMC_RED, true);
                        yDong += 20;
                    }
                    if (boNho.soSapHetHan > 0) {
                        VeChu(("Có " + to_string(boNho.soSapHetHan) + " lô cận hạn (<= " + to_string(app.soNgayCanhBao()) + " ngày)").c_str(), 42, yDong, 12, PMC_RED, true);
                    }
                    if (VeNut(Rectangle{42, yBox + 78, 150, 26}, "Xem chi tiết >>", Color{255, 235, 235, 255}, PMC_RED, 12, true)) {
                        trang = TRANG_CANH_BAO;
                    }
                } else {
                    VeChu("Kho thuốc an toàn", 42, yBox + 38, 13, PMC_GREEN, true);
                    VeChu("Không còn lô nào cận hạn.", 42, yBox + 60, 12, PMC_TEXT_MUTED);
                }

                // TẦNG TRÊN: BẢNG DANH MỤC THUỐC (cao 330: hiện 7 thuốc cùng lúc, còn lại xem bằng thanh trượt hoặc ô tìm)
                DrawRectangleRounded(Rectangle{290, 72, 1030, 330}, 0.02f, 4, PMC_PANEL);
                DrawRectangleRoundedLines(Rectangle{290, 72, 1030, 330}, 0.02f, 4, PMC_BORDER);

                VeChu("Danh Mục Thuốc Trong Kho", 310, 86, 17, PMC_TEXT_DARK, true);
                if (VeNut(Rectangle{540, 80, 120, 34}, "+ Nhập Lô Mới", PMC_ORANGE, WHITE, 13, true)) {
                    MoHopThoaiNhapKho(0, app, maThuocChon);
                }
                if (VeNut(Rectangle{668, 80, 140, 34}, "Nhập Từ File TXT", PMC_BLUE, WHITE, 13, true)) {
                    MoHopThoaiNhapKho(1, app, maThuocChon);
                }
                if (VeNut(Rectangle{816, 80, 120, 34}, "+ Thuốc Mới", PMC_BLUE, WHITE, 13, true)) {
                    MoHopThoaiNhapKho(2, app, maThuocChon);
                }

                // Ô tìm thuốc trong kho (tên hoặc mã, không phân biệt dấu). Khi hộp thoại đang mở thì không nhận phím/chuột.
                Rectangle recTimKho = Rectangle{945, 82, 175, 30};
                if (!g_khoaNenUI) {
                    VeO(ID_TIM_KHO, recTimKho, tuKhoaKho, "Tìm thuốc trong kho...", O_TIM, 40);
                    if (g_oFocus == ID_TIM_KHO && IsKeyPressed(KEY_ESCAPE)) tuKhoaKho.clear();
                    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && g_oFocus == ID_TIM_KHO && !CheckCollisionPointRec(GetMousePosition(), recTimKho)) {
                        g_oFocus = -1;
                    }
                }

                if (VeNut(Rectangle{1130, 80, 175, 34}, "+ Đến Quầy Bán Hàng", PMC_GREEN, WHITE, 13, true)) {
                    trang = TRANG_BAN_HANG;
                }

                DrawRectangle(290, 126, 1030, 36, PMC_BLUE_LIGHT);
                DrawLine(290, 162, 1320, 162, PMC_BORDER);
                VeChu("Mã Thuốc", 310, 137, 13, PMC_BLUE, true);
                VeChu("Tên Thuốc", 410, 137, 13, PMC_BLUE, true);
                VeChu("Nhóm Thuốc", 650, 137, 13, PMC_BLUE, true);
                VeChu("Đơn Vị", 810, 137, 13, PMC_BLUE, true);
                VeChu("Giá Bán Lẻ", 920, 137, 13, PMC_BLUE, true);
                VeChu("Tồn Kho", 1030, 137, 13, PMC_BLUE, true);
                VeChu("Thao Tác", 1180, 137, 13, PMC_BLUE, true);

                // Danh sách thuốc theo nhóm + từ khóa lấy từ bộ nhớ đệm (con trỏ Thuoc* trỏ thẳng vào bảng băm)
                float yRow = 172;
                static int dauBangThuoc = 0;
                static string khoaKhoTruoc;
                {
                    string khoa = nhomLoc + "|" + tuKhoaKho;
                    if (khoa != khoaKhoTruoc) {          // đổi nhóm hoặc từ khóa: về đầu danh sách
                        khoaKhoTruoc = khoa;
                        dauBangThuoc = 0;
                    }
                }
                const vector<const Thuoc*>& dsKho = boNho.dsKho;
                const int SO_DONG_KHO = 7;
                VeThanhTruot(3, Rectangle{1307, 172, 6, 32.0f * SO_DONG_KHO}, Rectangle{290, 126, 1030, 276}, (int)dsKho.size(), SO_DONG_KHO, dauBangThuoc);
                if (dsKho.empty()) {
                    VeChu("Không có thuốc nào khớp bộ lọc.", 310, 190, 13, PMC_TEXT_MUTED);
                } else {
                    string ptKho = to_string(dauBangThuoc + 1) + "-" + to_string(min((int)dsKho.size(), dauBangThuoc + SO_DONG_KHO)) +
                                   " / " + to_string(dsKho.size()) + " thuốc";
                    VeChu(ptKho.c_str(), 945, 115, 10, PMC_TEXT_MUTED);
                }
                for (int vi = dauBangThuoc; vi < (int)dsKho.size() && vi < dauBangThuoc + SO_DONG_KHO; ++vi) {
                    const Thuoc* t = dsKho[vi];

                    bool dangChon = (t == thuocChon);
                    Rectangle rowRec = Rectangle{291, yRow - 4, 1010, 32};

                    if (CheckCollisionPointRec(GetMousePosition(), rowRec) && IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && !g_khoaNenUI) {
                        maThuocChon = t->getMaThuoc();
                        dangChon = true;
                    }

                    if (dangChon) {
                        DrawRectangleRec(rowRec, Color{235, 245, 255, 255});
                    }

                    VeChu(t->getMaThuoc().c_str(), 310, yRow + 2, 13, PMC_BLUE, true);
                    VeChu(t->getTenThuoc().c_str(), 410, yRow + 2, 13, PMC_TEXT_DARK, true);

                    string tenNhomHienThi = TenNhomHienThi(t->getPhanLoai());
                    VeChu(tenNhomHienThi.c_str(), 650, yRow + 2, 13, PMC_TEXT_MUTED);

                    VeChu((t->getDonViLon() + "/" + t->getDonViNho()).c_str(), 810, yRow + 2, 13, PMC_TEXT_DARK);
                    VeChu(DinhDangTien(GiaBanLe(t)).c_str(), 920, yRow + 2, 13, PMC_TEXT_DARK);

                    int tonHienTai = app.tonBanDuoc(t);                         // tổng tồn các lô CÒN HẠN trên cây BST_FEFO
                    int tonHetHan = t->tinhTongTonKho() - tonHienTai;
                    VeChu((to_string(tonHienTai) + " viên").c_str(), 1030, yRow + 2, 13, (tonHienTai < 100 ? PMC_ORANGE : PMC_TEXT_DARK), true);
                    if (tonHetHan > 0) {
                        VeChu(("(+" + to_string(tonHetHan) + " hết hạn)").c_str(), 1030, yRow + 16, 10, PMC_RED);
                    }

                    if (VeNut(Rectangle{1110, yRow - 1, 70, 24}, "Xem Lô", (dangChon ? PMC_BLUE : Color{240, 245, 250, 255}), (dangChon ? WHITE : PMC_BLUE), 11, true)) {
                        maThuocChon = t->getMaThuoc();
                    }
                    if (VeNut(Rectangle{1186, yRow - 1, 70, 24}, "Sửa giá", Color{255, 243, 224, 255}, PMC_ORANGE, 11, true)) {
                        maThuocChon = t->getMaThuoc();
                        g_nk.maThuocChon = maThuocChon;          // mở thẳng tab Sửa giá với đúng thuốc này
                        g_nk.sgGia.clear();
                        g_nk.sgLyDo.clear();
                        MoHopThoaiNhapKho(3, app, maThuocChon);
                    }

                    DrawLine(290, (int)yRow + 28, 1300, (int)yRow + 28, Color{242, 244, 246, 255});
                    yRow += 32;
                }

                // TẦNG DƯỚI: BẢNG CHI TIẾT CÁC LÔ CỦA THUỐC ĐANG CHỌN (FEFO)
                DrawRectangleRounded(Rectangle{290, 414, 1030, 338}, 0.02f, 4, PMC_PANEL);
                DrawRectangleRoundedLines(Rectangle{290, 414, 1030, 338}, 0.02f, 4, PMC_BORDER);

                // Thuốc vừa đổi sau khi bấm ở bảng trên: lấy lại theo mã
                thuocChon = app.timThuoc(maThuocChon);
                if (thuocChon != NULL) {
                    string tieuDeLo = "Chi Tiết Các Lô Của Thuốc: " + thuocChon->getTenThuoc() + " (" + thuocChon->getMaThuoc() + ")";
                    VeChu(tieuDeLo.c_str(), 310, 428, 16, PMC_BLUE, true);
                    VeChu("Khi xuất kho, hệ thống ưu tiên lô có hạn sử dụng gần nhất.", 310, 452, 12, PMC_TEXT_MUTED);

                    DrawRectangle(290, 476, 1030, 36, Color{245, 248, 252, 255});
                    DrawLine(290, 512, 1320, 512, PMC_BORDER);
                    VeChu("Mã Lô", 310, 487, 13, PMC_TEXT_DARK, true);
                    VeChu("Ngày Sản Xuất", 420, 487, 13, PMC_TEXT_DARK, true);
                    VeChu("Hạn Sử Dụng", 570, 487, 13, PMC_TEXT_DARK, true);
                    VeChu("Giá Vốn Nhập", 720, 487, 13, PMC_TEXT_DARK, true);
                    VeChu("Số Lượng Tồn", 870, 487, 13, PMC_TEXT_DARK, true);
                    VeChu("Trạng Thái Ưu Tiên Xuất Kho", 1020, 487, 13, PMC_TEXT_DARK, true);

                    // Các lô nằm trong cây BST_FEFO của thuốc: duyệt giữa cho ra thứ tự hạn dùng tăng dần (đúng thứ tự xuất)
                    static int dauBangLo = 0;
                    static string thuocLoTruoc;
                    if (thuocLoTruoc != maThuocChon) {
                        dauBangLo = 0;
                        thuocLoTruoc = maThuocChon;
                    }
                    const int SO_DONG_LO = 6;
                    int tongLo = thuocChon->demSoLo();                           // O(1): cây đếm sẵn số nút
                    VeThanhTruot(4, Rectangle{1307, 524, 6, 38.0f * SO_DONG_LO - 8}, Rectangle{290, 414, 1030, 338}, tongLo, SO_DONG_LO, dauBangLo);
                    if (tongLo > SO_DONG_LO) {
                        string ptLo = to_string(dauBangLo + 1) + "-" + to_string(min(tongLo, dauBangLo + SO_DONG_LO)) +
                                      " / " + to_string(tongLo) + " lô (cuộn chuột)";
                        VeChu(ptLo.c_str(), 1150, 432, 11, PMC_TEXT_MUTED);
                    }

                    float yLo = 524;
                    int stt = 0;
                    bool daGapLoUuTien = false;           // lô CÒN HẠN đầu tiên theo thứ tự FEFO là lô được xuất trước
                    NgayThang homNay = app.ngayHienTai();
                    int soNgayCanhBao = app.soNgayCanhBao();
                    auto veMotLo = [&](const LoThuoc& lo) {
                        TrangThaiHan tt = lo.trangThaiHan(homNay, soNgayCanhBao);
                        bool uuTien = (tt != HAN_HET_HAN && !daGapLoUuTien);
                        if (uuTien) daGapLoUuTien = true;
                        int i = stt++;
                        if (i < dauBangLo || i >= dauBangLo + SO_DONG_LO) return;

                        VeChu(lo.getMaLo().c_str(), 310, yLo, 13, PMC_BLUE, true);
                        VeChu(lo.getNgaySanXuat().toString().c_str(), 420, yLo, 13, PMC_TEXT_DARK);
                        VeChu(lo.getHanSuDung().toString().c_str(), 570, yLo, 13, (tt != HAN_AN_TOAN ? PMC_RED : PMC_TEXT_DARK), true);
                        VeChu(DinhDangTien((long long)(lo.getGiaNhap() + 0.5)).c_str(), 720, yLo, 13, PMC_TEXT_DARK);
                        VeChu((to_string(lo.getSoLuongTon()) + " viên").c_str(), 870, yLo, 13, PMC_TEXT_DARK, true);

                        if (tt == HAN_HET_HAN) {
                            DrawRectangleRounded(Rectangle{1015, yLo - 3, 275, 26}, 0.2f, 4, Color{255, 215, 215, 255});
                            VeChu("ĐÃ HẾT HẠN - KHÔNG ĐƯỢC BÁN", 1025, yLo + 2, 11, PMC_RED, true);
                        } else if (uuTien) {
                            if (tt == HAN_CAN_HAN) {
                                DrawRectangleRounded(Rectangle{1015, yLo - 3, 275, 26}, 0.2f, 4, Color{255, 235, 235, 255});
                                VeChu("BÁN GẤP: CẬN HẠN SẮP HẾT", 1025, yLo + 2, 11, PMC_RED, true);
                            } else {
                                DrawRectangleRounded(Rectangle{1015, yLo - 3, 275, 26}, 0.2f, 4, PMC_GREEN_LIGHT);
                                VeChu("Ưu tiên xuất trước (hạn gần nhất)", 1025, yLo + 2, 11, PMC_GREEN, true);
                            }
                        } else {
                            VeChu("Hạn xa an toàn", 1020, yLo + 2, 12, PMC_TEXT_MUTED);
                        }

                        DrawLine(290, (int)yLo + 32, 1300, (int)yLo + 32, Color{242, 244, 246, 255});
                        yLo += 38;
                    };
                    thuocChon->duyetLo(veMotLo);
                }
                break;
            }

            // -----------------------------------------------------------------
            // TRANG 2: BÁN HÀNG POS (CÓ THANH TÌM KIẾM THUỐC KIOTVIET / PHARMACITY)
            // -----------------------------------------------------------------
            case TRANG_BAN_HANG: {
                // Thuốc đang chọn để thêm vào giỏ: tra bảng băm theo mã (mặc định là thuốc đầu danh sách)
                const Thuoc* thuocBan = app.timThuoc(maDangChonBan);
                if (thuocBan == NULL && app.soThuoc() > 0) {
                    thuocBan = app.thuocThu(0);
                    maDangChonBan = thuocBan->getMaThuoc();
                }

                // --- CỘT TRÁI: THANH TÌM KIẾM & DANH SÁCH THUỐC & BỘ CHỌN SỐ LƯỢNG ---
                DrawRectangleRounded(Rectangle{20, 72, 420, 680}, 0.02f, 4, PMC_PANEL);
                DrawRectangleRoundedLines(Rectangle{20, 72, 420, 680}, 0.02f, 4, PMC_BORDER);

                VeChu("CHỌN THUỐC BÁN HÀNG", 35, 84, 13, PMC_BLUE, true);

                // THANH TÌM KIẾM INPUT (Style KiotViet / Pharmacity) - Luôn sẵn sàng gõ.
                // Dùng chung bộ xử lý bàn phím NhapVaoO với các ô trong hộp thoại.
                Rectangle recSearch = Rectangle{35, 104, 390, 42};
                g_oFocus = ID_TIM_BAN_HANG;
                if (!g_khoaNenUI) {
                    if (IsKeyPressed(KEY_ESCAPE)) tuKhoaTimKiem.clear();
                    NhapVaoO(tuKhoaTimKiem, O_TIM, 60);
                }

                DrawRectangleRounded(recSearch, 0.15f, 4, Color{250, 253, 255, 255});
                DrawRectangleRoundedLines(recSearch, 0.15f, 4, PMC_BLUE);

                // Icon kính lúp tìm kiếm
                VeChu("[*]", 45, 116, 15, PMC_BLUE, true);

                // Nội dung gõ tìm kiếm
                if (tuKhoaTimKiem.empty()) {
                    if (fmod(GetTime(), 1.0) < 0.5) {
                        VeChu("|", 72, 115, 15, PMC_BLUE, true);
                    }
                    VeChu("Gõ tên, mã thuốc (vd: Para, Amo, TH01)...", 82, 117, 13, PMC_TEXT_MUTED);
                } else {
                    VeChu(tuKhoaTimKiem.c_str(), 75, 117, 14, PMC_TEXT_DARK, true);
                    float tw = DoDoRongChu(tuKhoaTimKiem.c_str(), 14, true);
                    if (fmod(GetTime(), 1.0) < 0.5) {
                        VeChu("|", 77 + tw, 115, 15, PMC_BLUE, true);
                    }

                    // Nút [Xóa]
                    if (VeNut(Rectangle{380, 111, 38, 28}, "Xóa", Color{255, 235, 235, 255}, PMC_RED, 11, true)) {
                        tuKhoaTimKiem.clear();
                    }
                }

                // Kết quả tìm đã được lọc sẵn trong bộ nhớ đệm (tìm kiếm thông minh không phân biệt dấu)
                const vector<const Thuoc*>& ketQuaTim = boNho.ketQuaTim;

                // Nhấn Enter chọn ngay kết quả đầu tiên
                if (IsKeyPressed(KEY_ENTER) && !tuKhoaTimKiem.empty() && !ketQuaTim.empty()) {
                    thuocBan = ketQuaTim[0];
                    maDangChonBan = thuocBan->getMaThuoc();
                }

                // Danh sách kết quả tìm kiếm (Mỗi item như 1 card sản phẩm KiotViet)
                float yItem = 156;
                static int dauKetQua = 0;
                static string tuKhoaKetQuaTruoc;
                if (tuKhoaKetQuaTruoc != tuKhoaTimKiem) {
                    tuKhoaKetQuaTruoc = tuKhoaTimKiem;
                    dauKetQua = 0;
                }
                const int SO_KET_QUA = 5;
                VeThanhTruot(1, Rectangle{429, 156, 6, 270}, Rectangle{35, 156, 400, 275}, (int)ketQuaTim.size(), SO_KET_QUA, dauKetQua);
                int cuoiKetQua = min((int)ketQuaTim.size(), dauKetQua + SO_KET_QUA);
                if ((int)ketQuaTim.size() > SO_KET_QUA) {
                    VeChu(("Thuốc " + to_string(dauKetQua + 1) + "-" + to_string(cuoiKetQua) + " / " + to_string(ketQuaTim.size())).c_str(), 318, 86, 11, PMC_TEXT_MUTED, true);
                }

                if (ketQuaTim.empty()) {
                    VeChu("Không tìm thấy loại thuốc nào phù hợp!", 45, 180, 13, PMC_RED);
                }

                for (int idx = dauKetQua; idx < cuoiKetQua; ++idx) {
                    const Thuoc* t = ketQuaTim[idx];
                    bool dangChon = (t == thuocBan);
                    Rectangle itemRec = Rectangle{35, yItem, 390, 50};

                    if (CheckCollisionPointRec(GetMousePosition(), itemRec) && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
                        maDangChonBan = t->getMaThuoc();
                        thuocBan = t;
                        dangChon = true;
                    }

                    Color bgItem = dangChon ? Color{232, 244, 255, 255} : Color{250, 252, 254, 255};
                    DrawRectangleRounded(itemRec, 0.12f, 4, bgItem);
                    DrawRectangleRoundedLines(itemRec, 0.12f, 4, (dangChon ? PMC_BLUE : PMC_BORDER));

                    // Tên thuốc + Đơn vị tag
                    VeChu(t->getTenThuoc().c_str(), 45, yItem + 7, 13, (dangChon ? PMC_BLUE : PMC_TEXT_DARK), true);
                    DrawRectangleRounded(Rectangle{270, yItem + 6, 45, 18}, 0.2f, 4, PMC_GREEN_LIGHT);
                    VeChu(t->getDonViNho().c_str(), 276, yItem + 8, 10, PMC_GREEN, true);

                    // Mã & Tồn kho (tồn bán được = các lô còn hạn)
                    string sub = "Mã: " + t->getMaThuoc() + "  |  Tồn: " + to_string(app.tonBanDuoc(t)) + " " + t->getDonViNho();
                    VeChu(sub.c_str(), 45, yItem + 28, 11, PMC_TEXT_MUTED);

                    // Giá bán bên phải
                    VeChu(DinhDangTien(GiaBanLe(t)).c_str(), 320, yItem + 8, 13, PMC_BLUE, true);

                    // Nút bấm thêm nhanh vào giỏ hàng [+]
                    if (VeNut(Rectangle{325, yItem + 26, 90, 20}, "+ Thêm Nhanh", (dangChon ? PMC_BLUE : Color{235, 242, 250, 255}), (dangChon ? WHITE : PMC_BLUE), 10, true)) {
                        maDangChonBan = t->getMaThuoc();
                        thuocBan = t;
                        // Thêm ngay 1 đơn vị nhỏ vào giỏ hàng
                        batDauDonMoiNeuCan();
                        int daTrongGio = TongVienTrongGio(gioHang, app, t->getMaThuoc());
                        int tonBan = app.tonBanDuoc(t);
                        if (tonBan < daTrongGio + 1) {
                            thongBao = "[Cảnh báo] Thuốc " + t->getTenThuoc() + " không đủ tồn bán được (còn " + to_string(tonBan) +
                                       " " + t->getDonViNho() + ", trong giỏ đã có " + to_string(daTrongGio) + ")!";
                        } else {
                            ThemVaoGio(gioHang, t->getMaThuoc(), 1, false, DonGiaDong(t, false));
                            thongBao = "Đã thêm nhanh 1 " + t->getDonViNho() + " " + t->getTenThuoc() + " vào giỏ!";
                        }
                    }

                    yItem += 55;
                }

                // KHUNG TÙY CHỈNH THUỐC ĐANG CHỌN (SỐ LƯỢNG & ĐƠN VỊ)
                DrawRectangleRounded(Rectangle{35, 435, 390, 215}, 0.04f, 4, Color{245, 248, 253, 255});
                DrawRectangleRoundedLines(Rectangle{35, 435, 390, 215}, 0.04f, 4, PMC_BORDER);

                if (thuocBan != NULL) {
                    string dangChonTen = "Thuốc đang chọn: " + thuocBan->getTenThuoc();
                    VeChu(dangChonTen.c_str(), 48, 448, 13, PMC_BLUE, true);

                    string thongTinGiaTon = "Giá: " + DinhDangTien(GiaBanLe(thuocBan)) + " | Tồn: " + to_string(app.tonBanDuoc(thuocBan)) + " " + thuocBan->getDonViNho();
                    VeChu(thongTinGiaTon.c_str(), 48, 470, 11, PMC_TEXT_MUTED);

                    VeChu("Số lượng cần thêm:", 48, 498, 12, PMC_TEXT_MUTED);

                    // Nút [-] và [+] số lượng
                    if (VeNut(Rectangle{48, 520, 34, 30}, "-", Color{230, 235, 242, 255}, PMC_TEXT_DARK, 16, true)) {
                        if (soLuongThem > 1) soLuongThem -= 1;
                    }
                    DrawRectangle(86, 520, 55, 30, WHITE);
                    DrawRectangleLines(86, 520, 55, 30, PMC_BORDER);
                    VeChu(to_string(soLuongThem).c_str(), 103, 526, 14, PMC_BLUE, true);

                    if (VeNut(Rectangle{145, 520, 34, 30}, "+", Color{230, 235, 242, 255}, PMC_TEXT_DARK, 16, true)) {
                        soLuongThem += 1;
                    }

                    // Nút chọn nhanh: +1, +5, +10, +20
                    if (VeNut(Rectangle{188, 520, 38, 30}, "+1", Color{240, 244, 250, 255}, PMC_BLUE, 11, true)) {
                        soLuongThem += 1;
                    }
                    if (VeNut(Rectangle{230, 520, 38, 30}, "+5", Color{240, 244, 250, 255}, PMC_BLUE, 11, true)) {
                        soLuongThem += 5;
                    }
                    if (VeNut(Rectangle{272, 520, 42, 30}, "+10", Color{240, 244, 250, 255}, PMC_BLUE, 11, true)) {
                        soLuongThem += 10;
                    }
                    if (VeNut(Rectangle{318, 520, 42, 30}, "+20", Color{240, 244, 250, 255}, PMC_BLUE, 11, true)) {
                        soLuongThem += 20;
                    }

                    // Chọn đơn vị bán
                    VeChu("Đơn vị bán:", 48, 563, 12, PMC_TEXT_MUTED);
                    if (VeNut(Rectangle{125, 558, 90, 28}, thuocBan->getDonViNho().c_str(), (!chonDonViLon ? PMC_BLUE : Color{240, 240, 245, 255}), (!chonDonViLon ? WHITE : PMC_TEXT_DARK), 12, true)) {
                        chonDonViLon = false;
                    }
                    string tenDVL = thuocBan->getDonViLon() + " (x" + to_string(thuocBan->getTyLeQuyDoi()) + ")";
                    if (VeNut(Rectangle{225, 558, 185, 28}, tenDVL.c_str(), (chonDonViLon ? PMC_BLUE : Color{240, 240, 245, 255}), (chonDonViLon ? WHITE : PMC_TEXT_DARK), 12, true)) {
                        chonDonViLon = true;
                    }

                    // Nút THÊM VÀO ĐƠN HÀNG
                    if (VeNut(Rectangle{48, 598, 362, 42}, "+ THÊM VÀO ĐƠN HÀNG", PMC_ORANGE, WHITE, 13, true)) {
                        batDauDonMoiNeuCan();
                        long long slQuyDoi = chonDonViLon ? (long long)soLuongThem * thuocBan->getTyLeQuyDoi() : soLuongThem;
                        string maBan = thuocBan->getMaThuoc();
                        int daTrongGio = TongVienTrongGio(gioHang, app, maBan);
                        int tonBan = app.tonBanDuoc(thuocBan);

                        if (tonBan < daTrongGio + slQuyDoi) {
                            thongBao = "[Cảnh báo] " + thuocBan->getTenThuoc() + ": bán được " + to_string(tonBan) + " " + thuocBan->getDonViNho() +
                                       ", trong giỏ đã có " + to_string(daTrongGio) + ", cần thêm " + to_string(slQuyDoi) + "!";
                        } else {
                            ThemVaoGio(gioHang, maBan, soLuongThem, chonDonViLon, DonGiaDong(thuocBan, chonDonViLon));
                            thongBao = "Đã thêm " + to_string(soLuongThem) + " " + TenDonViDong(thuocBan, chonDonViLon) + " " + thuocBan->getTenThuoc() + " vào giỏ hàng!";
                        }
                    }
                }

                // Dòng thông báo ở dưới
                Color mauThongBao = PMC_TEXT_MUTED;
                if (daThanhToanDon) {
                    mauThongBao = PMC_GREEN;
                } else if (thongBao.rfind("[Cảnh báo]", 0) == 0 || thongBao.rfind("[Lỗi]", 0) == 0) {
                    mauThongBao = PMC_RED;
                }
                VeChuTuDongXuongDong(thongBao, 35, 650, 365, 12,
                                     mauThongBao, true);

                // --- CỘT PHẢI: HÓA ĐƠN BÁN HÀNG & BẢNG GIỎ HÀNG NHIỀU MÓN ---
                DrawRectangleRounded(Rectangle{455, 72, 865, 680}, 0.02f, 4, PMC_PANEL);
                DrawRectangleRoundedLines(Rectangle{455, 72, 865, 680}, 0.02f, 4, PMC_BORDER);

                // Tab hóa đơn phong cách POS: mã do controller cấp (tiếp nối giữa các lần chạy)
                DrawRectangleRounded(Rectangle{470, 86, 170, 36}, 0.15f, 4, PMC_BLUE_LIGHT);
                DrawRectangleRoundedLines(Rectangle{470, 86, 170, 36}, 0.15f, 4, PMC_BLUE);
                string tabHD = "Hóa Đơn " + (daThanhToanDon ? maHoaDonVuaBan : app.maHoaDonKeTiep());
                VeChu(tabHD.c_str(), 485, 96, 13, PMC_BLUE, true);

                string infoDonStr = "Ngày: " + app.ngayHienTai().toString() + "  |  Thu ngân: Dược Sĩ Trực  |  Khách lẻ";
                VeChu(infoDonStr.c_str(), 660, 96, 12, PMC_TEXT_MUTED);

                // Header bảng giỏ hàng
                DrawRectangle(455, 135, 865, 36, PMC_BLUE_LIGHT);
                DrawLine(455, 171, 1320, 171, PMC_BORDER);
                VeChu("STT", 475, 146, 12, PMC_BLUE, true);
                VeChu("Mã", 515, 146, 12, PMC_BLUE, true);
                VeChu("Tên Thuốc", 580, 146, 12, PMC_BLUE, true);
                VeChu("Đơn Vị", 790, 146, 12, PMC_BLUE, true);
                VeChu("Số Lượng", 870, 146, 12, PMC_BLUE, true);
                VeChu("Đơn Giá", 980, 146, 12, PMC_BLUE, true);
                VeChu("Thành Tiền", 1100, 146, 12, PMC_BLUE, true);
                VeChu("Xóa", 1260, 146, 12, PMC_BLUE, true);

                // Giỏ hàng chỉ lưu (mã thuốc, số lượng, đơn vị): tên, đơn giá, thành tiền suy ra từ chính class Thuoc
                float yCart = 185;
                bool khoaGio = daThanhToanDon;   // Đơn đã thanh toán: khóa chỉnh sửa giỏ (tránh bán lặp)
                int xoaIndex = -1;

                for (int m = 0; m < gioHang.size(); ++m) {
                    DongDonHang& dong = gioHang[m];
                    const Thuoc* tg = app.timThuoc(dong.maThuoc);
                    if (tg == NULL) continue;
                    long long donGia = DonGiaDong(tg, dong.laDonViLon);

                    VeChu(to_string(m + 1).c_str(), 480, yCart, 13, PMC_TEXT_MUTED);
                    VeChu(dong.maThuoc.c_str(), 515, yCart, 13, PMC_BLUE, true);
                    VeChu(tg->getTenThuoc().c_str(), 580, yCart, 13, PMC_TEXT_DARK, true);
                    VeChu(TenDonViDong(tg, dong.laDonViLon).c_str(), 790, yCart, 13, PMC_TEXT_DARK);

                    // Tăng giảm nhanh số lượng
                    if (VeNut(Rectangle{865, yCart - 3, 24, 22}, "-", Color{240, 240, 245, 255}, PMC_TEXT_DARK, 11, true) && !khoaGio) {
                        if (dong.soLuong > 1) dong.soLuong -= 1;
                    }
                    VeChu(to_string(dong.soLuong).c_str(), 898, yCart, 13, PMC_BLUE, true);

                    if (VeNut(Rectangle{930, yCart - 3, 24, 22}, "+", Color{240, 240, 245, 255}, PMC_TEXT_DARK, 11, true) && !khoaGio) {
                        int them = dong.laDonViLon ? tg->getTyLeQuyDoi() : 1;
                        int dangCo = TongVienTrongGio(gioHang, app, dong.maThuoc);
                        if (dangCo + them <= app.tonBanDuoc(tg)) {
                            dong.soLuong += 1;
                        } else {
                            thongBao = "[Cảnh báo] Đã đạt tối đa tồn bán được của " + tg->getTenThuoc() + "!";
                        }
                    }

                    bool giaDaDoi = (dong.donGiaKhiThem > 0 && dong.donGiaKhiThem != donGia);   // giá đổi sau khi thêm vào giỏ
                    VeChu(DinhDangTien(donGia).c_str(), 980, yCart, 13, giaDaDoi ? PMC_ORANGE : PMC_TEXT_DARK, giaDaDoi);
                    if (giaDaDoi) VeChu(("giá cũ " + DinhDangTien(dong.donGiaKhiThem)).c_str(), 980, yCart + 15, 10, PMC_ORANGE);
                    VeChu(DinhDangTien((long long)dong.soLuong * donGia).c_str(), 1100, yCart, 14, PMC_BLUE, true);

                    // Nút xóa món
                    if (VeNut(Rectangle{1260, yCart - 3, 26, 22}, "X", Color{255, 235, 235, 255}, PMC_RED, 11, true) && !khoaGio) {
                        xoaIndex = m;
                    }

                    DrawLine(455, (int)yCart + 28, 1320, (int)yCart + 28, Color{242, 244, 246, 255});
                    yCart += 36;
                }

                if (xoaIndex >= 0 && xoaIndex < gioHang.size()) {
                    gioHang.removeAt(xoaIndex);
                }

                if (gioHang.empty()) {
                    VeChu("Giỏ hàng hiện đang trống. Hãy tìm thuốc ở cột bên trái để thêm vào đơn!", 490, 260, 14, PMC_TEXT_MUTED);
                }

                // KHỐI TỔNG KẾT VÀ THANH TOÁN
                long long tongTienHang = TongTienGio(gioHang, app);
                DrawRectangleRounded(Rectangle{475, 520, 825, 215}, 0.03f, 4, Color{248, 250, 253, 255});
                DrawRectangleRoundedLines(Rectangle{475, 520, 825, 215}, 0.03f, 4, PMC_BORDER);

                VeChu("Tổng số loại thuốc trong đơn:", 500, 540, 13, PMC_TEXT_MUTED);
                VeChu((to_string(gioHang.size()) + " loại sản phẩm").c_str(), 720, 540, 14, PMC_TEXT_DARK, true);

                VeChu("Tổng tiền hàng:", 500, 570, 13, PMC_TEXT_MUTED);
                VeChu(DinhDangTien(tongTienHang).c_str(), 720, 570, 15, PMC_TEXT_DARK, true);

                DrawLine(500, 605, 840, 605, PMC_BORDER);
                VeChu("KHÁCH CẦN TRẢ:", 500, 625, 16, PMC_BLUE, true);
                VeChu(DinhDangTien(tongTienHang).c_str(), 660, 620, 24, PMC_BLUE, true);

                // NÚT THANH TOÁN: controller kiểm tra cả đơn trước, xuất kho FEFO, ghi giao dịch và tự lưu file
                if (!daThanhToanDon && !gioHang.empty()) {
                    if (VeNut(Rectangle{860, 545, 420, 56}, "THANH TOÁN", PMC_GREEN, WHITE, 15, true)) {
                        KetQuaThanhToan kq = app.thanhToanDonHang(gioHang);
                        if (kq.thanhCong) {
                            daThanhToanDon = true;
                            maHoaDonVuaBan = kq.maHoaDon;
                            thongBao = kq.daLuuFile ? "THANH TOÁN THÀNH CÔNG! Hóa đơn " + kq.maHoaDon + ", đã xuất kho FEFO và lưu file text."
                                                    : "[Cảnh báo] Đã bán (hóa đơn " + kq.maHoaDon + ") nhưng KHÔNG ghi được file!";
                        } else if (kq.giaDaDoi) {
                            // Giá đổi từ lúc thêm vào giỏ: cập nhật giỏ theo giá mới để thu ngân kiểm tra rồi thanh toán lại
                            for (int i = 0; i < gioHang.size(); ++i) {
                                const Thuoc* tgi = app.timThuoc(gioHang[i].maThuoc);
                                if (tgi != NULL) gioHang[i].donGiaKhiThem = DonGiaDong(tgi, gioHang[i].laDonViLon);
                            }
                            thongBao = "[Cảnh báo] " + kq.loi;
                        } else if (kq.soDongDaBan > 0) {
                            // Lỗi giữa chừng (hiếm): gỡ các món đã bán khỏi giỏ để bấm thanh toán lại không bán lặp
                            for (int i = 0; i < kq.soDongDaBan && gioHang.size() > 0; ++i) gioHang.removeAt(0);
                            thongBao = "[Lỗi] " + kq.loi + " " + to_string(kq.soDongDaBan) + " món đầu đã được bán (hóa đơn " + kq.maHoaDon + ").";
                        } else {
                            thongBao = "[Cảnh báo] " + kq.loi + " Chưa trừ kho, hãy chỉnh lại giỏ.";
                        }
                    }
                } else if (daThanhToanDon) {
                    DrawRectangleRounded(Rectangle{860, 545, 420, 56}, 0.15f, 4, PMC_GREEN_LIGHT);
                    DrawRectangleRoundedLines(Rectangle{860, 545, 420, 56}, 0.15f, 4, PMC_GREEN);
                    VeChu("ĐƠN HÀNG ĐÃ THANH TOÁN", 900, 565, 14, PMC_GREEN, true);

                    if (VeNut(Rectangle{860, 615, 420, 36}, "+ Tạo Đơn Hàng Mới Tiếp Theo", PMC_BLUE, WHITE, 13, true)) {
                        gioHang.clear();
                        daThanhToanDon = false;
                        thongBao = "Sẵn sàng tạo hóa đơn mới.";
                    }
                }
                break;
            }

            // -----------------------------------------------------------------
            // TRANG 3: THUỐC SẮP HẾT HẠN (CẢNH BÁO RANGE SEARCH TRÊN BST)
            // -----------------------------------------------------------------
            case TRANG_CANH_BAO: {
                DrawRectangleRounded(Rectangle{40, 75, 1260, 675}, 0.02f, 4, PMC_PANEL);
                DrawRectangleRoundedLines(Rectangle{40, 75, 1260, 675}, 0.02f, 4, PMC_BORDER);

                VeChu("Danh Sách Lô Thuốc Cần Ưu Tiên Bán Gấp (Cảnh Báo Cận Hạn)", 75, 105, 20, PMC_TEXT_DARK, true);
                VeChu(("Hiển thị lô đã hết hạn và lô còn hạn dưới " + to_string(app.soNgayCanhBao()) + " ngày cần ưu tiên bán.").c_str(), 75, 140, 13, PMC_TEXT_MUTED);

                // Danh sách lấy từ cây BST cảnh báo hạn (Range Search), đã nằm sẵn trong bộ nhớ đệm
                const vector<MucCanhBao>& dsCanhBao = boNho.canhBao;

                // Danh sách cuộn được: thanh trượt bên phải, lăn chuột hoặc kéo thanh để xem thêm
                static int dauDanhSach = 0;
                const int SO_THE = 6;
                int tongMuc = (int)dsCanhBao.size();
                VeThanhTruot(5, Rectangle{1274, 180, 6, 565}, Rectangle{75, 170, 1200, 580}, tongMuc, SO_THE, dauDanhSach);

                if (tongMuc > SO_THE) {
                    string phanTrang = "Hiển thị " + to_string(dauDanhSach + 1) + "-" + to_string(min(tongMuc, dauDanhSach + SO_THE)) +
                                       " / " + to_string(tongMuc) + " (cuộn chuột)";
                    VeChu(phanTrang.c_str(), 1000, 110, 12, PMC_TEXT_MUTED, true);
                }

                float yWarning = 180;
                for (int idx = dauDanhSach; idx < tongMuc && idx < dauDanhSach + SO_THE; ++idx) {
                    const MucCanhBao& mc = dsCanhBao[idx];
                    const Thuoc* thuoc = mc.thuoc;
                    const LoThuoc& lo = mc.lo;
                    bool hetHan = mc.hetHan;

                    DrawRectangleRounded(Rectangle{75, yWarning, 1190, 85}, 0.03f, 4, hetHan ? Color{255, 226, 226, 255} : Color{255, 242, 242, 255});
                    DrawRectangleRoundedLines(Rectangle{75, yWarning, 1190, 85}, 0.03f, 4, hetHan ? PMC_RED : Color{255, 180, 180, 255});

                    string alertTitle = (hetHan ? "ĐÃ HẾT HẠN: Lô " : "CẢNH BÁO: Lô ") + lo.getMaLo() + " (" + thuoc->getTenThuoc() + " - " + thuoc->getMaThuoc() + ") " +
                                        (hetHan ? "đã hết hạn ngày " : "hết hạn ngày ") + lo.getHanSuDung().toString();
                    VeChu(alertTitle.c_str(), 105, yWarning + 18, 15, PMC_RED, true);

                    string alertSub = "Số lượng tồn: " + to_string(lo.getSoLuongTon()) + " viên. Giá vốn: " + DinhDangTien((long long)(lo.getGiaNhap() + 0.5)) +
                                      (hetHan ? ". Không được phép bán - cần loại bỏ khỏi kho!" : ". Cần ưu tiên bán trước vì sắp hết hạn!");
                    VeChu(alertSub.c_str(), 105, yWarning + 45, 13, PMC_TEXT_DARK);

                    if (hetHan) {
                        VeChu("Chặn bán - cần loại bỏ", 1055, yWarning + 32, 13, PMC_RED, true);
                    } else if (VeNut(Rectangle{1060, yWarning + 20, 180, 42}, "Bán Lô Này Ngay >>", PMC_GREEN, WHITE, 13, true)) {
                        // Chọn đúng thuốc này, xóa từ khóa cũ (nếu không thuốc có thể không nằm trong kết quả tìm)
                        trang = TRANG_BAN_HANG;
                        maDangChonBan = thuoc->getMaThuoc();
                        tuKhoaTimKiem.clear();
                        chonDonViLon = false;
                        soLuongThem = max(1, min(lo.getSoLuongTon(), app.tonBanDuoc(thuoc)));
                        thongBao = "Đã chọn " + thuoc->getTenThuoc() + " (lô " + lo.getMaLo() + " cận hạn). Kiểm tra số lượng rồi thêm vào đơn.";
                    }

                    yWarning += 95;
                }

                if (tongMuc == 0) {
                    DrawRectangleRounded(Rectangle{75, 180, 1190, 105}, 0.03f, 4, PMC_GREEN_LIGHT);
                    DrawRectangleRoundedLines(Rectangle{75, 180, 1190, 105}, 0.03f, 4, Color{180, 240, 180, 255});

                    VeChu("KHO THUỐC AN TOÀN: Không có lô thuốc nào cận hạn hoặc đã hết hạn!", 105, 215, 16, PMC_GREEN, true);
                    VeChu("Tất cả các lô cận hạn đã được bán hết và tự động gỡ khỏi danh sách cảnh báo.", 105, 245, 13, PMC_TEXT_MUTED);
                }
                break;
            }

            // -----------------------------------------------------------------
            // TRANG 4: BÁO CÁO DOANH THU & TOP BÁN CHẠY (BẢNG BĂM GOM NHÓM + QUICKSORT CỦA CONTROLLER)
            // -----------------------------------------------------------------
            case TRANG_BAO_CAO: {
                // ===== Kỳ báo cáo: năm (mũi tên) + tháng (bấm vào cột). Số liệu lấy từ bộ nhớ đệm của controller =====
                const int namHienTai = app.ngayHienTai().nam;
                // Cho phép lùi tới 5 năm trước năm đầu tiên có dữ liệu (hoặc năm hiện tại) để xem các năm trống
                int namMin = (boNho.coGiaoDich ? min(boNho.namNhoNhat, namHienTai) : namHienTai) - 5;
                int namMax = boNho.coGiaoDich ? max(boNho.namLonNhat, namHienTai) : namHienTai;
                const int namXem = boNho.namBaoCao;
                const int thangXem = boNho.thangBaoCao;
                const ThongKeThang* thang12 = boNho.theoThang;

                double dtKy = 0, vonKy = 0;
                long long slKy = 0, soGDKy = 0;
                double dtNam = 0;
                for (int t = 0; t < 12; ++t) {
                    dtNam += thang12[t].doanhThu;
                    if (thangXem == 0 || thangXem == t + 1) {
                        dtKy += thang12[t].doanhThu;
                        vonKy += thang12[t].giaVon;
                        slKy += thang12[t].soLuong;
                        soGDKy += thang12[t].soGiaoDich;
                    }
                }
                double loiKy = dtKy - vonKy;
                string kyThuong = (thangXem == 0) ? "Năm " + to_string(namXem) : "Tháng " + to_string(thangXem) + "/" + to_string(namXem);
                string kyHoa = (thangXem == 0) ? "NĂM " + to_string(namXem) : "THÁNG " + to_string(thangXem) + "/" + to_string(namXem);

                // ===== 4 thẻ thống kê của kỳ đang xem =====
                struct TheSo { const char* tieuDe; Color mau; };
                const TheSo cacThe[4] = {{"DOANH THU", PMC_BLUE}, {"GIÁ VỐN", PMC_ORANGE},
                                         {"LÃI GỘP", PMC_GREEN}, {"ĐÃ BÁN", Color{110, 90, 200, 255}}};
                for (int k = 0; k < 4; ++k) {
                    float x = 40.0f + 320.0f * k;
                    DrawRectangleRounded(Rectangle{x, 75, 300, 100}, 0.04f, 4, PMC_PANEL);
                    DrawRectangleRoundedLines(Rectangle{x, 75, 300, 100}, 0.04f, 4, PMC_BORDER);
                    DrawRectangle((int)x, 75, 6, 100, cacThe[k].mau);
                    VeChu((string(cacThe[k].tieuDe) + " - " + kyHoa).c_str(), x + 22, 90, 11, PMC_TEXT_MUTED, true);
                }
                VeChu(DinhDangTien(llround(dtKy)).c_str(), 62, 116, 22, PMC_BLUE, true);
                VeChu(DinhDangTien(llround(vonKy)).c_str(), 382, 116, 22, PMC_ORANGE, true);
                VeChu(DinhDangTien(llround(loiKy)).c_str(), 702, 116, 22, loiKy >= 0 ? PMC_GREEN : PMC_RED, true);
                if (dtKy > 0) {
                    char bien[48];
                    snprintf(bien, sizeof(bien), "Biên lãi gộp: %.1f%%", loiKy / dtKy * 100.0);
                    VeChu(bien, 702, 150, 12, PMC_TEXT_MUTED);
                }
                VeChu((to_string(slKy) + " viên").c_str(), 1022, 116, 22, Color{110, 90, 200, 255}, true);
                VeChu((to_string(soGDKy) + " lượt bán").c_str(), 1022, 150, 12, PMC_TEXT_MUTED);

                // ===== BIỂU ĐỒ CỘT DOANH THU THEO THÁNG =====
                DrawRectangleRounded(Rectangle{40, 190, 1260, 295}, 0.02f, 4, PMC_PANEL);
                DrawRectangleRoundedLines(Rectangle{40, 190, 1260, 295}, 0.02f, 4, PMC_BORDER);
                VeChu(("Doanh Thu Theo Tháng - Năm " + to_string(namXem)).c_str(), 60, 203, 17, PMC_TEXT_DARK, true);
                DrawRectangle(430, 207, 12, 12, PMC_BLUE);
                VeChu("Doanh thu", 447, 205, 12, PMC_TEXT_DARK);
                DrawRectangle(535, 207, 12, 12, PMC_GREEN);
                VeChu("Lãi gộp", 552, 205, 12, PMC_TEXT_DARK);
                VeChu("Bấm vào một cột để xem riêng tháng đó", 625, 205, 11, PMC_TEXT_MUTED);

                // Chọn năm
                if (namBaoCao > namMin) {
                    if (VeNut(Rectangle{985, 198, 34, 28}, "<", Color{240, 244, 250, 255}, PMC_BLUE, 14, true)) {
                        namBaoCao--;
                        thangBaoCao = 0;
                    }
                } else {
                    VeNutVoHieu(Rectangle{985, 198, 34, 28}, "<");
                }
                string nhanNam = "Năm " + to_string(namXem);
                VeChu(nhanNam.c_str(), 1022 + (90 - DoDoRongChu(nhanNam.c_str(), 14, true)) / 2.0f, 204, 14, PMC_TEXT_DARK, true);
                if (namBaoCao < namMax) {
                    if (VeNut(Rectangle{1115, 198, 34, 28}, ">", Color{240, 244, 250, 255}, PMC_BLUE, 14, true)) {
                        namBaoCao++;
                        thangBaoCao = 0;
                    }
                } else {
                    VeNutVoHieu(Rectangle{1115, 198, 34, 28}, ">");
                }
                if (VeNut(Rectangle{1160, 198, 120, 28}, "Xem cả năm", thangXem == 0 ? PMC_BLUE : Color{240, 244, 250, 255},
                          thangXem == 0 ? WHITE : PMC_BLUE, 12, true)) {
                    thangBaoCao = 0;
                }

                // Vùng vẽ: trục tung chia 4 khoảng, đỉnh là số "đẹp" lớn hơn giá trị cao nhất
                const float plotL = 135, plotR = 1280, plotT = 252, plotB = 440;
                const float slotW = (plotR - plotL) / 12.0f;
                double giaTriMax = 0;
                for (int t = 0; t < 12; ++t) giaTriMax = max(giaTriMax, max(thang12[t].doanhThu, fabs(thang12[t].loiNhuan())));
                double dinh = SoDepLonHon(giaTriMax);
                for (int k = 0; k <= 4; ++k) {
                    float y = plotB - (plotB - plotT) * k / 4.0f;
                    DrawLine((int)plotL, (int)y, (int)plotR, (int)y, k == 0 ? Color{190, 200, 214, 255} : Color{236, 240, 245, 255});
                    string nhanTruc = DinhDangTienNgan(dinh * k / 4.0);
                    VeChu(nhanTruc.c_str(), plotL - 8 - DoDoRongChu(nhanTruc.c_str(), 11), y - 7, 11, PMC_TEXT_MUTED);
                }

                Vector2 chuot = GetMousePosition();
                int thangDangTro = -1;
                for (int t = 0; t < 12; ++t) {
                    float xSlot = plotL + slotW * t;
                    Rectangle slot = Rectangle{xSlot, plotT - 14, slotW, (plotB - plotT) + 14 + 34};
                    bool tro = CheckCollisionPointRec(chuot, slot) && !g_khoaNenUI;
                    bool chon = (thangXem == t + 1);
                    if (chon) DrawRectangleRec(slot, Color{232, 244, 255, 255});
                    else if (tro) DrawRectangleRec(slot, Color{245, 248, 252, 255});
                    if (tro) thangDangTro = t;
                    if (tro && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) thangBaoCao = chon ? 0 : t + 1;   // bấm lần nữa để bỏ chọn

                    double dt = thang12[t].doanhThu, loi = thang12[t].loiNhuan();
                    float cao = (float)(plotB - plotT);
                    float hDt = (float)(dt / dinh * cao);
                    float hLoi = (float)(fabs(loi) / dinh * cao);
                    if (dt > 0 && hDt < 2) hDt = 2;
                    if (loi != 0 && hLoi < 2) hLoi = 2;
                    float bw = slotW * 0.28f;
                    float tam = xSlot + slotW / 2.0f;
                    if (hDt > 0) DrawRectangle((int)(tam - bw - 2), (int)(plotB - hDt), (int)bw, (int)hDt, PMC_BLUE);
                    if (hLoi > 0) DrawRectangle((int)(tam + 2), (int)(plotB - hLoi), (int)bw, (int)hLoi, loi >= 0 ? PMC_GREEN : PMC_RED);
                    if (dt > 0) {
                        string nhanCot = DinhDangTienNgan(dt);
                        VeChu(nhanCot.c_str(), tam - DoDoRongChu(nhanCot.c_str(), 10, true) / 2.0f, plotB - max(hDt, hLoi) - 15, 10, PMC_TEXT_DARK, true);
                    }
                    string nhanThang = "T" + to_string(t + 1);
                    VeChu(nhanThang.c_str(), tam - DoDoRongChu(nhanThang.c_str(), 12, chon) / 2.0f, plotB + 9, 12, chon ? PMC_BLUE : PMC_TEXT_MUTED, chon);
                }
                if (dtNam <= 0 && !boNho.coGiaoDich) {
                    VeChu("Chưa có giao dịch bán hàng nào. Hãy bán hàng tại Quầy Bán Hàng để thấy biểu đồ!", plotL + 230, 340, 14, PMC_TEXT_MUTED);
                } else if (dtNam <= 0) {
                    VeChu(("Chưa có giao dịch trong năm " + to_string(namXem)).c_str(), plotL + 380, 340, 14, PMC_TEXT_MUTED);
                }

                // Chú thích chi tiết khi rê chuột vào một tháng (vẽ sau cùng để nằm trên các cột)
                if (thangDangTro >= 0) {
                    const ThongKeThang& tk = thang12[thangDangTro];
                    float bx = min(chuot.x + 16, 1300.0f - 230.0f);
                    float by = max(chuot.y - 112, 232.0f);
                    DrawRectangleRounded(Rectangle{bx, by, 230, tk.soGiaoDich > 0 ? 104.0f : 54.0f}, 0.08f, 4, WHITE);
                    DrawRectangleRoundedLines(Rectangle{bx, by, 230, tk.soGiaoDich > 0 ? 104.0f : 54.0f}, 0.08f, 4, PMC_BLUE);
                    VeChu(("Tháng " + to_string(thangDangTro + 1) + "/" + to_string(namXem)).c_str(), bx + 12, by + 8, 13, PMC_BLUE, true);
                    if (tk.soGiaoDich > 0) {
                        VeChu(("Doanh thu: " + DinhDangTien(llround(tk.doanhThu))).c_str(), bx + 12, by + 28, 12, PMC_TEXT_DARK);
                        VeChu(("Giá vốn: " + DinhDangTien(llround(tk.giaVon))).c_str(), bx + 12, by + 46, 12, PMC_TEXT_DARK);
                        VeChu(("Lãi gộp: " + DinhDangTien(llround(tk.loiNhuan()))).c_str(), bx + 12, by + 64, 12, tk.loiNhuan() >= 0 ? PMC_GREEN : PMC_RED, true);
                        VeChu(("Đã bán: " + to_string(tk.soLuong) + " viên (" + to_string(tk.soGiaoDich) + " lượt)").c_str(), bx + 12, by + 82, 11, PMC_TEXT_MUTED);
                    } else {
                        VeChu("Chưa có giao dịch", bx + 12, by + 28, 12, PMC_TEXT_MUTED);
                    }
                }

                // ===== BẢNG TOP THUỐC CỦA KỲ ĐANG XEM =====
                // Đã được controller gom theo mã thuốc (bảng băm) và sắp giảm dần theo doanh thu bằng QuickSort tự cài đặt
                const vector<ThongKeThuoc>& baoCao = boNho.baoCao;
                DrawRectangleRounded(Rectangle{40, 495, 1260, 257}, 0.02f, 4, PMC_PANEL);
                DrawRectangleRoundedLines(Rectangle{40, 495, 1260, 257}, 0.02f, 4, PMC_BORDER);
                VeChu(("Top 5 Thuốc Có Doanh Thu Cao Nhất - " + kyThuong).c_str(), 70, 507, 17, PMC_TEXT_DARK, true);

                if (baoCao.empty()) {
                    VeChu(("Chưa có giao dịch bán hàng trong " + kyThuong + ".").c_str(), 70, 590, 15, PMC_TEXT_MUTED);
                    break;
                }

                DrawRectangle(40, 535, 1260, 30, PMC_BLUE_LIGHT);
                DrawLine(40, 565, 1300, 565, PMC_BORDER);
                VeChu("Xếp Hạng", 70, 542, 13, PMC_BLUE, true);
                VeChu("Mã Thuốc", 180, 542, 13, PMC_BLUE, true);
                VeChu("Tên Thuốc", 300, 542, 13, PMC_BLUE, true);
                VeChu("Số Lượng Bán", 640, 542, 13, PMC_BLUE, true);
                VeChu("Doanh Thu", 800, 542, 13, PMC_BLUE, true);
                VeChu("Lãi Gộp", 980, 542, 13, PMC_BLUE, true);
                VeChu("Tỷ Trọng", 1160, 542, 13, PMC_BLUE, true);

                const Color rankColors[] = {PMC_ORANGE, PMC_TEXT_MUTED, PMC_TEXT_MUTED, PMC_TEXT_MUTED, PMC_TEXT_MUTED};
                const char* rankLabel[] = {"Top 1", "Top 2", "Top 3", "Top 4", "Top 5"};
                float yRank = 574;

                for (size_t r = 0; r < baoCao.size() && r < 5; ++r) {
                    const ThongKeThuoc& bc = baoCao[r];
                    if (bc.tongDoanhThu <= 0) continue;
                    const Thuoc* tb = app.timThuoc(bc.maThuoc);          // tên thuốc tra bằng bảng băm O(1)
                    double loiThuoc = bc.tongDoanhThu - bc.tongGiaVon;

                    VeChu(rankLabel[r], 70, yRank, 14, rankColors[r], true);
                    VeChu(bc.maThuoc.c_str(), 180, yRank, 14, PMC_BLUE, true);
                    VeChu((tb != NULL ? tb->getTenThuoc() : bc.maThuoc).c_str(), 300, yRank, 14, PMC_TEXT_DARK, true);
                    VeChu((to_string(bc.tongSoLuong) + " viên").c_str(), 640, yRank, 14, PMC_TEXT_DARK);
                    VeChu(DinhDangTien(llround(bc.tongDoanhThu)).c_str(), 800, yRank, 14, PMC_GREEN, true);
                    VeChu(DinhDangTien(llround(loiThuoc)).c_str(), 980, yRank, 14, loiThuoc >= 0 ? PMC_TEXT_DARK : PMC_RED);
                    if (dtKy > 0) {
                        char tyTrong[32];
                        snprintf(tyTrong, sizeof(tyTrong), "%.1f%%", bc.tongDoanhThu / dtKy * 100.0);
                        VeChu(tyTrong, 1160, yRank, 14, PMC_TEXT_DARK);
                    }

                    int maxWidth = 300;
                    int barWidth = (int)(bc.tongDoanhThu / baoCao[0].tongDoanhThu * maxWidth);
                    DrawRectangle(300, (int)yRank + 22, maxWidth, 6, Color{220, 245, 220, 255});
                    DrawRectangle(300, (int)yRank + 22, barWidth, 6, (r == 0 ? PMC_GREEN : PMC_BLUE));

                    DrawLine(40, (int)yRank + 33, 1300, (int)yRank + 33, Color{242, 244, 246, 255});
                    yRank += 36;
                }
                break;
            }
        }

        // Chân trang hiển thị thông tin hệ thống
        DrawRectangle(0, screenHeight - 24, screenWidth, 24, Color{242, 245, 248, 255});
        DrawLine(0, screenHeight - 24, screenWidth, screenHeight - 24, PMC_BORDER);
        string infoFooter = "PBL Pharmacity - Hệ Thống Quản Lý Nhà Thuốc GPP (PBL2)";
        VeChu(infoFooter.c_str(), 25, screenHeight - 17, 11, PMC_TEXT_MUTED);

        VeHopThoaiNhapKho(app, maThuocChon, thongBao);
        g_khoaNenUI = false;

        EndDrawing();
    }

    if (g_fontMain.texture.id != GetFontDefault().texture.id) UnloadFont(g_fontMain);
    if (g_fontBold.texture.id != GetFontDefault().texture.id && g_fontBold.texture.id != g_fontMain.texture.id) UnloadFont(g_fontBold);

    // GHI ĐỒNG BỘ LẦN CUỐI KHI TẮT ỨNG DỤNG (lô từ các cây BST_FEFO + các giao dịch chưa lưu)
    app.luuTatCa();

    CloseWindow();
    return 0;
}
