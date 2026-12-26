#include "QuanLyNhaThuoc.h"
#include <iostream>
#include <iomanip>
#include <fstream>
#include <sstream>
#include <cstdlib>
#include <cstdio>
#include <cmath>
#include <cctype>
#include <ctime>

using namespace std;

// Hàm tiện ích cắt bỏ khoảng trắng thừa ở 2 đầu chuỗi
static string trimString(const string& str) {
    size_t first = str.find_first_not_of(" \t\r\n");
    if (first == string::npos) return "";
    size_t last = str.find_last_not_of(" \t\r\n");
    return str.substr(first, (last - first + 1));
}

static string chuThuong(const string& s) {
    string k = s;
    for (size_t i = 0; i < k.size(); ++i) k[i] = (char)tolower((unsigned char)k[i]);
    return k;
}

// So sánh mã thuốc theo thứ tự "tự nhiên": TH2 đứng trước TH10
static int soSanhMaTuNhien(const string& a, const string& b) {
    size_t i = 0, j = 0;
    while (i < a.size() && j < b.size()) {
        if (isdigit((unsigned char)a[i]) && isdigit((unsigned char)b[j])) {
            size_t i2 = i, j2 = j;
            while (i2 < a.size() && isdigit((unsigned char)a[i2])) ++i2;
            while (j2 < b.size() && isdigit((unsigned char)b[j2])) ++j2;
            string sa = a.substr(i, i2 - i), sb = b.substr(j, j2 - j);
            size_t za = sa.find_first_not_of('0');
            size_t zb = sb.find_first_not_of('0');
            sa = (za == string::npos) ? "0" : sa.substr(za);
            sb = (zb == string::npos) ? "0" : sb.substr(zb);
            if (sa.size() != sb.size()) return sa.size() < sb.size() ? -1 : 1;
            int c = sa.compare(sb);
            if (c != 0) return c < 0 ? -1 : 1;
            i = i2;
            j = j2;
        } else {
            if (a[i] != b[j]) return (unsigned char)a[i] < (unsigned char)b[j] ? -1 : 1;
            ++i;
            ++j;
        }
    }
    size_t conA = a.size() - i, conB = b.size() - j;
    if (conA == conB) return 0;
    return conA < conB ? -1 : 1;
}

static string dinhDangMaHoaDon(int n) {
    char buf[32];
    snprintf(buf, sizeof(buf), "HD%04d", n);
    return string(buf);
}

// File có tồn tại, không rỗng và chưa kết thúc bằng xuống dòng? (khi ghi nối cần thêm \n trước)
static bool fileThieuXuongDongCuoi(const string& tenFile) {
    ifstream in(tenFile.c_str(), ios::binary);
    if (!in.is_open()) return false;
    in.seekg(0, ios::end);
    streamoff n = in.tellg();
    if (n <= 0) return false;
    in.seekg(-1, ios::end);
    char c = 0;
    in.get(c);
    return c != '\n';
}

// ==========================================
// Cài đặt Controller QuanLyNhaThuoc:
// Điều phối các cấu trúc dữ liệu tự cài đặt
// ==========================================

QuanLyNhaThuoc::QuanLyNhaThuoc() {
    daNapThuocOk = false;
    daNapLoOk = false;
    soNgayCanhBaoHan = 60;
    soPhienBan = 1;
    soGiaoDichDaGhi = 0;
    maHoaDonKeTiepSo = 1;
    soBanGhiGiaDaGhi = 0;

    // Mặc định lấy ngày hệ thống (giao diện có thể đặt lại bằng datNgayHienTai)
    time_t t = time(NULL);
    tm* lt = localtime(&t);
    homNay.ngay = lt ? lt->tm_mday : 1;
    homNay.thang = lt ? lt->tm_mon + 1 : 1;
    homNay.nam = lt ? lt->tm_year + 1900 : 2000;

    // Khởi tạo gốc cây phân loại danh mục
    cauTrucKho.insert("", "KhoTong", false);
}

QuanLyNhaThuoc::~QuanLyNhaThuoc() {
    // Các cấu trúc dữ liệu con tự động gọi destructor tương ứng
}

void QuanLyNhaThuoc::ghiNhanDongLoLoi(const string& dong) {
    dongLoLoi.push(dong);
    size_t p = dong.find(',');
    maLoLoiSet.put(chuThuong(trimString(dong.substr(0, p))), 1);
}

// Đọc danh mục thuốc từ file text
bool QuanLyNhaThuoc::docDanhMucThuocTuFile(const string& tenFile) {
    duongDanThuoc = tenFile;
    ifstream inFile(tenFile.c_str());
    if (!inFile.is_open()) {
        cout << "[Lỗi] Không thể mở file: " << tenFile << endl;
        return false;
    }

    string line;
    int count = 0;
    while (getline(inFile, line)) {
        line = trimString(line);
        if (line.empty() || line[0] == '#') continue; // Bỏ qua dòng trống hoặc chú thích

        stringstream ss(line);
        string maThuoc, tenThuoc, phanLoai, donViLon, donViNho, strTyLe, strGiaBan;

        if (getline(ss, maThuoc, ',') &&
            getline(ss, tenThuoc, ',') &&
            getline(ss, phanLoai, ',') &&
            getline(ss, donViLon, ',') &&
            getline(ss, donViNho, ',') &&
            getline(ss, strTyLe, ',') &&
            getline(ss, strGiaBan, ',')) {

            maThuoc = trimString(maThuoc);
            tenThuoc = trimString(tenThuoc);
            phanLoai = trimString(phanLoai);
            donViLon = trimString(donViLon);
            donViNho = trimString(donViNho);
            int tyLe = atoi(trimString(strTyLe).c_str());
            double giaBan = atof(trimString(strGiaBan).c_str());

            Thuoc th(maThuoc, tenThuoc, phanLoai, donViLon, donViNho, tyLe, giaBan);
            themThuocMoiVaoDanhMuc(th, phanLoai);
            count++;
        }
    }
    inFile.close();
    daNapThuocOk = true;
    cout << "-> Da nap thanh cong " << count << " loai thuoc tu file: " << tenFile << endl;
    return true;
}

// Merge sort ổn định trên con trỏ để giữ thứ tự nhập của các lô trùng hạn.
using DanhSachLoNap = DynamicArray<const LoThuoc*>;

