#include "BoGoTiengViet.h"
#include "GiaoDienChung.h"

// ---------------- Bộ gõ Telex tự cài đặt (cho các ô cần chữ có dấu) ----------------
// Raylib/GLFW trên macOS không nhận đúng chữ đang soạn của bộ gõ hệ thống, nên ứng dụng tự ghép dấu.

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
bool ImeGoPhim(string& s, char c, int maxLen) {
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
void ImeChot(string& s) {
    TrangThaiIme& st = ImeCua(s);
    st.tienTo = s;
    st.tuTho.clear();
    st.hienThiCuoi = s;
}

// Backspace: đang gõ dở một từ thì lùi MỘT phím (rồi ghép lại), ngược lại xóa một ký tự
void ImeXoaMotKyTu(string& s) {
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
string ImeChuoiTho(const string& s) {
    TrangThaiIme& st = ImeCua(s);
    if (st.hienThiCuoi == s) return st.tienTo + st.tuTho;
    return s;
}
