#pragma once
#include "GiaoDienChung.h"

void MoHopThoaiNhapKho(int tab, QuanLyNhaThuoc& app, const string& maThuocDangChon);
void VeHopThoaiNhapKho(QuanLyNhaThuoc& app, string& maThuocChon, string& thongBao);
void XuLyKeoThaFile(const QuanLyNhaThuoc& app, int trang);
bool DangMoNhapKho();
void MoSuaGia(QuanLyNhaThuoc& app, const string& ma);