static void sapTheoHan(DanhSachLoNap& ds, DanhSachLoNap& tam, int dau, int cuoi) {
    if (cuoi - dau < 2) return;
    int giua = dau + (cuoi - dau) / 2;
    sapTheoHan(ds, tam, dau, giua);
    sapTheoHan(ds, tam, giua, cuoi);
    if (ds[giua - 1]->getHanSuDung() <= ds[giua]->getHanSuDung()) return;
    int i = dau, j = giua;
    for (int k = dau; k < cuoi; ++k) {
        if (j == cuoi || (i < giua && ds[i]->getHanSuDung() <= ds[j]->getHanSuDung()))
            tam[k] = ds[i++];
        else
            tam[k] = ds[j++];
    }
    for (int k = dau; k < cuoi; ++k) ds[k] = tam[k];
}

// Chèn theo trung vị của các ngày phân biệt. Các lô cùng ngày vẫn đi theo thứ tự tệp.
template<class Chen>
static void chenTheoNhomHan(const DanhSachLoNap& ds, Chen chen) {
    DynamicArray<int> moc;
    for (int i = 0; i < ds.size(); ++i)
        if (i == 0 || ds[i-1]->getHanSuDung() < ds[i]->getHanSuDung()) moc.push(i);
    moc.push(ds.size());
    auto dungCay = [&](auto& lap, int dau, int cuoi) -> void {
        if (dau >= cuoi) return;
        int giua = dau + (cuoi - dau) / 2;
        for (int i = moc[giua]; i < moc[giua + 1]; ++i) chen(*ds[i]);
        lap(lap, dau, giua);
        lap(lap, giua + 1, cuoi);
    };
    dungCay(dungCay, 0, moc.size() - 1);
}

// Đọc danh sách các lô thuốc nhập kho từ file text
bool QuanLyNhaThuoc::docLoThuocTuFile(const string& tenFile) {
    duongDanLo = tenFile;
    ifstream inFile(tenFile.c_str());
    if (!inFile.is_open()) {
        cout << "[Lỗi] Không thể mở file: " << tenFile << endl;
        return false;
    }

    string line;
    int count = 0;
    DynamicArray<LoThuoc> cacLo;
    int boQuaHetHang = 0;
    while (getline(inFile, line)) {
        line = trimString(line);
        if (line.empty() || line[0] == '#') continue;

        stringstream ss(line);
        string maLo, maThuoc, strSoLuong, strNSX, strHSD, strGiaNhap;

        if (getline(ss, maLo, ',') &&
            getline(ss, maThuoc, ',') &&
            getline(ss, strSoLuong, ',') &&
            getline(ss, strNSX, ',') &&
            getline(ss, strHSD, ',') &&
            getline(ss, strGiaNhap, ',')) {

            maLo = trimString(maLo);
            maThuoc = trimString(maThuoc);
            int soLuong = atoi(trimString(strSoLuong).c_str());
            NgayThang nsx = NgayThang::parse(trimString(strNSX));
            NgayThang hsd = NgayThang::parse(trimString(strHSD));
            double giaNhap = atof(trimString(strGiaNhap).c_str());

            // Lô có HSD không hợp lệ hoặc thuộc mã thuốc lạ: không đưa vào cây nhưng GIỮ dòng gốc để không mất dữ liệu
            if (!hsd.hopLe() || danhMucThuoc.search(maThuoc) == NULL) {
                cout << "[Cảnh báo] Giữ nguyên (không nạp) lô " << maLo << ": HSD không hợp lệ hoặc mã thuốc không có trong danh mục" << endl;
                ghiNhanDongLoLoi(line);
                continue;
            }

            // Lô đã bán hết (tồn 0) không còn là hàng tồn: không đưa vào cây (khi lưu file sẽ không còn dòng này)
            if (soLuong <= 0) {
                boQuaHetHang++;
                continue;
            }

            LoThuoc lo(maLo, maThuoc, soLuong, nsx, hsd, giaNhap);
            cacLo.push(lo);
            count++;
        } else {
            ghiNhanDongLoLoi(line);
        }
    }
    inFile.close();
    // Chỉ lấy địa chỉ sau khi cacLo đã ngừng tăng kích thước.
    DanhSachLoNap theoHan;
    for (int i = 0; i < cacLo.size(); ++i) {
        theoHan.push(&cacLo[i]);
        maLoSangThuoc.put(chuThuong(cacLo[i].getMaLo()), danhMucThuoc.search(cacLo[i].getMaThuoc()));
    }
    DanhSachLoNap tam = theoHan;
    sapTheoHan(theoHan, tam, 0, theoHan.size());
    chenTheoNhomHan(theoHan, [&](const LoThuoc& lo) {
        cayCanhBaoHan.insert(lo.getHanSuDung(), lo.getMaLo());
    });

    HashMapString<DanhSachLoNap> theoThuoc;
    for (int i = 0; i < theoHan.size(); ++i) {
        string ma = theoHan[i]->getMaThuoc();
        if (!theoThuoc.find(ma)) theoThuoc.put(ma, DanhSachLoNap());
        theoThuoc.find(ma)->push(theoHan[i]);
    }
    for (int i = 0; i < thuTuThuoc.size(); ++i) {
        Thuoc* th = thuTuThuoc[i];
        const auto* ds = theoThuoc.find(th->getMaThuoc());
        if (ds) chenTheoNhomHan(*ds, [th](const LoThuoc& lo) { th->nhapLoMoi(lo); });
    }
    daNapLoOk = true;
    dongBoTonKhoCayPhanLoai();
    cout << "-> Da nap thanh cong " << count << " lo thuoc tu file: " << tenFile;
    if (boQuaHetHang > 0) cout << " (bo qua " << boQuaHetHang << " lo ton 0)";
    cout << endl;
    soPhienBan++;
    return true;
}

