#include "CuaSo.h"
#include <rlgl.h>
#include "HopThoaiNhapKho.h"

int main() {
    QuanLyNhaThuoc app;
    CuaSo cuaSo(app);
    cuaSo.chay();
    return 0;
}

void CuaSo::chay() {
    SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_WINDOW_HIGHDPI | FLAG_MSAA_4X_HINT);
    InitWindow(screenWidth, screenHeight, "PBL Pharmacity - Quản Lý Nhà Thuốc GPP");
    SetWindowMinSize(670, 390);
    // Trên Mac giữ thanh tiêu đề để nút xanh điều khiển toàn màn hình của macOS.
#ifndef __APPLE__
    ToggleBorderlessWindowed();
#endif
    SetTargetFPS(60);
    SetExitKey(KEY_NULL);   // Esc chỉ dùng để xóa ô tìm kiếm / đóng hộp thoại, không được làm thoát ứng dụng

    NapFontThongMinh();

    // Controller là nguồn dữ liệu DUY NHẤT: nạp file vào các cấu trúc dữ liệu tự cài đặt.
    // Giao diện chỉ đọc lại qua các hàm truy vấn của controller, không giữ bản sao dữ liệu.
    app.datNgayHienTai(LayNgayHienTai());
    app.docDanhMucThuocTuFile(FILE_THUOC);
    app.docLoThuocTuFile(FILE_LO);
    app.docGiaoDichTuFile(FILE_GIAO_DICH);
    app.docLichSuGiaTuFile(FILE_LICH_SU_GIA);     // lịch sử đổi giá (chỉ thêm, không sửa/xóa)

    namBaoCao = app.ngayHienTai().nam;
    if (!app.choPhepGhiFile()) {
        thongBao = "[Lỗi] Không đọc đủ data/thuoc.txt và data/lothuoc.txt - ứng dụng sẽ KHÔNG ghi đè file lô.";
    } else {
        int soDongLoi = 0;
        app.layDongLoLoi(soDongLoi);
        if (soDongLoi > 0) {
            thongBao = "[Cảnh báo] " + to_string(soDongLoi) + " dòng lô lỗi/không khớp thuốc (HSD sai...) - đã giữ nguyên trong file.";
        }
    }

    // ================= VÒNG LẶP ĐỒ HỌA CHÍNH =================
    while (!WindowShouldClose()) {

        // Sang ngày mới khi ứng dụng đang mở: cập nhật ngày làm việc (hạn dùng, tồn bán được, cảnh báo đổi theo)
        {
            NgayThang homNay = LayNgayHienTai();
            if (!(homNay == app.ngayHienTai())) app.datNgayHienTai(homNay);
        }

        // Vào trang Bán hàng: ô tìm kiếm nhận phím, bỏ các phím còn tồn trong hàng đợi
        if (trang != trangTruoc) {
            trangTruoc = trang;
            if (trang == TRANG_BAN_HANG) {
                g_oFocus = ID_TIM_BAN_HANG;
                while (GetCharPressed() > 0) {}
                while (GetKeyPressed() > 0) {}
            }
        }

        // Chỉ truy vấn lại controller khi dữ liệu hoặc bộ lọc đổi
        LamMoiBoNhoDem(boNho, app, nhomLoc, tuKhoaTimKiem, namBaoCao, thangBaoCao, tuKhoaKho);

        // Dùng cùng hệ tọa độ logic cho camera và chuột, kể cả trên màn hình Retina.
        const int w = GetScreenWidth(), h = GetScreenHeight();
        const float tiLe = min(max(w, 1) / float(screenWidth), max(h, 1) / float(screenHeight));
        const int x = int((w - screenWidth * tiLe) / 2);
        const int y = int((h - screenHeight * tiLe) / 2);
        SetMouseOffset(-x, -y);
        SetMouseScale(1 / tiLe, 1 / tiLe);

        BeginDrawing();
        ClearBackground(Color{19, 35, 55, 255});
        // Giữ phép biến đổi HiDPI do BeginDrawing thiết lập trên màn hình Retina.
        rlPushMatrix();
        rlTranslatef(float(x), float(y), 0);
        rlScalef(tiLe, tiLe, 1);
        DrawRectangle(0, 0, screenWidth, screenHeight, PMC_BG);

        XuLyKeoThaFile(app, trang);           // kéo-thả file .txt vào cửa sổ để nhập hàng loạt
        g_khoaNenUI = DangMoNhapKho();                // hộp thoại mở: chặn thao tác lên màn hình phía sau

        // ================= 1. THANH HEADER PBL PHARMACITY =================
        DrawRectangle(0, 0, screenWidth, 58, PMC_BLUE);

        // Logo thương hiệu PBL Pharmacity
        VeChu("PBL", 25, 14, 25, WHITE, true);
        VeChu("Pharmacity", 78, 14, 25, PMC_GREEN, true);
        VeChu("|  Hệ Thống Nhà Thuốc Chuẩn GPP", 215, 20, 14, Color{220, 240, 255, 255});

        // 4 Nút Menu KiotViet / Pharmacity
        if (VeNut(Rectangle{580, 10, 175, 38}, "Kho Thuốc & Lô", (trang == TRANG_KHO ? PMC_BLUE_DARK : PMC_BLUE), WHITE, 14, true)) {
            trang = TRANG_KHO;
        }

        string textTabBan = "Bán Hàng (" + to_string(gioHang.size()) + " món)";
        if (VeNut(Rectangle{765, 10, 185, 38}, textTabBan.c_str(), (trang == TRANG_BAN_HANG ? PMC_BLUE_DARK : PMC_BLUE), WHITE, 14, true)) {
            trang = TRANG_BAN_HANG;
        }

        // Số lô cận hạn + đã hết hạn: đếm bằng BST cảnh báo (không duyệt toàn bộ kho)
        int soLoCanhBao = boNho.soHetHan + boNho.soSapHetHan;

        string textCanHan = "Cảnh Báo Hạn (" + to_string(soLoCanhBao) + ")";
        Color colCanHan = (soLoCanhBao > 0) ? Color{255, 230, 110, 255} : WHITE;
        if (VeNut(Rectangle{960, 10, 175, 38}, textCanHan.c_str(), (trang == TRANG_CANH_BAO ? PMC_BLUE_DARK : PMC_BLUE), colCanHan, 14, true)) {
            trang = TRANG_CANH_BAO;
        }

        if (VeNut(Rectangle{1145, 10, 175, 38}, "Báo Cáo Doanh Thu", (trang == TRANG_BAO_CAO ? PMC_BLUE_DARK : PMC_BLUE), WHITE, 14, true)) {
            trang = TRANG_BAO_CAO;
        }

        // ================= 2. NỘI DUNG TỪNG MÀN HÌNH =================
        switch (trang) {
            case TRANG_KHO: veTrangKho(); break;
            case TRANG_BAN_HANG: veTrangBanHang(); break;
            case TRANG_CANH_BAO: veTrangCanhBao(); break;
            case TRANG_BAO_CAO: veTrangBaoCao(); break;
        }

        // Chân trang hiển thị thông tin hệ thống
        DrawRectangle(0, screenHeight - 24, screenWidth, 24, Color{242, 245, 248, 255});
        DrawLine(0, screenHeight - 24, screenWidth, screenHeight - 24, PMC_BORDER);
        string infoFooter = "PBL Pharmacity - Hệ Thống Quản Lý Nhà Thuốc GPP (PBL2)";
        VeChu(infoFooter.c_str(), 25, screenHeight - 17, 11, PMC_TEXT_MUTED);

#ifndef __APPLE__
        const bool toanManHinh = IsWindowState(FLAG_BORDERLESS_WINDOWED_MODE);
        bool doiCheDo = VeNut({screenWidth - 180, screenHeight - 22, 160, 20},
            toanManHinh ? "Thu về cửa sổ (F11)" : "Toàn màn hình (F11)",
            Color{228, 236, 246, 255}, PMC_BLUE_DARK, 12, true);

#endif
        VeHopThoaiNhapKho(app, maThuocChon, thongBao);
        g_khoaNenUI = false;

        rlPopMatrix();
        EndDrawing();
#ifndef __APPLE__
        if (doiCheDo || IsKeyPressed(KEY_F11)) ToggleBorderlessWindowed();
#endif
    }

    if (g_fontMain.texture.id != GetFontDefault().texture.id) UnloadFont(g_fontMain);
    if (g_fontBold.texture.id != GetFontDefault().texture.id && g_fontBold.texture.id != g_fontMain.texture.id) UnloadFont(g_fontBold);

    // GHI ĐỒNG BỘ LẦN CUỐI KHI TẮT ỨNG DỤNG (lô từ các cây BST_FEFO + các giao dịch chưa lưu)
    app.luuTatCa();

    CloseWindow();
}
