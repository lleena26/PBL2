#include "GiaoDienChung.h"
#include "BoGoTiengViet.h"

// ---------------- CẤU HÌNH NGÀY LÀM VIỆC ----------------
// true : dùng ngày của hệ thống (đúng cho dùng thật).
// false: dùng NGAY_CO_DINH (tiện khi chạy dữ liệu mẫu cũ để lô không bị coi là hết hạn).
const bool DUNG_NGAY_HE_THONG = true;
const NgayThang NGAY_CO_DINH = {22, 10, 2026};
NgayThang LayNgayHienTai() {
    if (!DUNG_NGAY_HE_THONG) return NGAY_CO_DINH;
    time_t t = time(NULL);
    tm* lt = localtime(&t);
    if (lt == NULL) return NGAY_CO_DINH;
    NgayThang n = {lt->tm_mday, lt->tm_mon + 1, lt->tm_year + 1900};
    return n;
}

// true khi hộp thoại Nhập kho đang mở: mọi nút phía sau bị vô hiệu hóa (không bấm xuyên qua)
bool g_khoaNenUI = false;

Font g_fontMain;
Font g_fontBold;
string g_tenFontHienTai = "Hệ Thống";

// Tiện ích cắt chuỗi
string TrimStringUI(const string& str) {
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
void VeChu(const char* text, float x, float y, float fontSize, Color color, bool isBold) {
    Font f = isBold ? g_fontBold : g_fontMain;
    DrawTextEx(f, text, Vector2{x, y}, fontSize, 1.0f, color);
}

// Đo chiều rộng text
float DoDoRongChu(const char* text, float fontSize, bool isBold) {
    Font f = isBold ? g_fontBold : g_fontMain;
    return MeasureTextEx(f, text, fontSize, 1.0f).x;
}

void VeChuTuDongXuongDong(const string& text, float x, float y, float maxWidth,
                          float fontSize, Color color, bool isBold) {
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
bool VeNut(Rectangle r, const char* text, Color bg, Color textCol, float fontSize, bool isBold) {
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
// ==============================================================================
// Tên nhóm hiển thị: nhóm đã biết dùng tên đẹp; nhóm mới tự tách CamelCase (ThuocHoXi -> Thuoc Ho Xi)
string TenNhomHienThi(const string& nhom) {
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
long long GiaBanLe(const Thuoc* t) { return (long long)(t->getGiaBanLe() + 0.5); }
long long DonGiaDong(const Thuoc* t, bool lon) { return GiaBanLe(t) * (lon ? t->getTyLeQuyDoi() : 1); }
string TenDonViDong(const Thuoc* t, bool lon) { return lon ? t->getDonViLon() : t->getDonViNho(); }

// Tổng số lượng (quy ra đơn vị nhỏ) của một thuốc đang có trong giỏ (cộng cả dòng "viên" lẫn "hộp")
int TongVienTrongGio(const DynamicArray<DongDonHang>& gio, const QuanLyNhaThuoc& app, const string& ma) {
    const Thuoc* t = app.timThuoc(ma);
    if (t == NULL) return 0;
    int tong = 0;
    for (int i = 0; i < gio.size(); ++i) {
        if (gio[i].maThuoc == ma) tong += gio[i].laDonViLon ? gio[i].soLuong * t->getTyLeQuyDoi() : gio[i].soLuong;
    }
    return tong;
}

long long TongTienGio(const DynamicArray<DongDonHang>& gio, const QuanLyNhaThuoc& app) {
    long long tong = 0;
    for (int i = 0; i < gio.size(); ++i) {
        const Thuoc* t = app.timThuoc(gio[i].maThuoc);
        if (t != NULL) tong += (long long)gio[i].soLuong * DonGiaDong(t, gio[i].laDonViLon);
    }
    return tong;
}

// Khớp từ khóa tìm kiếm: theo chữ đã ghép dấu (tiếng Việt) HOẶC theo đúng các phím đã gõ (tên Latinh).
// Tìm không phân biệt dấu và hoa thường.
bool KhopTuKhoa(const string& nguon, const string& hien, const string& tho) {
    return TimKiemThongMinh(nguon, hien) || (tho != hien && TimKiemThongMinh(nguon, tho));
}

// Tìm một lô theo mã trong cây BST_FEFO của thuốc (duyệt không sao chép; chỉ chép đúng lô tìm được)
bool TimLoTheoMa(const Thuoc* th, const string& maLo, LoThuoc& ketQua) {
    bool thay = false;
    auto f = [&](const LoThuoc& lo) {
        if (!thay && lo.getMaLo() == maLo) { ketQua = lo; thay = true; }
    };
    th->duyetLo(f);
    return thay;
}

// Làm mới bộ nhớ đệm. Gọi mỗi khung hình: chỉ tính lại khi dữ liệu/bộ lọc thực sự đổi.
// Số tiền rút gọn cho nhãn biểu đồ: 1.25 tỷ / 3.4 tr / 120K
string DinhDangTienNgan(double v) {
    char buf[40];
    double a = fabs(v);
    if (a >= 1e9) snprintf(buf, sizeof(buf), "%.2f tỷ", v / 1e9);
    else if (a >= 1e6) snprintf(buf, sizeof(buf), "%.1f tr", v / 1e6);
    else if (a >= 1e3) snprintf(buf, sizeof(buf), "%.0fK", v / 1e3);
    else snprintf(buf, sizeof(buf), "%.0f", v);
    return string(buf);
}

// Giá trị "đẹp" (1, 2, 5 x 10^k) lớn hơn hoặc bằng v để làm đỉnh trục tung
double SoDepLonHon(double v) {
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

void VeThanhTruot(int id, Rectangle track, Rectangle vungCuon, int tong, int soHienThi, int& dau) {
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
static bool g_telexTrongO = true;     // Bộ gõ Telex trong ứng dụng: luôn bật (từ không phải tiếng Việt tự hiện đúng chữ đã gõ)
static bool g_boQuaTelex = false;     // Đang dán văn bản: giữ nguyên, không ghép dấu
int g_oFocus = -1;
static float g_oBsTimer = 0.0f;
static bool g_oBsRepeat = false;
bool g_oClickTrungO = false;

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
void NhapVaoO(string& s, int kieu, int maxLen) {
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

string CatChuoiTheoRong(string s, float fontSize, float maxW, bool bold) {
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

void VeO(int id, Rectangle r, string& text, const char* goiY, int kieu, int maxLen, bool coLoi) {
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

void VeNutVoHieu(Rectangle r, const char* text) {
    DrawRectangleRounded(r, 0.15f, 4, Color{205, 212, 222, 255});
    float tw = DoDoRongChu(text, 13, true);
    VeChu(text, r.x + (r.width - tw) / 2.0f, r.y + (r.height - 13) / 2.0f, 13, Color{245, 247, 250, 255}, true);
}

void NhanTruong(const char* text, float x, float y) {
    VeChu(text, x, y, 12, PMC_TEXT_MUTED, true);
}

bool BatDauBang(const string& s, const char* tienTo) {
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

bool CungMa(const string& a, const string& b) {
    return ChuThuongAscii(a) == ChuThuongAscii(b);
}

// Chỉ nhận số nguyên dương gồm toàn chữ số, trong khoảng [1, toiDa]
bool ParseSoNguyen(const string& str, long long& out, long long toiDa) {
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
