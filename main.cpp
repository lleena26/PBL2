#include <iostream>
#include <iomanip>
#include <string>
#include <limits>
#include "QuanLyNhaThuoc.h"

using namespace std;

// Xóa bộ đệm bàn phím tránh trôi lệnh nhập liệu
void xoaBoDem() {
    cin.clear();
    cin.ignore(numeric_limits<streamsize>::max(), '\n');
}

// Nhập ngày tháng an toàn từ bàn phím
NgayThang nhapNgayThang(const string& thongBao) {
    NgayThang nt;
    while (true) {
        cout << thongBao << " (Nhap ngay thang nam, vd: 1 10 2024): ";
        if (cin >> nt.ngay >> nt.thang >> nt.nam) {
            if (nt.thang >= 1 && nt.thang <= 12 && nt.ngay >= 1 && nt.ngay <= 31 && nt.nam >= 2000) {
                return nt;
            }
        }
        cout << "[!] Ngay thang nam khong hop le, vui long nhap lai!\n";
        xoaBoDem();
    }
}

// Menu chính bằng ngôn ngữ thực tế nhà thuốc (không dùng từ ngữ code)
void inMenu() {
    cout << "\n==================================================================\n";
    cout << "             PHAN MEM QUAN LY NHA THUOC                           \n";
    cout << "==================================================================\n";
    cout << "  1. Nap du lieu tu file (thuoc.txt va lothuoc.txt)               \n";
    cout << "  2. Xem ton kho theo nhom thuoc                                  \n";
    cout << "  3. Kiem tra thuoc sap het han                                   \n";
    cout << "  4. Ban hang (Tu dong xuat lo co han dung gan nhat)              \n";
    cout << "  5. Them thuoc moi vao danh muc                                  \n";
    cout << "  6. Nhap lo hang moi vao kho                                     \n";
    cout << "  7. Xem bao cao doanh thu & loi nhuan                            \n";
    cout << "  8. Xem danh sach thuoc ban chay nhat                            \n";
    cout << "  0. Thoat chuong trinh                                           \n";
    cout << "==================================================================\n";
    cout << "-> Nhap lua chon cua ban [0-8]: ";
}

