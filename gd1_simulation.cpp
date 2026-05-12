#include <iostream>
#include <vector>
#include <numeric>
#include <algorithm>
#include <random>
#include <iomanip>
#include <cstdlib>

using namespace std;

int tinhDiem(int c1, int c2, int c3) {
    int r1 = (c1 % 13) + 1; int r2 = (c2 % 13) + 1; int r3 = (c3 % 13) + 1;
    if (r1 >= 11 && r2 >= 11 && r3 >= 11) return 99; 
    return ((r1 >= 10 ? 0 : r1) + (r2 >= 10 ? 0 : r2) + (r3 >= 10 ? 0 : r3)) % 10;
}

double tinhPWinKhonNgoan(int p1, int p2, int d1, int d2) {
    int rem[48]; int idx = 0;
    for (int i = 0; i < 52; ++i) {
        if (i != p1 && i != p2 && i != d1 && i != d2) rem[idx++] = i;
    }
    int wins = 0;
    for (int i = 0; i < 48; ++i) {
        for (int j = 0; j < 48; ++j) {
            if (i == j) continue;
            if (tinhDiem(p1, p2, rem[i]) > tinhDiem(d1, d2, rem[j])) wins++;
        }
    }
    return (double)wins / 2256.0;
}

int main() {
    system("chcp 65001 > nul"); 
    const int SO_VAN = 1000;
    
    const int PHI_FOLD = 100000; 
    const int CUOC = 1000000;

    int callCount[4] = {0, 0, 0, 0}; int winCount[4] = {0, 0, 0, 0};
    int foldCount[4] = {0, 0, 0, 0}; long long tongLoiNhuan[4] = {0, 0, 0, 0};

    vector<int> deck(52); iota(deck.begin(), deck.end(), 0);
    random_device rd; mt19937 rng(rd());

    for (int i = 0; i < SO_VAN; ++i) {
        shuffle(deck.begin(), deck.end(), rng);
        int p1 = deck[0], p2 = deck[1], d1 = deck[2], d2 = deck[3], p3 = deck[4], d3 = deck[5]; 
        int pTamTinh = (((p1 % 13) + 1 >= 10 ? 0 : (p1 % 13) + 1) + ((p2 % 13) + 1 >= 10 ? 0 : (p2 % 13) + 1)) % 10;
        bool isWin = (tinhDiem(p1, p2, p3) > tinhDiem(d1, d2, d3));

        // 1. Ngay Tho
        callCount[0]++;
        if (isWin) { winCount[0]++; tongLoiNhuan[0] += CUOC; } else { tongLoiNhuan[0] -= CUOC; }

        // 2. Can Trong
        if (pTamTinh >= 5) {
            callCount[1]++;
            if (isWin) { winCount[1]++; tongLoiNhuan[1] += CUOC; } else { tongLoiNhuan[1] -= CUOC; }
        } else { foldCount[1]++; tongLoiNhuan[1] -= PHI_FOLD; }

        // 3. Lieu Linh
        if (pTamTinh >= 2) {
            callCount[2]++;
            if (isWin) { winCount[2]++; tongLoiNhuan[2] += CUOC; } else { tongLoiNhuan[2] -= CUOC; }
        } else { foldCount[2]++; tongLoiNhuan[2] -= PHI_FOLD; }

        // 4. Khon Ngoan (THUAT TOAN TOI UU: P_win >= 45%)
        double pWin_predict = tinhPWinKhonNgoan(p1, p2, d1, d2);
        if (pWin_predict >= 0.45) { // Nguong moi cho Fold 100k
            callCount[3]++;
            if (isWin) { winCount[3]++; tongLoiNhuan[3] += CUOC; } else { tongLoiNhuan[3] -= CUOC; }
        } else {
            foldCount[3]++; tongLoiNhuan[3] -= PHI_FOLD;
        }
    }

    string names[4] = {"1. KE NGAY THO (Call 100%)", "2. KE CAN TRONG (Call >= 5)", "3. KE LIEU LINH (Call >= 2)", "4. KhonNgoan (P_win >= 45%)"};
    cout << fixed << setprecision(2);
    for(int i = 0; i < 4; i++) {
        double winRateCall = (callCount[i] > 0) ? ((double)winCount[i] / callCount[i] * 100) : 0;
        double evPerGame = (double)tongLoiNhuan[i] / SO_VAN;
        cout << names[i] << "\n - So van Call: " << callCount[i] << " | So van Fold: " << foldCount[i] << "\n - Ty le Thang khi Call: " << winRateCall << "%\n - EV (Gia tri ky vong / Van): " << evPerGame << " VND\n - Tong loi nhuan sau cac van: " << tongLoiNhuan[i] << " VND\n---------------------------------------------------------\n";
    }
    return 0;
}