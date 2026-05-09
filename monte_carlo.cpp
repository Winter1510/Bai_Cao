#include <iostream>
#include <vector>
#include <numeric>
#include <algorithm>
#include <random>
#include <iomanip>

using namespace std;

// Hàm tính điểm 3 lá bài (xử lý luật 3 Tây)
int tinhDiem3La(const vector<int>& hand) {
    bool isKillHand = true;
    int tongDiem = 0;
    
    for (int card : hand) {
        int rank = (card % 13) + 1; // 1 (Át) đến 13 (K)
        if (rank < 11) isKillHand = false; // Phải là J(11), Q(12), K(13)
        
        int diem = (rank >= 10) ? 0 : rank;
        tongDiem += diem;
    }
    
    if (isKillHand) return 99; // 3 Tây Auto Win
    return tongDiem % 10;
}

int main() {
    cout << "==================================================\n";
    cout << "   MO PHONG MONTE CARLO - XAC SUAT BAI CAO\n";
    cout << "==================================================\n";
    cout << "1,000,000 vong lap...\n\n";

    const int SO_VAN_MOP_HONG = 1000000;
    int countCall = 0;
    int countWin = 0;

    vector<int> deck(52);
    iota(deck.begin(), deck.end(), 0); // Tạo bộ bài từ 0 đến 51

    random_device rd;
    mt19937 rng(rd());

    for (int i = 0; i < SO_VAN_MOP_HONG; ++i) {
        shuffle(deck.begin(), deck.end(), rng);

        // Lấy 2 lá đầu của người chơi
        int r1 = (deck[0] % 13) + 1;
        int r2 = (deck[1] % 13) + 1;
        int d1 = (r1 >= 10) ? 0 : r1;
        int d2 = (r2 >= 10) ? 0 : r2;
        int diemTamTinh = (d1 + d2) % 10;

        // Chỉ xét những ván có điểm tạm tính >= 5 (Quyết định CALL)
        if (diemTamTinh >= 5) {
            countCall++;
            
            // Lấy lá thứ 3 cho Người chơi
            vector<int> pHand = {deck[0], deck[1], deck[2]};
            // Lấy 3 lá cho Nhà cái
            vector<int> dHand = {deck[3], deck[4], deck[5]};

            int pScore = tinhDiem3La(pHand);
            int dScore = tinhDiem3La(dHand);

            // Hòa thì Nhà cái thắng, nên Người chơi phải lớn hơn
            if (pScore > dScore) {
                countWin++;
            }
        }
    }

    // Tính toán kết quả
    double tiLeThang = (double)countWin / countCall;
    double tiLeThua = 1.0 - tiLeThang;
    double EV = (tiLeThang * 1000000) - (tiLeThua * 1000000);

    // In kết quả ra Terminal
    cout << "Tong so van Call (Diem >= 5): " << countCall << " van\n";
    cout << "Tong so van Thang:           " << countWin << " van\n";
    cout << "--------------------------------------------------\n";
    cout << fixed << setprecision(2);
    cout << "=> TI LE THANG KHI CALL:     " << (tiLeThang * 100) << "%\n";
    cout << "=> TI LE THUA KHI CALL:      " << (tiLeThua * 100) << "%\n\n";
    
    cout << fixed << setprecision(0);
    cout << "GIA TRI KY VONG (EV) MOI VAN (Cuoc 1,000,000 VND):\n";
    cout << "EV = (" << (tiLeThang * 100) << "% * 1,000,000) - (" 
         << (tiLeThua * 100) << "% * 1,000,000)\n";
    cout << "EV = +" << EV << " VND\n";
    cout << "==================================================\n";

    return 0;
}