int main() {
    QuanLyNhaThuoc app;
    int luaChon;

    // Tự động nạp dữ liệu ban đầu từ file nếu có
    cout << "Dang khoi dong he thong nha thuoc...\n";
    app.docDanhMucThuocTuFile("thuoc.txt");
    app.docLoThuocTuFile("lothuoc.txt");

    do {
        inMenu();
        if (!(cin >> luaChon)) {
            cout << "[!] Lua chon khong hop le. Vui long nhap so tu 0 den 8!\n";
            xoaBoDem();
            continue;
        }

        switch (luaChon) {
            case 1: {
                cout << "\n--- NAP DU LIEU KHO TU FILE TEXT ---\n";
                string fileThuoc, fileLo;
                xoaBoDem();
                cout << "Nhap ten file danh muc thuoc (Enter de chon 'thuoc.txt'): ";
                getline(cin, fileThuoc);
                if (fileThuoc.empty()) fileThuoc = "thuoc.txt";

                cout << "Nhap ten file lo hang (Enter de chon 'lothuoc.txt'): ";
                getline(cin, fileLo);
                if (fileLo.empty()) fileLo = "lothuoc.txt";

                app.docDanhMucThuocTuFile(fileThuoc);
                app.docLoThuocTuFile(fileLo);
                break;
            }

            case 2: {
                cout << "\n--- KIEM TRA TON KHO THEO TUNG NHOM THUOC ---\n";
                cout << "- Tong ton toan bo nha thuoc: " << app.xemTonKhoNhom("KhoTong") << " vien\n";
                cout << "- Nhom Thuoc Giam Dau       : " << app.xemTonKhoNhom("ThuocGiamDau") << " vien\n";
                cout << "- Nhom Thuoc Khang Sinh     : " << app.xemTonKhoNhom("ThuocKhangSinh") << " vien\n";
                cout << "- Nhom Thuoc Tieu Hoa       : " << app.xemTonKhoNhom("ThuocTieuHoa") << " vien\n";
                cout << "- Nhom Thuoc Cam Cum        : " << app.xemTonKhoNhom("ThuocCamCum") << " vien\n";
                break;
            }

            case 3: {
                cout << "\n--- DANH SACH THUOC SAP HET HAN CAN UU TIEN BAN ---\n";
                NgayThang ngayHienTai = nhapNgayThang("Nhap ngay kiem tra hom nay");
                int soNgay;
                cout << "Canh bao thuoc het han trong vong bao nhieu ngay toi (vd: 30, 60 ngay): ";
                while (!(cin >> soNgay) || soNgay <= 0) {
                    cout << "[!] So ngay phai lon hon 0. Nhap lai: ";
                    xoaBoDem();
                }
                app.hienThiThuocCanHan(ngayHienTai, soNgay);
                break;
            }

            case 4: {
                cout << "\n--- TAO DON BAN HANG (XUAT KHO) ---\n";
                string maGD, maThuoc;
                int soLuong, loaiDonVi;

                xoaBoDem();
                cout << "Nhap ma hoa don (vd: HD01): ";
                getline(cin, maGD);
                cout << "Nhap ma thuoc can ban (vd: TH01): ";
                getline(cin, maThuoc);

                cout << "Don vi ban:\n";
                cout << "  0. Ban le (Vien / Goi / Ong)\n";
                cout << "  1. Ban si (Hop / Vi / Thung)\n";
                cout << "-> Chon don vi [0/1]: ";
                while (!(cin >> loaiDonVi) || (loaiDonVi != 0 && loaiDonVi != 1)) {
                    cout << "[!] Vui long chi chon 0 hoac 1: ";
                    xoaBoDem();
                }

                cout << "Nhap so luong can ban: ";
                while (!(cin >> soLuong) || soLuong <= 0) {
                    cout << "[!] So luong phai lon hon 0: ";
                    xoaBoDem();
                }

                NgayThang ngayBan = nhapNgayThang("Nhap ngay ban");

                cout << "\nDang xu ly xuat kho theo han dung gan nhat...\n";
                bool ok = app.thucHienBanHang(maThuoc, soLuong, (loaiDonVi == 1), ngayBan, maGD);
                if (ok) {
                    cout << "==> BAN HANG THANH CONG!\n";
                    cout << "    - He thong da tu dong tru tu lo co han dung gan nhat.\n";
                    cout << "    - Neu lo nao da ban het, he thong tu dong go khoi danh sach canh bao.\n";
                } else {
                    cout << "==> BAN HANG THAT BAI! (Kiem tra lai ton kho hoac ma thuoc)\n";
                }
                break;
            }

            case 5: {
                cout << "\n--- THEM THUOC MOI VAO DANH MUC ---\n";
                string ma, ten, nhom, dvLon, dvNho;
                int tyLe;
                double giaBan;

                xoaBoDem();
                cout << "Nhap ma thuoc (vd: TH06): ";
                getline(cin, ma);
                cout << "Nhap ten thuoc: ";
                getline(cin, ten);
                cout << "Nhap nhom thuoc (vd: ThuocGiamDau): ";
                getline(cin, nhom);
                cout << "Nhap don vi lon (vd: Hop): ";
                getline(cin, dvLon);
                cout << "Nhap don vi nho (vd: Vien): ";
                getline(cin, dvNho);

                cout << "Nhap ty le quy doi (1 " << dvLon << " = bao nhieu " << dvNho << "): ";
                while (!(cin >> tyLe) || tyLe <= 0) {
                    cout << "[!] Ty le phai > 0: ";
                    xoaBoDem();
                }

                cout << "Nhap gia ban le 1 " << dvNho << " (VNĐ): ";
                while (!(cin >> giaBan) || giaBan < 0) {
                    cout << "[!] Gia ban phai >= 0: ";
                    xoaBoDem();
                }

                Thuoc thMoi(ma, ten, nhom, dvLon, dvNho, tyLe, giaBan);
                app.themThuocMoiVaoDanhMuc(thMoi, nhom);
                cout << "-> Da them thanh cong thuoc '" << ten << "' vao kho!\n";
                break;
            }

            case 6: {
                cout << "\n--- NHAP LO HANG MOI VAO KHO ---\n";
                string maThuoc, maLo;
                int soLuong;
                double giaNhap;

                xoaBoDem();
                cout << "Nhap ma thuoc: ";
                getline(cin, maThuoc);
                cout << "Nhap ma lo moi (vd: L08): ";
                getline(cin, maLo);

                cout << "Nhap so luong nhap (tinh theo don vi nho): ";
                while (!(cin >> soLuong) || soLuong <= 0) {
                    cout << "[!] So luong phai > 0: ";
                    xoaBoDem();
                }

                NgayThang nsx = nhapNgayThang("Nhap ngay san xuat");
                NgayThang hsd = nhapNgayThang("Nhap han su dung");

                cout << "Nhap gia von (VNĐ / don vi nho): ";
                while (!(cin >> giaNhap) || giaNhap < 0) {
                    cout << "[!] Gia von phai >= 0: ";
                    xoaBoDem();
                }

                LoThuoc loMoi(maLo, maThuoc, soLuong, nsx, hsd, giaNhap);
                app.nhapLoThuocMoi(maThuoc, loMoi);
                cout << "-> Da nhap thanh cong lo '" << maLo << "' vao he thong!\n";
                break;
            }

            case 7: {
                cout << "\n--- BAO CAO DOANH THU & LOI NHUAN ---\n";
                NgayThang tuNgay = nhapNgayThang("Nhap tu ngay");
                NgayThang denNgay = nhapNgayThang("Nhap den ngay");
                app.inBaoCaoKinhDoanh(tuNgay, denNgay);
                break;
            }

            case 8: {
                cout << "\n--- TOP CAC MAT HANG BAN CHAY NHAT ---\n";
                int k;
                cout << "Xem bao nhieu san pham dung dau (vd: 3, 5): ";
                while (!(cin >> k) || k <= 0) {
                    cout << "[!] So luong phai > 0: ";
                    xoaBoDem();
                }
                app.inTopThuocBanChay(k);
                break;
            }

            case 0:
                cout << "\nCam on ban da su dung phan mem. Hen gap lai!\n";
                break;

            default:
                cout << "[!] Lua chon khong hop le, vui long chon tu 0 den 8!\n";
                break;
        }

        if (luaChon != 0) {
            cout << "\nNhan Enter de quay lai Menu chinh...";
            xoaBoDem();
            cin.get();
        }

    } while (luaChon != 0);

    return 0;
}








dpdpndpddpddpddpddpddpd