// Đọc lịch sử giao dịch (định dạng: maHD, maThuoc, tenThuoc, soLuongVien, doanhThu, tienVon, dd/mm/yyyy)
bool QuanLyNhaThuoc::docGiaoDichTuFile(const string& tenFile) {
    duongDanGiaoDich = tenFile;
    ifstream inFile(tenFile.c_str());
    if (!inFile.is_open()) {
        return false; // Chưa có file giao dịch: không phải lỗi (sẽ được tạo khi bán hàng)
    }

    string line;
    int count = 0;
    int lonNhat = 0;
    while (getline(inFile, line)) {
        line = trimString(line);
        if (line.empty() || line[0] == '#') continue;

        stringstream ss(line);
        string maHD, maThuoc, tenThuoc, strSL, strDT, strVon, strNgay;
        if (getline(ss, maHD, ',') &&
            getline(ss, maThuoc, ',') &&
            getline(ss, tenThuoc, ',') &&
            getline(ss, strSL, ',') &&
            getline(ss, strDT, ',') &&
            getline(ss, strVon, ',') &&
            getline(ss, strNgay, ',')) {

            maHD = trimString(maHD);
            if (maHD.size() > 2 && maHD[0] == 'H' && maHD[1] == 'D') {
                int n = atoi(maHD.c_str() + 2);
                if (n > lonNhat) lonNhat = n;       // số hóa đơn kế tiếp luôn lớn hơn mọi số đã dùng
            }

            NgayThang ngay = NgayThang::parse(trimString(strNgay));
            if (!ngay.hopLe()) continue;

            int sl = atoi(trimString(strSL).c_str());
            double doanhThu = atof(trimString(strDT).c_str());
            double giaVon = atof(trimString(strVon).c_str());

            GiaoDich gd(maHD, ngay, trimString(maThuoc), sl, doanhThu, giaVon);
            quanLyBaoCao.addGiaoDich(gd);
            count++;
        }
    }
    inFile.close();
    soGiaoDichDaGhi = quanLyBaoCao.soGiaoDich();      // mọi giao dịch vừa nạp đã nằm trong file
    maHoaDonKeTiepSo = lonNhat + 1;
    soPhienBan++;
    cout << "-> Da nap thanh cong " << count << " giao dich tu file: " << tenFile << endl;
    return true;
}

// Chức năng 1: Thêm một loại thuốc mới vào danh mục và cây phân loại
void QuanLyNhaThuoc::themThuocMoiVaoDanhMuc(const Thuoc& thuocMoi, const string& tenNhomPhanLoai) {
    if (danhMucThuoc.search(thuocMoi.getMaThuoc()) != NULL) return;   // trùng mã: bỏ qua

    // 1. Thêm vào Bảng băm để tra cứu O(1)
    danhMucThuoc.insert(thuocMoi);
    Thuoc* moi = danhMucThuoc.search(thuocMoi.getMaThuoc());

    // 2. Thêm vào Cây phân loại (N-ary Tree)
    // Nếu nhóm phân loại chưa tồn tại trong cây thì thêm nhóm vào gốc "KhoTong"
    bool themLaThanhCong = cauTrucKho.insert(tenNhomPhanLoai, thuocMoi.getMaThuoc(), true);
    if (!themLaThanhCong) {
        cauTrucKho.insert("KhoTong", tenNhomPhanLoai, false);
        cauTrucKho.insert(tenNhomPhanLoai, thuocMoi.getMaThuoc(), true);
    }

    // 3. Chỉ mục phụ: danh sách theo mã tự nhiên (chèn có thứ tự), danh sách nhóm, tra cứu không phân biệt hoa thường
    thuTuThuoc.push(moi);
    int i = thuTuThuoc.size() - 1;
    while (i > 0 && soSanhMaTuNhien(thuTuThuoc[i - 1]->getMaThuoc(), moi->getMaThuoc()) > 0) {
        thuTuThuoc[i] = thuTuThuoc[i - 1];
        --i;
    }
    thuTuThuoc[i] = moi;

    bool daCoNhom = false;
    for (int k = 0; k < dsNhom.size(); ++k) {
        if (dsNhom[k] == tenNhomPhanLoai) { daCoNhom = true; break; }
    }
    if (!daCoNhom) dsNhom.push(tenNhomPhanLoai);

    thuocKhongPhanBietHoa.put(chuThuong(moi->getMaThuoc()), moi);
    soPhienBan++;
}

bool QuanLyNhaThuoc::nhapLoKhongDongBo(const string& maThuoc, const LoThuoc& loMoi) {
    Thuoc* th = danhMucThuoc.search(maThuoc);
    if (th == NULL) {
        cout << "[Lỗi] Không tìm thấy thuốc có mã: " << maThuoc << endl;
        return false;
    }
    if (loMoi.getSoLuongTon() <= 0) return false;

    // 1. Thêm lô vào Cây BST_FEFO của thuốc đó
    th->nhapLoMoi(loMoi);

    // 2. Ghi nhận ngày hết hạn của lô vào Cây BST Cảnh Báo Cận Hạn toàn hệ thống
    cayCanhBaoHan.insert(loMoi.getHanSuDung(), loMoi.getMaLo());

    // 3. Chỉ mục phụ: mã lô -> thuốc (phục vụ trang cảnh báo và kiểm tra trùng mã lô)
    maLoSangThuoc.put(chuThuong(loMoi.getMaLo()), th);
    return true;
}

bool QuanLyNhaThuoc::nhapLoThuocMoi(const string& maThuoc, const LoThuoc& loMoi) {
    if (!nhapLoKhongDongBo(maThuoc, loMoi)) return false;

    // 4. Đồng bộ lại số lượng tồn kho trên node lá của cây phân loại
    Thuoc* th = danhMucThuoc.search(maThuoc);
    cauTrucKho.capNhatTonKhoNodeLa(maThuoc, th->tinhTongTonKhoConHan(homNay));
    cauTrucKho.capNhatTonKho();
    soPhienBan++;
    return true;
}

