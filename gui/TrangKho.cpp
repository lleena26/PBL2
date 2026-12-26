#include "CuaSo.h"
#include "HopThoaiNhapKho.h"
#include "BoGoTiengViet.h"

void CuaSo::veTrangKho() {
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
    if (boNho.soHetHan + boNho.soSapHetHan > 0) {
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
            MoSuaGia(app, maThuocChon);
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

}
