#ifndef QUAN_LY_NHA_THUOC_H
#define QUAN_LY_NHA_THUOC_H

#include <string>
#include "Thuoc.h"
#include "CTDL_HashTable.h"
#include "CTDL_BST.h"
#include "CTDL_NAryTree.h"
#include "CTDL_Array.h"
#include "CTDL_DynamicArray.h"
#include "CTDL_HashMap.h"

using namespace std;

// ==========================================
// File: QuanLyNhaThuoc.h
// Lớp Controller: Quản lý toàn bộ hệ thống
// Tích hợp tất cả các Cấu trúc dữ liệu TỰ CÀI ĐẶT.
// Đây là NGUỒN DỮ LIỆU DUY NHẤT: giao diện chỉ đọc qua các hàm truy vấn bên dưới
// (trả về chính các class Thuoc/LoThuoc/ThongKeThuoc) và gọi các hàm nghiệp vụ để thay đổi dữ liệu.
// ==========================================

// Một dòng của đơn hàng (giỏ hàng): chỉ mã thuốc + số lượng + đơn vị.
// Tên, đơn giá, thành tiền đều suy ra từ Thuoc nên không lưu trùng.
struct DongDonHang {
    string maThuoc;
    int soLuong;
    bool laDonViLon;          // true: bán theo đơn vị lớn (hộp/vỉ), false: đơn vị nhỏ (viên)
    long long donGiaKhiThem;  // đơn giá (của đúng đơn vị bán) tại lúc thêm vào giỏ; 0 = không kiểm tra thay đổi giá

    DongDonHang() : maThuoc(""), soLuong(0), laDonViLon(false), donGiaKhiThem(0) {}
    DongDonHang(const string& ma, int sl, bool lon, long long gia = 0) : maThuoc(ma), soLuong(sl), laDonViLon(lon), donGiaKhiThem(gia) {}
};

struct KetQuaThanhToan {
    bool thanhCong;       // toàn bộ đơn đã bán
    string maHoaDon;      // mã hóa đơn đã cấp (rỗng nếu chưa bán dòng nào)
    string loi;           // lý do thất bại
    int soDongDaBan;      // số dòng đã xuất kho thành công (khi lỗi giữa chừng)
    bool daLuuFile;       // đã ghi lothuoc.txt và giaodich.txt
    bool giaDaDoi;        // bị từ chối vì giá một số món đã đổi kể từ lúc thêm vào giỏ (chưa bán gì)

    KetQuaThanhToan() : thanhCong(false), maHoaDon(""), loi(""), soDongDaBan(0), daLuuFile(false), giaDaDoi(false) {}
};

// Một lần đổi giá bán lẻ (lưu trong data/lichsugia.txt, không bao giờ sửa/xóa)
struct BanGhiGia {
    string maThuoc;
    long long giaCu;      // đ / đơn vị nhỏ
    long long giaMoi;
    NgayThang ngay;
    string lyDo;

    BanGhiGia() : maThuoc(""), giaCu(0), giaMoi(0), lyDo("") { ngay.ngay = 1; ngay.thang = 1; ngay.nam = 2000; }
};

struct KetQuaDoiGia {
    bool thanhCong;       // hợp lệ (kiemTraDoiGia) hoặc đã đổi (capNhatGiaBanLe)
    string loi;
    DynamicArray<string> canhBao;   // cảnh báo không chặn: bán lỗ, đổi quá lớn, chưa ghi được lịch sử...

    KetQuaDoiGia() : thanhCong(false), loi("") {}
};

class QuanLyNhaThuoc {
private:
    HashTableThuoc danhMucThuoc;        // Chức năng 1 & Tổng hợp: Tra cứu O(1)
    BSTCanhBaoHan cayCanhBaoHan;        // Chức năng 2: Quét hạn sử dụng
    DanhMucTree cauTrucKho;             // Chức năng 3: Phân loại nhóm hàng
    QuanLyGiaoDich quanLyBaoCao;        // Chức năng 4: Doanh thu & QuickSort

    // --- Chỉ mục phụ (dẫn xuất từ các cấu trúc trên, luôn được cập nhật cùng lúc) ---
    DynamicArray<Thuoc*> thuTuThuoc;             // mọi thuốc, sắp theo mã tự nhiên (TH2 trước TH10)
    DynamicArray<string> dsNhom;                 // các nhóm theo thứ tự xuất hiện
    HashMapString<Thuoc*> thuocKhongPhanBietHoa; // mã thuốc viết thường -> Thuoc*
    HashMapString<Thuoc*> maLoSangThuoc;         // mã lô viết thường -> Thuoc* chứa lô đó
    HashMapString<int> maLoLoiSet;               // mã lô của các dòng lô lỗi (vẫn coi là đã dùng)

    // Các dòng trong lothuoc.txt không nạp được (sai định dạng, HSD sai, mã thuốc lạ): giữ nguyên để lưu lại
    DynamicArray<string> dongLoLoi;
    bool daNapThuocOk;     // đã đọc được thuoc.txt
    bool daNapLoOk;        // đã đọc được lothuoc.txt

