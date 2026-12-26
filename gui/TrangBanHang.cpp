#include "CuaSo.h"
#include "HopThoaiNhapKho.h"
#include "BoGoTiengViet.h"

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

void CuaSo::veTrangBanHang() {
    // Đơn trước đã thanh toán mà nhân viên tiếp tục thêm hàng -> tự mở đơn mới (tránh bán lại món cũ)
    auto batDauDonMoiNeuCan = [&]() {
        if (daThanhToanDon) {
            gioHang.clear();
            daThanhToanDon = false;
        }
    };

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

}