// Chức năng 1: Bán hàng và xuất kho theo quy tắc FEFO
bool QuanLyNhaThuoc::thucHienBanHang(const string& maThuoc, int soLuong, bool laDonViLon, NgayThang ngayBan, const string& maGD, double* giaVonOut) {
    if (giaVonOut != NULL) *giaVonOut = 0.0;

    if (soLuong <= 0) {
        cout << "[Lỗi Bán Hàng] Số lượng bán phải lớn hơn 0" << endl;
        return false;
    }

    Thuoc* th = danhMucThuoc.search(maThuoc);
    if (th == NULL) {
        cout << "[Lỗi Bán Hàng] Không tìm thấy thuốc có mã: " << maThuoc << endl;
        return false;
    }

    // Quy đổi số lượng nếu bán theo đơn vị lớn (hộp/thùng...)
    long long quyDoi = laDonViLon ? (long long)soLuong * th->getTyLeQuyDoi() : soLuong;
    if (quyDoi <= 0 || quyDoi > 1000000000LL) {
        cout << "[Lỗi Bán Hàng] Số lượng quá lớn" << endl;
        return false;
    }
    int soLuongQuyDoi = (int)quyDoi;

    // Chỉ tính tồn của các lô CÒN HẠN: lô đã hết hạn không được phép bán
    int tonBanDuoc = th->tinhTongTonKhoConHan(ngayBan);
    if (tonBanDuoc < soLuongQuyDoi) {
        cout << "[Lỗi Bán Hàng] Không đủ hàng còn hạn trong kho! Hiện bán được: "
             << tonBanDuoc << ", yêu cầu: " << soLuongQuyDoi << endl;
        return false;
    }

    if (!banDongDaKiemTra(th, soLuongQuyDoi, ngayBan, maGD, tonBanDuoc - soLuongQuyDoi, giaVonOut))
        return false;
    cauTrucKho.capNhatTonKho();
    return true;
}

bool QuanLyNhaThuoc::banDongDaKiemTra(Thuoc* th, int soLuongQuyDoi, const NgayThang& ngayBan,
                                       const string& maGD, int tonSauBan, double* giaVonOut) {
    const string maThuoc = th->getMaThuoc();
    double tongGiaVon = th->xuatKhoDaKiemTra(soLuongQuyDoi, &cayCanhBaoHan, &ngayBan);
    if (tongGiaVon < 0) {
        return false;
    }
    if (giaVonOut != NULL) *giaVonOut = tongGiaVon;

    // Doanh thu tính theo giá bán lẻ của đơn vị nhỏ
    double doanhThu = soLuongQuyDoi * th->getGiaBanLe();

    // Ghi nhận giao dịch vào mảng động
    GiaoDich gd(maGD, ngayBan, maThuoc, soLuongQuyDoi, doanhThu, tongGiaVon);
    quanLyBaoCao.addGiaoDich(gd);

    // Cập nhật lại tồn kho (bán được) trong cây phân loại
    if (!(ngayBan == homNay)) tonSauBan = th->tinhTongTonKhoConHan(homNay);
    cauTrucKho.capNhatTonKhoNodeLa(maThuoc, tonSauBan);
    soPhienBan++;

    return true;
}

string QuanLyNhaThuoc::maHoaDonKeTiep() const {
    return dinhDangMaHoaDon(maHoaDonKeTiepSo);
}

KetQuaThanhToan QuanLyNhaThuoc::thanhToanDonHang(const DynamicArray<DongDonHang>& don) {
    KetQuaThanhToan kq;
    if (!choPhepGhiFile()) {
        kq.loi = "Dữ liệu chưa nạp đủ (thuoc.txt / lothuoc.txt) nên không thể bán hàng, tránh mất dữ liệu.";
        return kq;
    }
    if (don.size() == 0) {
        kq.loi = "Đơn hàng trống.";
        return kq;
    }

    // BƯỚC 0: giá có đổi kể từ lúc món được thêm vào giỏ không? Nếu có thì từ chối để thu ngân xác nhận giá mới
    {
        string dsDoi;
        for (int i = 0; i < don.size(); ++i) {
            const DongDonHang& d = don[i];
            const Thuoc* th = danhMucThuoc.search(d.maThuoc);
            if (th == NULL || d.donGiaKhiThem <= 0) continue;
            long long giaNay = (long long)(th->getGiaBanLe() + 0.5) * (d.laDonViLon ? th->getTyLeQuyDoi() : 1);
            if (giaNay != d.donGiaKhiThem) {
                if (!dsDoi.empty()) dsDoi += "; ";
                dsDoi += th->getTenThuoc() + " (" + to_string(d.donGiaKhiThem) + " -> " + to_string(giaNay) + " đ)";
            }
        }
        if (!dsDoi.empty()) {
            kq.giaDaDoi = true;
            kq.loi = "Giá đã thay đổi từ lúc thêm vào giỏ: " + dsDoi + ". Giỏ đã cập nhật theo giá mới, hãy kiểm tra rồi thanh toán lại.";
            return kq;
        }
    }

    // BƯỚC 1: kiểm tra TOÀN BỘ đơn trước khi động vào kho (gộp số lượng của cùng một thuốc, cả viên lẫn hộp)
    struct TonDon { int conLai; long long can; };
    HashMapString<TonDon> tonDon;
    DynamicArray<int> soVien;
    for (int i = 0; i < don.size(); ++i) {
        const DongDonHang& d = don[i];
        const Thuoc* th = danhMucThuoc.search(d.maThuoc);
        if (th == NULL) {
            kq.loi = "Không tìm thấy thuốc " + d.maThuoc + " trong kho.";
            return kq;
        }
        if (d.soLuong <= 0) {
            kq.loi = "Số lượng của " + th->getTenThuoc() + " phải lớn hơn 0.";
            return kq;
        }
        long long vien = d.laDonViLon ? (long long)d.soLuong * th->getTyLeQuyDoi() : d.soLuong;
        if (vien <= 0 || vien > 1000000000LL) {
            kq.loi = "Số lượng quy đổi không hợp lệ cho " + d.maThuoc;
            return kq;
        }
        soVien.push((int)vien);
        if (!tonDon.find(d.maThuoc))
            tonDon.put(d.maThuoc, TonDon{th->tinhTongTonKhoConHan(homNay), 0});
        tonDon.find(d.maThuoc)->can += vien;
    }
    for (int i = 0; i < don.size(); ++i) {
        const TonDon& muc = *tonDon.find(don[i].maThuoc);
        long long can = muc.can;
        int ton = muc.conLai;
        if (can > ton) {
            const Thuoc* th = danhMucThuoc.search(don[i].maThuoc);
            kq.loi = th->getTenThuoc() + ": đơn cần " + to_string(can) + " " + th->getDonViNho() +
                     " nhưng chỉ bán được " + to_string(ton) + " (không tính lô hết hạn).";
            return kq;
        }
    }

    // BƯỚC 2: tất cả đều đủ hàng -> xuất kho FEFO từng dòng, cùng một mã hóa đơn
    string maHD = dinhDangMaHoaDon(maHoaDonKeTiepSo);
    for (int i = 0; i < don.size(); ++i) {
        Thuoc* th = danhMucThuoc.search(don[i].maThuoc);
        TonDon& muc = *tonDon.find(don[i].maThuoc);
        if (!banDongDaKiemTra(th, soVien[i], homNay, maHD, muc.conLai - soVien[i], nullptr)) {
            kq.loi = "Không xuất được thuốc " + don[i].maThuoc + ".";
            break;
        }
        muc.conLai -= soVien[i];
        kq.soDongDaBan++;
    }

    if (kq.soDongDaBan > 0) {
        cauTrucKho.capNhatTonKho(); // Một lần cho tất cả các dòng đã xuất.
        maHoaDonKeTiepSo++;                  // mã hóa đơn đã dùng, không cấp lại
        kq.maHoaDon = maHD;
        kq.daLuuFile = luuTatCa();           // lothuoc.txt (từ BST) + giaodich.txt (các giao dịch mới)
    }
    kq.thanhCong = (kq.soDongDaBan == don.size());
    return kq;
}

