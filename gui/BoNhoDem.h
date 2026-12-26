#pragma once
#include "GiaoDienChung.h"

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

void LamMoiBoNhoDem(BoNhoDemGiaoDien& c, const QuanLyNhaThuoc& app, const string& nhomLoc, const string& tuKhoa,
                           int namBaoCao, int thangBaoCao, const string& tuKhoaKho = "");