    NgayThang homNay;              // ngày làm việc (giao diện cập nhật khi sang ngày mới)
    int soNgayCanhBaoHan;          // lô còn không quá số ngày này là "cận hạn"
    unsigned long soPhienBan;      // tăng mỗi khi dữ liệu đổi: giao diện dùng để biết khi nào cần làm mới bộ nhớ đệm

    string duongDanLo;             // đường dẫn các file đã nạp (để tự lưu sau khi bán hàng)
    string duongDanGiaoDich;
    int soGiaoDichDaGhi;           // các giao dịch từ chỉ số này trở đi chưa được ghi ra file
    int maHoaDonKeTiepSo;          // số hóa đơn kế tiếp (tiếp nối số lớn nhất trong giaodich.txt)

    DynamicArray<BanGhiGia> lichSuGia;   // mọi lần đổi giá, theo thứ tự thời gian
    string duongDanThuoc;                // thuoc.txt đã nạp (để sửa dòng giá khi đổi giá)
    string duongDanLichSuGia;
    int soBanGhiGiaDaGhi;                // các bản ghi từ chỉ số này trở đi chưa được ghi ra file

    void ghiNhanDongLoLoi(const string& dong);
    bool thuocCoLo(const Thuoc* th, const string& maLoThuong) const;

    // Chèn lô vào BST_FEFO + BST cảnh báo hạn, CHƯA đồng bộ cây phân loại (dùng khi nạp hàng loạt, đồng bộ 1 lần ở cuối)
    bool nhapLoKhongDongBo(const string& maThuoc, const LoThuoc& loMoi);

    // Controller giữ con trỏ thô nên không cho sao chép
    QuanLyNhaThuoc(const QuanLyNhaThuoc&);
    QuanLyNhaThuoc& operator=(const QuanLyNhaThuoc&);

public:
    QuanLyNhaThuoc();
    ~QuanLyNhaThuoc();

    // --- ĐỌC DỮ LIỆU TỪ FILE TXT ---
    bool docDanhMucThuocTuFile(const string& tenFile);
    bool docLoThuocTuFile(const string& tenFile);        // bỏ qua lô tồn 0; dòng lỗi được giữ lại để không mất dữ liệu
    bool docGiaoDichTuFile(const string& tenFile);       // nạp lịch sử bán + xác định số hóa đơn kế tiếp

    // --- CHỨC NĂNG 1: Nhập - Xuất kho ---
    void themThuocMoiVaoDanhMuc(const Thuoc& thuocMoi, const string& tenNhomPhanLoai);
    bool nhapLoThuocMoi(const string& maThuoc, const LoThuoc& loMoi);   // false nếu thuốc không tồn tại hoặc tồn <= 0
    // Thêm thuốc mới: ghi nối vào file thuoc.txt TRƯỚC, thành công mới đưa vào bảng băm và cây phân loại
    bool themThuocMoiVaGhiFile(const Thuoc& thuocMoi, const string& tenNhom, const string& tenFile);

    // Chỉ bán các lô còn hạn. giaVonOut (nếu có) nhận giá vốn FEFO thực tế của lần bán.
    bool thucHienBanHang(const string& maThuoc, int soLuong, bool laDonViLon, NgayThang ngayBan, const string& maGD, double* giaVonOut = NULL);

    // Thanh toán trọn gói một đơn: kiểm tra TOÀN BỘ đơn trước (gộp số lượng cùng thuốc), rồi xuất kho FEFO từng dòng,
    // ghi giao dịch với một mã hóa đơn chung, và tự lưu lothuoc.txt + giaodich.txt.
    KetQuaThanhToan thanhToanDonHang(const DynamicArray<DongDonHang>& don);
    string maHoaDonKeTiep() const;                       // mã sẽ cấp cho đơn kế tiếp (HD0007...)

    // --- CHỨC NĂNG 2: Cảnh báo cận hạn ---
    void hienThiThuocCanHan(NgayThang ngayHienTai, int soNgayCanhBao) const;
    // Range Search trên BST: trả về mảng mã lô có hạn trong [tuNgay, denNgay] (cấp phát đúng kích thước,
    // người gọi phải delete[]; soLuong = số phần tử hợp lệ)
    string* quetLoCanHan(NgayThang tuNgay, NgayThang denNgay, int& soLuong) const;
    string* quetLoHetHan(int& soLuong) const;            // hạn <= hôm nay
    string* quetLoSapHetHan(int& soLuong) const;         // từ ngày mai đến hôm nay + soNgayCanhBao
    int demLoHetHan() const;                             // đếm bằng BST, không cấp phát
    int demLoSapHetHan() const;

    // --- CHỨC NĂNG 3: Quản lý số lượng & Phân loại ---
    void dongBoTonKhoCayPhanLoai();                      // tồn trên cây = tồn BÁN ĐƯỢC (lô còn hạn) theo ngày hiện tại
    int xemTonKhoNhom(const string& tenNhom) const;
    int tonKhoToanKho() const { return xemTonKhoNhom("KhoTong"); }