// Chức năng 2: Quét và hiển thị các lô thuốc sắp hết hạn bằng Range Search
void QuanLyNhaThuoc::hienThiThuocCanHan(NgayThang ngayHienTai, int soNgayCanhBao) const {
    NgayThang ngayGioiHan = ngayHienTai.congNgay(soNgayCanhBao);

    const auto dsMaLoCanHan = quetLoCanHan(ngayHienTai, ngayGioiHan);
    const int soLuong = dsMaLoCanHan.size();

    cout << "========== DANH SÁCH LÔ THUỐC CẬN HẠN (TRONG " << soNgayCanhBao << " NGÀY) ==========" << endl;
    cout << "Từ ngày: " << ngayHienTai.ngay << "/" << ngayHienTai.thang << "/" << ngayHienTai.nam
         << " Đến ngày: " << ngayGioiHan.ngay << "/" << ngayGioiHan.thang << "/" << ngayGioiHan.nam << endl;
    cout << "Tổng số lô cận hạn tìm thấy: " << soLuong << endl;

    for (int i = 0; i < soLuong; ++i) {
        cout << " - Lô thuốc cảnh báo: " << dsMaLoCanHan[i] << endl;
    }
    cout << "=================================================================" << endl;
}

DynamicArray<string> QuanLyNhaThuoc::quetLoCanHan(NgayThang tuNgay, NgayThang denNgay) const {
    return cayCanhBaoHan.quetThuocCanHan(tuNgay, denNgay);
}

DynamicArray<string> QuanLyNhaThuoc::quetLoHetHan() const {
    NgayThang ngayMin = {1, 1, 1900};
    return quetLoCanHan(ngayMin, homNay);
}

DynamicArray<string> QuanLyNhaThuoc::quetLoSapHetHan() const {
    return quetLoCanHan(homNay.congNgay(1), homNay.congNgay(soNgayCanhBaoHan));
}

int QuanLyNhaThuoc::demLoHetHan() const {
    NgayThang ngayMin = {1, 1, 1900};
    return cayCanhBaoHan.demTrongKhoang(ngayMin, homNay);
}

int QuanLyNhaThuoc::demLoSapHetHan() const {
    return cayCanhBaoHan.demTrongKhoang(homNay.congNgay(1), homNay.congNgay(soNgayCanhBaoHan));
}

// Chức năng 3: Đồng bộ số lượng tồn kho (bán được) của toàn bộ thuốc sang cây phân loại
void QuanLyNhaThuoc::dongBoTonKhoCayPhanLoai() {
    for (int i = 0; i < thuTuThuoc.size(); ++i) {
        cauTrucKho.capNhatTonKhoNodeLa(thuTuThuoc[i]->getMaThuoc(), thuTuThuoc[i]->tinhTongTonKhoConHan(homNay));
    }
    // Chạy duyệt Hậu tự (Post-order) để cộng dồn lên các node cha
    cauTrucKho.capNhatTonKho();
}

// Chức năng 3: Xem tồn kho theo nhóm hàng
int QuanLyNhaThuoc::xemTonKhoNhom(const string& tenNhom) const {
    return cauTrucKho.xemTonKhoNode(tenNhom);
}

// Chức năng 4: In báo cáo doanh thu & lợi nhuận
void QuanLyNhaThuoc::inBaoCaoKinhDoanh(NgayThang tuNgay, NgayThang denNgay) const {
    double doanhThu = quanLyBaoCao.tinhTongDoanhThu(tuNgay, denNgay);
    double loiNhuan = quanLyBaoCao.tinhTongLoiNhuan(tuNgay, denNgay);

    cout << fixed << setprecision(2);
    cout << "========== BÁO CÁO KINH DOANH ==========" << endl;
    cout << "Thời gian từ: " << tuNgay.ngay << "/" << tuNgay.thang << "/" << tuNgay.nam
         << " đến " << denNgay.ngay << "/" << denNgay.thang << "/" << denNgay.nam << endl;
    cout << "Tổng doanh thu : " << doanhThu << " VNĐ" << endl;
    cout << "Lợi nhuận gộp  : " << loiNhuan << " VNĐ" << endl;
    cout << "========================================" << endl;
}

// Chức năng 4: In danh sách Top K thuốc bán chạy nhất sử dụng QuickSort
void QuanLyNhaThuoc::inTopThuocBanChay(int topK) const {
    const auto topList = quanLyBaoCao.layTopBanChay(topK);

    cout << "========== TOP " << topK << " THUỐC BÁN CHẠY NHẤT ==========" << endl;
    if (topList.empty()) {
        cout << "Chưa có dữ liệu giao dịch nào được ghi nhận." << endl;
        cout << "==================================================" << endl;
        return;
    }

    for (int i = 0; i < topList.size(); ++i) {
        cout << "Top " << (i + 1) << " | Mã thuốc: " << topList[i].maThuoc
             << " | Doanh thu: " << fixed << setprecision(2) << topList[i].tongDoanhThu << " VNĐ" << endl;
    }
    cout << "==================================================" << endl;
}

// Thống kê theo thuốc cho GUI (doanh thu, số lượng, giá vốn) - đã sắp xếp bằng QuickSort
DynamicArray<ThongKeThuoc> QuanLyNhaThuoc::layThongKeTheoThuoc(int topK) const {
    return quanLyBaoCao.layTopBanChay(topK);
}

