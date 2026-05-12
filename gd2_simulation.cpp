#include <iostream>
#include <vector>
#include <numeric>
#include <algorithm>
#include <random>
#include <iomanip>
#include <cstdlib>

using namespace std;

// Hàm kiểm tra lá bài có phải là lá Tây/10 không (0 điểm theo Modulo 10)
bool isTay(int card) {
    int val = (card % 13) + 1;
    return val >= 10; // Các lá 10, J, Q, K
}

// Hàm tính điểm 2 lá đầu
int tinhDiem2La(int c1, int c2) {
    int v1 = (c1 % 13) + 1; v1 = (v1 >= 10) ? 0 : v1;
    int v2 = (c2 % 13) + 1; v2 = (v2 >= 10) ? 0 : v2;
    return (v1 + v2) % 10;
}

int main() {
    // Sửa lỗi hiển thị tiếng Việt trên Terminal Windows
    system("chcp 65001 > nul"); 
    
    const int SO_VAN = 1000;
    
    // Biến thống kê cho 4 Trường hợp (Kịch bản)
    int countTH[4] = {0, 0, 0, 0};
    int winTH[4] = {0, 0, 0, 0};
    long long pnlTH[4] = {0, 0, 0, 0};
    long long tongLoiNhuan = 0;

    vector<int> deck(52); iota(deck.begin(), deck.end(), 0);
    random_device rd; mt19937 rng(rd());
    uniform_real_distribution<double> dist(0.0, 1.0);

    cout << "===============================================================\n";
    cout << "   MO PHONG MONTE CARLO - GIAI DOAN 2: SONG CHO DEN (TANG 3)\n";
    cout << "   Nhan vat: Ke Khon Ngoan (The Clever) - 50,000 Van Bai\n";
    cout << "===============================================================\n\n";

    for (int i = 0; i < SO_VAN; ++i) {
        shuffle(deck.begin(), deck.end(), rng);
        int p1 = deck[0], p2 = deck[1]; // Bài người chơi
        int d1 = deck[2], d2 = deck[3]; // Bài nhà cái
        
        int pScore = tinhDiem2La(p1, p2);
        int dScore = tinhDiem2La(d1, d2);
        
        double roll = dist(rng); // Biến ngẫu nhiên để mô phỏng tỉ lệ thắng của Game

        // TH1: Thiên Thời (Có 2 lá Tây) -> Ưu tiên cao nhất
        if (isTay(p1) && isTay(p2)) {
            countTH[0]++;
            // Mua Bùa Bình An (-5M) + Call (10M). Tỉ lệ thắng: 44.7%
            if (roll < 0.447) {
                winTH[0]++;
                pnlTH[0] += 35000000; // Thắng: +40M (Thưởng) - 5M (Bùa)
            } else {
                pnlTH[0] -= 15000000; // Thua: -10M (Cược) - 5M (Bùa)
            }
        }
        // TH3: Cửa Tử (Địch >= 6 điểm) -> Gặp là chạy
        else if (dScore >= 6) {
            countTH[2]++; // Lưu ý index 2 là TH3
            // Lập tức Fold -> Mất nửa cược
            pnlTH[2] -= 5000000; // Lỗ 5M
        }
        // TH2: Địa Lợi (Mình >= 8, Địch <= 2) -> Tỉ lệ thắng tự nhiên cao
        else if (pScore >= 8 && dScore <= 2) {
            countTH[1]++; // Lưu ý index 1 là TH2
            // Không mua Item, Call chay. Tỉ lệ thắng: 63.9%
            if (roll < 0.639) {
                winTH[1]++;
                pnlTH[1] += 40000000; // Thắng: +40M
            } else {
                pnlTH[1] -= 10000000; // Thua: -10M
            }
        }
        // TH4: Nhân Hòa (Vùng Xám) -> Dùng Kính X-Ray
        else {
            countTH[3]++;
            // Mua Kính (-2M). Kính cho biết trước kết quả (50% Thắng, 50% Thua)
            if (roll < 0.500) {
                // Kính báo Thắng -> Lập tức Call
                winTH[3]++;
                pnlTH[3] += 38000000; // Thắng: +40M (Thưởng) - 2M (Kính)
            } else {
                // Kính báo Thua -> Lập tức Fold
                pnlTH[3] -= 7000000;  // Thua: -5M (Nửa cược) - 2M (Kính)
            }
        }
    }

    // --- IN KẾT QUẢ SO SÁNH VỚI LÝ THUYẾT ---
    string tenTH[4] = {
        "TH1: Mua Bua Binh An", 
        "TH2: Call chay, ko Item", 
        "TH3: Auto Fold", 
        "TH4: Mua Kinh X-Ray"
    };
    
    // Sắp xếp lại thứ tự in cho giống trên Slide (1 -> 2 -> 3 -> 4)
    int printOrder[4] = {0, 1, 2, 3}; 

    cout << fixed << setprecision(2);
    for(int j = 0; j < 4; j++) {
        int i = printOrder[j];
        double trongSoThucTe = (double)countTH[i] / SO_VAN * 100;
        double evThucTe = (double)pnlTH[i] / countTH[i];
        tongLoiNhuan += pnlTH[i];

        cout << tenTH[i] << "\n";
        cout << " - So van xuat hien : " << countTH[i] << " van (Chieng ~" << trongSoThucTe << "%)\n";
        cout << " - EV thuc te / Van : " << evThucTe << " VND\n";
        cout << " - Tong loi nhuan   : " << pnlTH[i] << " VND\n";
        cout << "---------------------------------------------------------------\n";
    }

    double evTongThucTe = (double)tongLoiNhuan / SO_VAN;
    cout << "=> TONG KET CHUNG (SAU CAC VAN TANG 3):\n";
    cout << " - Tong Tien Kiem Duoc: " << tongLoiNhuan << " VND\n";
    cout << " - EV TONG (Thuc te) : " << evTongThucTe << " VND / Van\n";
    cout << "===============================================================\n";

    return 0;
}