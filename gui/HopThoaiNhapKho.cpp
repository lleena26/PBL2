#include "HopThoaiNhapKho.h"
#include "BoGoTiengViet.h"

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

void MoHopThoaiNhapKho(int tab, QuanLyNhaThuoc& app, const string& maThuocDangChon) {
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
void VeHopThoaiNhapKho(QuanLyNhaThuoc& app, string& maThuocChon, string& thongBao) {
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
void XuLyKeoThaFile(const QuanLyNhaThuoc& app, int trang) {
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


bool DangMoNhapKho() { return g_nk.mo; }

void MoSuaGia(QuanLyNhaThuoc& app, const string& ma) {
    g_nk.maThuocChon = ma;
    g_nk.sgGia.clear();
    g_nk.sgLyDo.clear();
    MoHopThoaiNhapKho(3, app, ma);
}