DynamicArray<ThongKeThuoc> QuanLyNhaThuoc::layThongKeThuocTrongKhoang(const NgayThang& tuNgay, const NgayThang& denNgay, int topK) const {
    return quanLyBaoCao.layTopBanChayTrongKhoang(tuNgay, denNgay, topK);
}

void QuanLyNhaThuoc::layThongKeThang(int nam, ThongKeThang ketQua[12]) const {
    quanLyBaoCao.thongKeTheoThang(nam, ketQua);
}

bool QuanLyNhaThuoc::layKhoangNamGiaoDich(int& namNhoNhat, int& namLonNhat) const {
    return quanLyBaoCao.khoangNamGiaoDich(namNhoNhat, namLonNhat);
}

// ==========================================
// Truy vấn dành cho giao diện
// ==========================================

const Thuoc* QuanLyNhaThuoc::timThuoc(const string& maThuoc) const {
    return danhMucThuoc.search(maThuoc);
}

const Thuoc* QuanLyNhaThuoc::timThuocKhongPhanBietHoa(const string& maThuoc) const {
    Thuoc** p = thuocKhongPhanBietHoa.find(chuThuong(trimString(maThuoc)));
    return p != NULL ? *p : NULL;
}

// Thuốc th có đang chứa lô mang mã (đã viết thường) này không? Duyệt cây BST_FEFO của thuốc đó
bool QuanLyNhaThuoc::thuocCoLo(const Thuoc* th, const string& maLoThuong) const {
    bool thay = false;
    auto kiem = [&](const LoThuoc& lo) {
        if (!thay && chuThuong(lo.getMaLo()) == maLoThuong) thay = true;
    };
    th->duyetLo(kiem);
    return thay;
}

const Thuoc* QuanLyNhaThuoc::timThuocTheoMaLo(const string& maLo) const {
    string khoa = chuThuong(trimString(maLo));
    Thuoc** p = maLoSangThuoc.find(khoa);
    if (p == NULL) return NULL;
    return thuocCoLo(*p, khoa) ? *p : NULL;      // lô đã bán hết thì không còn
}

bool QuanLyNhaThuoc::maLoDaTonTai(const string& maLo) const {
    string khoa = chuThuong(trimString(maLo));
    if (maLoLoiSet.contains(khoa)) return true;
    Thuoc** p = maLoSangThuoc.find(khoa);
    return p != NULL && thuocCoLo(*p, khoa);
}

void QuanLyNhaThuoc::datNgayHienTai(const NgayThang& ngay) {
    if (!ngay.hopLe()) return;
    homNay = ngay;
    dongBoTonKhoCayPhanLoai();       // lô hết hạn thay đổi theo ngày nên tồn bán được cũng đổi
    soPhienBan++;
}

// ==========================================
// Ghi file từ cấu trúc dữ liệu
// ==========================================

bool QuanLyNhaThuoc::luuLoThuocRaFile(const string& tenFile) const {
    // Chưa nạp đủ dữ liệu thì không được ghi đè, nếu không sẽ mất toàn bộ lô trong file
    if (!choPhepGhiFile()) return false;

    string tenTam = tenFile + ".tmp";
    bool ghiOk = false;
    {
        ofstream f(tenTam.c_str());
        if (!f.is_open()) return false;

        f << "# ==============================================================================\n";
        f << "# File: lothuoc.txt (Tu dong cap nhat boi ung dung)\n";
        f << "# Dinh dang: MaLo, MaThuoc, SoLuongTon, NgaySanXuat, HanSuDung, GiaNhap\n";
        f << "# ==============================================================================\n";

        for (int i = 0; i < thuTuThuoc.size(); ++i) {
            const Thuoc* th = thuTuThuoc[i];
            auto ghiLo = [&](const LoThuoc& lo) {
                f << lo.getMaLo() << ", "
                  << th->getMaThuoc() << ", "
                  << lo.getSoLuongTon() << ", "
                  << lo.getNgaySanXuat().toString() << ", "
                  << lo.getHanSuDung().toString() << ", "
                  << (long long)(lo.getGiaNhap() + 0.5) << "\n";
            };
            th->duyetLo(ghiLo);                    // duyệt in-order cây BST_FEFO, không sao chép
        }

        if (dongLoLoi.size() > 0) {
            f << "# Cac dong khong nhan ra (HSD sai/khong khop thuoc) - giu nguyen de khong mat du lieu\n";
            for (int i = 0; i < dongLoLoi.size(); ++i) f << dongLoLoi[i] << "\n";
        }

        f.flush();
        ghiOk = f.good();
    }

    if (!ghiOk) {
        ::remove(tenTam.c_str());
        return false;
    }
    if (::rename(tenTam.c_str(), tenFile.c_str()) != 0) {
        // Windows không cho rename đè lên file đã tồn tại -> xóa file cũ rồi đổi tên
        ::remove(tenFile.c_str());
        if (::rename(tenTam.c_str(), tenFile.c_str()) != 0) return false;
    }
    return true;
}

// Ghi nối các giao dịch chưa lưu: maHD, maThuoc, tenThuoc, soLuongVien, doanhThu, tienVon, dd/mm/yyyy
bool QuanLyNhaThuoc::ghiGiaoDichChuaLuu() {
    int tong = quanLyBaoCao.soGiaoDich();
    if (soGiaoDichDaGhi >= tong) return true;
    if (duongDanGiaoDich.empty()) return false;

    bool canXuongDong = fileThieuXuongDongCuoi(duongDanGiaoDich);
    ofstream f(duongDanGiaoDich.c_str(), ios::app);
    if (!f.is_open()) return false;
    if (canXuongDong) f << "\n";
    for (int i = soGiaoDichDaGhi; i < tong; ++i) {
        const GiaoDich& gd = quanLyBaoCao.giaoDichThu(i);
        const Thuoc* th = danhMucThuoc.search(gd.getMaThuoc());
        f << gd.getMaGiaoDich() << ", "
          << gd.getMaThuoc() << ", "
          << (th != NULL ? th->getTenThuoc() : gd.getMaThuoc()) << ", "
          << gd.getSoLuongBan() << ", "
          << llround(gd.getTongTienThu()) << ", "
          << llround(gd.getTongGiaVon()) << ", "
          << gd.getNgayGiaoDich().toString() << "\n";
    }
    f.flush();
    if (!f.good()) return false;
    soGiaoDichDaGhi = tong;
    return true;
}

