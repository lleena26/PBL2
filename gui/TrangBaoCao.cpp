#include "CuaSo.h"

void CuaSo::veTrangBaoCao() {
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
        return;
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

}
