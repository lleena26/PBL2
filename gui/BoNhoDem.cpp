#include "BoNhoDem.h"
#include "BoGoTiengViet.h"

void LamMoiBoNhoDem(BoNhoDemGiaoDien& c, const QuanLyNhaThuoc& app, const string& nhomLoc, const string& tuKhoa,
                           int namBaoCao, int thangBaoCao, const string& tuKhoaKho) {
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