bool QuanLyNhaThuoc::luuTatCa() {
    bool ok = true;
    if (!duongDanLo.empty()) ok = luuLoThuocRaFile(duongDanLo) && ok;
    ok = ghiGiaoDichChuaLuu() && ok;
    ok = ghiLichSuGiaChuaLuu() && ok;
    return ok;
}

bool QuanLyNhaThuoc::themThuocMoiVaGhiFile(const Thuoc& thuocMoi, const string& tenNhom, const string& tenFile) {
    if (!choPhepGhiFile()) return false;
    if (danhMucThuoc.search(thuocMoi.getMaThuoc()) != NULL) return false;   // trùng mã (khóa bảng băm)

    // Tên mã và tên nhóm cùng là tên node trong cây phân loại nên không được trùng nhau
    string ma = chuThuong(thuocMoi.getMaThuoc()), nhom = chuThuong(tenNhom);
    if (ma == "khotong" || nhom == "khotong" || ma == nhom) return false;
    if (thuocKhongPhanBietHoa.contains(nhom)) return false;                 // tên nhóm trùng mã một thuốc
    for (int i = 0; i < dsNhom.size(); ++i) {
        if (chuThuong(dsNhom[i]) == ma) return false;                       // mã thuốc trùng tên một nhóm
    }

    // Ghi file trước: nếu ghi lỗi thì bộ nhớ không bị thay đổi
    bool canXuongDong = fileThieuXuongDongCuoi(tenFile);
    ofstream f(tenFile.c_str(), ios::app);
    if (!f.is_open()) return false;
    if (canXuongDong) f << "\n";
    f << thuocMoi.getMaThuoc() << ", " << thuocMoi.getTenThuoc() << ", " << tenNhom << ", "
      << thuocMoi.getDonViLon() << ", " << thuocMoi.getDonViNho() << ", "
      << thuocMoi.getTyLeQuyDoi() << ", " << (long long)(thuocMoi.getGiaBanLe() + 0.5) << "\n";
    f.flush();
    if (!f.good()) return false;
    f.close();

    // Vào bảng băm + cây phân loại + các chỉ mục phụ
    themThuocMoiVaoDanhMuc(thuocMoi, tenNhom);
    return true;
}

// ==========================================
// Đổi giá bán lẻ + lịch sử giá
// ==========================================

// Sửa ĐÚNG trường giá (trường thứ 7) của dòng thuốc trong file; giữ nguyên chú thích, thứ tự và các dòng khác.
// Ghi ra file tạm rồi đổi tên, nên lỗi giữa chừng không làm hỏng file cũ.
static bool suaGiaTrongFileThuoc(const string& tenFile, const string& maThuoc, long long giaMoi, string& loi) {
    ifstream in(tenFile.c_str(), ios::binary);
    if (!in.is_open()) { loi = "Không mở được " + tenFile + " để sửa giá."; return false; }

    DynamicArray<string> dong;
    string line;
    bool daSua = false;
    while (getline(in, line)) {
        string cr;
        if (!line.empty() && line[line.size() - 1] == '\r') { cr = "\r"; line.erase(line.size() - 1); }
        string t = trimString(line);
        if (!daSua && !t.empty() && t[0] != '#') {
            size_t p = line.find(',');
            if (trimString(line.substr(0, p)) == maThuoc) {
                size_t pos = 0;
                int dem = 0;
                for (size_t i = 0; i < line.size(); ++i) {
                    if (line[i] == ',' && ++dem == 6) { pos = i; break; }
                }
                if (dem == 6) {
                    string phanSau = line.substr(pos + 1);
                    size_t k = phanSau.find_first_not_of(" \t");
                    string dau = (k == string::npos) ? phanSau : phanSau.substr(0, k);
                    size_t cuoi = phanSau.find(',');
                    string duoi = (cuoi == string::npos) ? "" : phanSau.substr(cuoi);
                    line = line.substr(0, pos + 1) + dau + to_string(giaMoi) + duoi;
                    daSua = true;
                }
            }
        }
        dong.push(line + cr);
    }
    in.close();
    if (!daSua) { loi = "Không tìm thấy dòng của thuốc " + maThuoc + " trong " + tenFile + "."; return false; }

    string tenTam = tenFile + ".tmp";
    bool ghiOk = false;
    {
        ofstream out(tenTam.c_str(), ios::binary);
        if (!out.is_open()) { loi = "Không tạo được file tạm để sửa giá."; return false; }
        for (int i = 0; i < dong.size(); ++i) out << dong[i] << "\n";
        out.flush();
        ghiOk = out.good();
    }
    if (!ghiOk) { ::remove(tenTam.c_str()); loi = "Ghi file giá lỗi, giá cũ được giữ nguyên."; return false; }
    if (::rename(tenTam.c_str(), tenFile.c_str()) != 0) {
        ::remove(tenFile.c_str());
        if (::rename(tenTam.c_str(), tenFile.c_str()) != 0) { loi = "Không thay được file thuốc, giá cũ được giữ nguyên."; return false; }
    }
    return true;
}

bool QuanLyNhaThuoc::giaVonLoXuatTruoc(const Thuoc* th, double& giaVon) const {
    bool thay = false;
    auto f = [&](const LoThuoc& lo) {
        if (!thay && lo.trangThaiHan(homNay, soNgayCanhBaoHan) != HAN_HET_HAN) {
            giaVon = lo.getGiaNhap();
            thay = true;
        }
    };
    th->duyetLo(f);          // duyệt in-order BST_FEFO: lô còn hạn đầu tiên chính là lô xuất trước
    return thay;
}

