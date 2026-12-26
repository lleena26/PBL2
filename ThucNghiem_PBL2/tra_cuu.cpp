// Chạy từ thư mục dự án:
// clang++ -std=c++17 -O2 -Isrc -Ictdl ThucNghiem_PBL2/tra_cuu.cpp src/Thuoc.cpp src/LoThuoc.cpp src/NgayThang.cpp ctdl/CTDL_{HashTable,BST,BST_FEFO}.cpp -o /tmp/tra_cuu && /tmp/tra_cuu
#include "CTDL_HashTable.h"
#include <chrono>
#include <cstdio>
#include <cstdlib>
using namespace std;
using Clock = chrono::steady_clock;
int main(){
    constexpr int Q=2000;
    printf("n,round,linear_ms,hash_ms\n");
    for(int n : {100,1000,10000}){
        HashTableThuoc table;
        string *codes=new string[n], query[Q];
        for(int i=0;i<n;++i){
            codes[i]="TH"+to_string(10000+i);
            table.insert(Thuoc(codes[i],"A","B","Hop","Vien",10,1000));
        }
        unsigned seed=42;
        for(auto& s:query){
            seed=1664525u*seed+1013904223u;
            s=codes[seed%n];
            auto *t=table.search(s);
            if(!t || t->getMaThuoc()!=s) abort();
        }
        for(int round=0;round<=7;++round){
            double ms[2];
            for(int j=0;j<2;++j){
                int method=(j+round)%2, hits=0;
                auto start=Clock::now();
                if(method==0){
                    for(auto& s:query)
                        for(int i=0;i<n;++i)
                            if(codes[i]==s){ ++hits; break; }
                }else{
                    for(auto& s:query) hits+=(table.search(s)!=nullptr);
                }
                ms[method]=chrono::duration<double,milli>(Clock::now()-start).count();
                if(hits!=Q) abort();
            }
            if(round) printf("%d,%d,%.6f,%.6f\n",n,round,ms[0],ms[1]);
        }
        delete[] codes;
    }
}
