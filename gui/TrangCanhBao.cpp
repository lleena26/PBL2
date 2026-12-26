#include "CuaSo.h"

void CuaSo::veTrangCanhBao() {
    DrawRectangleRounded(Rectangle{40, 75, 1260, 675}, 0.02f, 4, PMC_PANEL);
    DrawRectangleRoundedLines(Rectangle{40, 75, 1260, 675}, 0.02f, 4, PMC_BORDER);

    VeChu("Danh Sách Lô Thuốc Cần Ưu Tiên Bán Gấp (Cảnh Báo Cận Hạn)", 75, 105, 20, PMC_TEXT_DARK, true);
    VeChu(("Hiển thị lô đã hết hạn và lô còn hạn dưới " + to_string(app.soNgayCanhBao()) + " ngày cần ưu tiên bán.").c_str(), 75, 140, 13, PMC_TEXT_MUTED);

    // Danh sách lấy từ cây BST cảnh báo hạn (Range Search), đã nằm sẵn trong bộ nhớ đệm
    const vector<MucCanhBao>& dsCanhBao = boNho.canhBao;

    // Danh sách cuộn được: thanh trượt bên phải, lăn chuột hoặc kéo thanh để xem thêm
    static int dauDanhSach = 0;
    const int SO_THE = 6;
    int tongMuc = (int)dsCanhBao.size();
    VeThanhTruot(5, Rectangle{1274, 180, 6, 565}, Rectangle{75, 170, 1200, 580}, tongMuc, SO_THE, dauDanhSach);

    if (tongMuc > SO_THE) {
        string phanTrang = "Hiển thị " + to_string(dauDanhSach + 1) + "-" + to_string(min(tongMuc, dauDanhSach + SO_THE)) +
                           " / " + to_string(tongMuc) + " (cuộn chuột)";
        VeChu(phanTrang.c_str(), 1000, 110, 12, PMC_TEXT_MUTED, true);
    }

    float yWarning = 180;
    for (int idx = dauDanhSach; idx < tongMuc && idx < dauDanhSach + SO_THE; ++idx) {
        const MucCanhBao& mc = dsCanhBao[idx];
        const Thuoc* thuoc = mc.thuoc;
        const LoThuoc& lo = mc.lo;
        bool hetHan = mc.hetHan;

        DrawRectangleRounded(Rectangle{75, yWarning, 1190, 85}, 0.03f, 4, hetHan ? Color{255, 226, 226, 255} : Color{255, 242, 242, 255});
        DrawRectangleRoundedLines(Rectangle{75, yWarning, 1190, 85}, 0.03f, 4, hetHan ? PMC_RED : Color{255, 180, 180, 255});

        string alertTitle = (hetHan ? "ĐÃ HẾT HẠN: Lô " : "CẢNH BÁO: Lô ") + lo.getMaLo() + " (" + thuoc->getTenThuoc() + " - " + thuoc->getMaThuoc() + ") " +
                            (hetHan ? "đã hết hạn ngày " : "hết hạn ngày ") + lo.getHanSuDung().toString();
        VeChu(alertTitle.c_str(), 105, yWarning + 18, 15, PMC_RED, true);

        string alertSub = "Số lượng tồn: " + to_string(lo.getSoLuongTon()) + " viên. Giá vốn: " + DinhDangTien((long long)(lo.getGiaNhap() + 0.5)) +
                          (hetHan ? ". Không được phép bán - cần loại bỏ khỏi kho!" : ". Cần ưu tiên bán trước vì sắp hết hạn!");
        VeChu(alertSub.c_str(), 105, yWarning + 45, 13, PMC_TEXT_DARK);

        if (hetHan) {
            VeChu("Chặn bán - cần loại bỏ", 1055, yWarning + 32, 13, PMC_RED, true);
        } else if (VeNut(Rectangle{1060, yWarning + 20, 180, 42}, "Bán Lô Này Ngay >>", PMC_GREEN, WHITE, 13, true)) {
            // Chọn đúng thuốc này, xóa từ khóa cũ (nếu không thuốc có thể không nằm trong kết quả tìm)
            trang = TRANG_BAN_HANG;
            maDangChonBan = thuoc->getMaThuoc();
            tuKhoaTimKiem.clear();
            chonDonViLon = false;
            soLuongThem = max(1, min(lo.getSoLuongTon(), app.tonBanDuoc(thuoc)));
            thongBao = "Đã chọn " + thuoc->getTenThuoc() + " (lô " + lo.getMaLo() + " cận hạn). Kiểm tra số lượng rồi thêm vào đơn.";
        }

        yWarning += 95;
    }

    if (tongMuc == 0) {
        DrawRectangleRounded(Rectangle{75, 180, 1190, 105}, 0.03f, 4, PMC_GREEN_LIGHT);
        DrawRectangleRoundedLines(Rectangle{75, 180, 1190, 105}, 0.03f, 4, Color{180, 240, 180, 255});

        VeChu("KHO THUỐC AN TOÀN: Không có lô thuốc nào cận hạn hoặc đã hết hạn!", 105, 215, 16, PMC_GREEN, true);
        VeChu("Tất cả các lô cận hạn đã được bán hết và tự động gỡ khỏi danh sách cảnh báo.", 105, 245, 13, PMC_TEXT_MUTED);
    }

}