KetQuaDoiGia QuanLyNhaThuoc::kiemTraDoiGia(const string& maThuoc, long long giaMoi, const string& lyDo) const {
    KetQuaDoiGia r;
    const Thuoc* th = danhMucThuoc.search(maThuoc);
    if (th == NULL) { r.loi = "Không tìm thấy thuốc " + maThuoc + "."; return r; }
    long long giaCu = (long long)(th->getGiaBanLe() + 0.5);
    if (giaMoi < 1 || giaMoi > 100000000LL) { r.loi = "Giá bán lẻ mới phải là số nguyên từ 1 đến 100,000,000 đ."; return r; }
    if (giaMoi == giaCu) { r.loi = "Giá mới trùng với giá hiện tại."; return r; }
    string ly = trimString(lyDo);
    if (ly.empty()) { r.loi = "Thiếu lý do đổi giá."; return r; }
    if (ly.size() > 100) { r.loi = "Lý do quá dài (tối đa 100 ký tự)."; return r; }
    if (ly.find(',') != string::npos || ly.find('\n') != string::npos || ly.find('\r') != string::npos) {
        r.loi = "Lý do không được chứa dấu phẩy hoặc xuống dòng (file lịch sử dùng dấu phẩy ngăn cột).";
        return r;
    }

    double von = 0.0;
    if (giaVonLoXuatTruoc(th, von) && (double)giaMoi <= von) {
        r.canhBao.push("Giá mới " + to_string(giaMoi) + " đ <= giá vốn lô sẽ xuất trước (" + to_string((long long)(von + 0.5)) + " đ/" + th->getDonViNho() + "): bán sẽ không có lãi");
    }
    long long chenh = giaMoi > giaCu ? giaMoi - giaCu : giaCu - giaMoi;
    if (chenh * 100 > giaCu * 30) {
        r.canhBao.push("Giá thay đổi hơn 30% so với giá cũ (" + to_string(giaCu) + " -> " + to_string(giaMoi) + " đ), kiểm tra lại số 0");
    }
    r.thanhCong = true;
    return r;
}

KetQuaDoiGia QuanLyNhaThuoc::capNhatGiaBanLe(const string& maThuoc, long long giaMoi, const string& lyDo) {
    KetQuaDoiGia r = kiemTraDoiGia(maThuoc, giaMoi, lyDo);
    if (!r.thanhCong) return r;
    r.thanhCong = false;
    if (!choPhepGhiFile() || duongDanThuoc.empty()) {
        r.loi = "Dữ liệu chưa nạp đủ nên không thể đổi giá (tránh mất dữ liệu).";
        return r;
    }
    Thuoc* th = danhMucThuoc.search(maThuoc);
    long long giaCu = (long long)(th->getGiaBanLe() + 0.5);

    // 1. Ghi file TRƯỚC: lỗi thì bộ nhớ không bị thay đổi
    string loiFile;
    if (!suaGiaTrongFileThuoc(duongDanThuoc, maThuoc, giaMoi, loiFile)) {
        r.loi = loiFile;
        return r;
    }

    // 2. Đổi trong bảng băm
    th->datGiaBanLe((double)giaMoi);

    // 3. Lịch sử giá (chỉ thêm, không sửa/xóa)
    BanGhiGia bg;
    bg.maThuoc = maThuoc;
    bg.giaCu = giaCu;
    bg.giaMoi = giaMoi;
    bg.ngay = homNay;
    bg.lyDo = trimString(lyDo);
    lichSuGia.push(bg);
    if (!ghiLichSuGiaChuaLuu()) {
        r.canhBao.push("Đã đổi giá nhưng chưa ghi được lichsugia.txt (sẽ ghi lại ở lần lưu sau)");
    }

    soPhienBan++;       // giao diện tự cập nhật bảng thuốc, trang bán hàng, biên lãi
    r.thanhCong = true;
    return r;
}

void QuanLyNhaThuoc::layLichSuGia(const string& maThuoc, int toiDa, DynamicArray<BanGhiGia>& ketQua) const {
    ketQua.clear();
    for (int i = lichSuGia.size() - 1; i >= 0 && ketQua.size() < toiDa; --i) {
        if (lichSuGia[i].maThuoc == maThuoc) ketQua.push(lichSuGia[i]);
    }
}

// Đọc lịch sử: maThuoc, giaCu, giaMoi, dd/mm/yyyy, lyDo (lý do là phần còn lại của dòng)
bool QuanLyNhaThuoc::docLichSuGiaTuFile(const string& tenFile) {
    duongDanLichSuGia = tenFile;
    ifstream inFile(tenFile.c_str());
    if (!inFile.is_open()) return false;      // chưa có file: sẽ được tạo khi đổi giá lần đầu

    string line;
    while (getline(inFile, line)) {
        line = trimString(line);
        if (line.empty() || line[0] == '#') continue;
        size_t p1 = line.find(','), p2 = (p1 == string::npos) ? p1 : line.find(',', p1 + 1);
        size_t p3 = (p2 == string::npos) ? p2 : line.find(',', p2 + 1);
        size_t p4 = (p3 == string::npos) ? p3 : line.find(',', p3 + 1);
        if (p4 == string::npos) continue;
        BanGhiGia bg;
        bg.maThuoc = trimString(line.substr(0, p1));
        bg.giaCu = atoll(trimString(line.substr(p1 + 1, p2 - p1 - 1)).c_str());
        bg.giaMoi = atoll(trimString(line.substr(p2 + 1, p3 - p2 - 1)).c_str());
        NgayThang ngay = NgayThang::parse(trimString(line.substr(p3 + 1, p4 - p3 - 1)));
        if (!ngay.hopLe()) continue;
        bg.ngay = ngay;
        bg.lyDo = trimString(line.substr(p4 + 1));
        lichSuGia.push(bg);
    }
    inFile.close();
    soBanGhiGiaDaGhi = lichSuGia.size();
    return true;
}

bool QuanLyNhaThuoc::ghiLichSuGiaChuaLuu() {
    int tong = lichSuGia.size();
    if (soBanGhiGiaDaGhi >= tong) return true;
    if (duongDanLichSuGia.empty()) return false;

    bool chuaCoFile = !ifstream(duongDanLichSuGia.c_str()).is_open();
    bool canXuongDong = fileThieuXuongDongCuoi(duongDanLichSuGia);
    ofstream f(duongDanLichSuGia.c_str(), ios::app);
    if (!f.is_open()) return false;
    if (chuaCoFile) {
        f << "# Lich su doi gia ban le (chi them, khong sua/xoa)\n";
        f << "# Dinh dang: MaThuoc, GiaCu, GiaMoi, NgayDoi(dd/mm/yyyy), LyDo\n";
    } else if (canXuongDong) {
        f << "\n";
    }
    for (int i = soBanGhiGiaDaGhi; i < tong; ++i) {
        const BanGhiGia& bg = lichSuGia[i];
        f << bg.maThuoc << ", " << bg.giaCu << ", " << bg.giaMoi << ", " << bg.ngay.toString() << ", " << bg.lyDo << "\n";
    }
    f.flush();
    if (!f.good()) return false;
    soBanGhiGiaDaGhi = tong;
    return true;
}
