#include <iostream>
#include <vector>
#include <string>
#include <algorithm>
#include <random>
#include <chrono>

using namespace std;

// CLASS LÁ BÀI

class LaBai {
private:
    int so;      // Từ 1 (Át) đến 13 (K)
    int chat;    // 0: Bích, 1: Chuồn, 2: Rô, 3: Cơ
    bool isFaceUp; // Trạng thái úp/ngửa (Dùng cho Kính X-Ray sau này)

public:
    LaBai(int s, int c) : so(s), chat(c), isFaceUp(false) {}

    // Lấy điểm theo luật Bài Cào (J, Q, K = 10)
    int getDiem() {
        if (so >= 10) return 10;
        return so;
    }

    // Lấy nguyên gốc số để check vụ "3 Tây" (J, Q, K)
    int getSoGoc() { return so; }

    void latBai() { isFaceUp = true; }
    void upBai() { isFaceUp = false; }
    bool dangNgua() { return isFaceUp; }

    string docTenBai() {
        string tenSo[] = {"", "A", "2", "3", "4", "5", "6", "7", "8", "9", "10", "J", "Q", "K"};
        string tenChat[] = {"Bich", "Chuon", "Ro", "Co"};
        return tenSo[so] + " " + tenChat[chat];
    }
};

// CLASS BỘ BÀI
class BoBai {
private:
    vector<LaBai> danhSach;

public:
    // Khởi tạo tự động 52 lá
    BoBai() {
        taoBoBaiMoi();
    }

    void taoBoBaiMoi() {
        danhSach.clear();
        for (int c = 0; c < 4; c++) {
            for (int s = 1; s <= 13; s++) {
                danhSach.push_back(LaBai(s, c));
            }
        }
    }

    // Hàm Xào Bài (Trộn ngẫu nhiên)
    void xaoBai() {
        unsigned seed = chrono::system_clock::now().time_since_epoch().count();
        shuffle(danhSach.begin(), danhSach.end(), default_random_engine(seed));
    }

    // Rút 1 lá trên cùng ra khỏi bộ bài
    LaBai chiaMotLa() {
        LaBai laTrenCung = danhSach.back();
        danhSach.pop_back(); // Xóa lá đó khỏi bộ
        return laTrenCung;
    }
    
    int soLaConLai() { return danhSach.size(); }
};