    // --- CHỨC NĂNG 4: Báo cáo Doanh thu & Lợi nhuận ---
    void inBaoCaoKinhDoanh(NgayThang tuNgay, NgayThang denNgay) const;
    void inTopThuocBanChay(int topK) const;
    // Thống kê theo thuốc (đã QuickSort giảm dần theo doanh thu). Mảng trả về phải delete[]
    ThongKeThuoc* layThongKeTheoThuoc(int topK, int& soLuong) const;
    // Báo cáo theo kỳ: top thuốc trong [tuNgay, denNgay]; 12 tháng của một năm; khoảng năm có giao dịch
    ThongKeThuoc* layThongKeThuocTrongKhoang(const NgayThang& tuNgay, const NgayThang& denNgay, int topK, int& soLuong) const;
    void layThongKeThang(int nam, ThongKeThang ketQua[12]) const;
    bool layKhoangNamGiaoDich(int& namNhoNhat, int& namLonNhat) const;

    // --- TRUY VẤN CHO GIAO DIỆN (chỉ đọc, không sao chép dữ liệu) ---
    const Thuoc* timThuoc(const string& maThuoc) const;                       // chính xác, O(1)
    const Thuoc* timThuocKhongPhanBietHoa(const string& maThuoc) const;       // O(1)
    const Thuoc* timThuocTheoMaLo(const string& maLo) const;                  // thuốc đang chứa lô đó (nếu lô còn)
    int soThuoc() const { return thuTuThuoc.size(); }
    const Thuoc* thuocThu(int i) const { return thuTuThuoc[i]; }              // theo mã tự nhiên
    int soNhom() const { return dsNhom.size(); }
    const string& tenNhom(int i) const { return dsNhom[i]; }
    int tonBanDuoc(const Thuoc* th) const { return th->tinhTongTonKhoConHan(homNay); }
    bool maLoDaTonTai(const string& maLo) const;                              // kể cả mã lô của dòng lỗi

    // Duyệt mọi lô của mọi thuốc (theo thứ tự thuốc rồi thứ tự FEFO) không sao chép: f(const Thuoc&, const LoThuoc&)
    template <typename F>
    void duyetMoiLo(F& f) const {
        for (int i = 0; i < thuTuThuoc.size(); ++i) {
            const Thuoc* th = thuTuThuoc[i];
            auto lamViec = [&](const LoThuoc& lo) { f(*th, lo); };
            th->duyetLo(lamViec);
        }
    }

    // --- TRẠNG THÁI CHUNG ---
    void datNgayHienTai(const NgayThang& ngay);
    const NgayThang& ngayHienTai() const { return homNay; }
    int soNgayCanhBao() const { return soNgayCanhBaoHan; }
    unsigned long phienBan() const { return soPhienBan; }

    // Duyệt bảng băm: mọi thuốc, sắp theo mã tự nhiên. Mảng con trỏ trả về phải delete[]
    // (chỉ delete[] mảng, KHÔNG delete từng Thuoc vì chúng thuộc bảng băm)
    Thuoc** layTatCaThuoc(int& soLuong) const;

    // --- ĐỔI GIÁ BÁN LẺ ---
    bool docLichSuGiaTuFile(const string& tenFile);
    // Kiểm tra (không thay đổi gì): lỗi chặn + cảnh báo (bán lỗ so với lô xuất trước, đổi quá 30%)
    KetQuaDoiGia kiemTraDoiGia(const string& maThuoc, long long giaMoi, const string& lyDo) const;
    // Đổi giá: sửa ĐÚNG dòng của thuốc trong thuoc.txt (qua file tạm) TRƯỚC, thành công mới đổi trong bộ nhớ,
    // rồi ghi lịch sử. Ghi thuoc.txt lỗi thì giá cũ giữ nguyên.
    KetQuaDoiGia capNhatGiaBanLe(const string& maThuoc, long long giaMoi, const string& lyDo);
    // Các lần đổi giá gần nhất của một thuốc (mới nhất trước)
    void layLichSuGia(const string& maThuoc, int toiDa, DynamicArray<BanGhiGia>& ketQua) const;
    // Giá vốn (đ/đơn vị nhỏ) của lô CÒN HẠN sẽ được xuất trước theo FEFO; false nếu thuốc hết hàng bán được
    bool giaVonLoXuatTruoc(const Thuoc* th, double& giaVon) const;
    bool ghiLichSuGiaChuaLuu();

    // --- LƯU FILE ---
    // Ghi lại toàn bộ lô từ các cây BST_FEFO (+ các dòng lô lỗi đã giữ) ra file qua file tạm
    bool luuLoThuocRaFile(const string& tenFile) const;
    bool ghiGiaoDichChuaLuu();                           // ghi nối các giao dịch mới vào giaodich.txt
    bool luuTatCa();                                     // lothuoc.txt + giaodich.txt (theo đường dẫn đã nạp)
    bool choPhepGhiFile() const { return daNapThuocOk && daNapLoOk; }
    const string* layDongLoLoi(int& soLuong) const { soLuong = dongLoLoi.size(); return dongLoLoi.data(); }
};

#endif // QUAN_LY_NHA_THUOC_H
