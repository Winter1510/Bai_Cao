#include <SFML/Graphics.hpp>
#include <iostream>
#include <vector>
#include <string>
#include <algorithm>
#include <random>
#include <chrono>
#include <cmath>

using namespace std;

// CLASS  LÁ BÀI
class LaBai {
private:
    int so;        // Từ 1 (Át) đến 13 (K)
    int chat;      // 0: Bích, 1: Chuồn, 2: Rô, 3: Cơ
    bool isFaceUp; // Trạng thái úp/ngửa

public:
    LaBai(int s = 0, int c = 0) : so(s), chat(c), isFaceUp(false) {}
    // Lấy điểm theo luật Bài Cào (J, Q, K = 10)
    int getDiem() {
        if (so >= 10) return 10;
        return so;
    }

    // Lấy số gốc để check "3 Tây" (J=11, Q=12, K=13)
    int getSoGoc() { return so; }

    void latBai() { isFaceUp = true; }
    void upBai() { isFaceUp = false; }
    bool dangNgua() { return isFaceUp; }

    string docTenBai() {
        string tenSo[] = {"", "A", "2", "3", "4", "5", "6", "7", "8", "9", "10", "J", "Q", "K"};
        string tenChat[] = {"Bich", "Chuon", "Ro", "Co"};
        return tenSo[so] + " " + tenChat[chat];
    }

    string getFileName() {
        if (!isFaceUp) return "images/back_dark.png";
        string tenChat[] = {"spades", "clubs", "diamonds", "hearts"};
        string tenSo;
        if (so == 1) tenSo = "A";
        else if (so == 11) tenSo = "J";
        else if (so == 12) tenSo = "Q";
        else if (so == 13) tenSo = "K";
        else tenSo = to_string(so);
        return "images/" + tenChat[chat] + "_" + tenSo + ".png";
    }
};


class BoBai {
private:
    vector<LaBai> danhSach;

public:
    BoBai() { taoBoBaiMoi(); }

    void taoBoBaiMoi() {
        danhSach.clear();
        for (int c = 0; c < 4; c++) {
            for (int s = 1; s <= 13; s++) {
                danhSach.push_back(LaBai(s, c));
            }
        }
    }

    void xaoBai() {
        unsigned seed = chrono::system_clock::now().time_since_epoch().count();
        shuffle(danhSach.begin(), danhSach.end(), default_random_engine(seed));
    }

    LaBai chiaMotLa() {
        if (danhSach.empty()) return LaBai(0, 0);
        LaBai laTrenCung = danhSach.back();
        danhSach.pop_back();
        return laTrenCung;
    }

    int soLaConLai() { return danhSach.size(); }
};

struct Tang {
    string ten;
    long long cuocMin, cuocMax;
    int songuoichoi;
    float thuongThang;
    int diemTru;
};

struct Inventory {
    int xray = 0;
    int buaBinhAn = 0;
    bool daTraoBai = false;
};

enum Phase { 
    INTRO,
    MENU, 
    CHON_TANG,
    CHON_CUOC, 
    CHIA_BAI, 
    DOI_QUYET_DINH,
    CHON_RAISE,
    CHON_BOT_XRAY,
    KET_QUA,
    GAME_OVER
};


// Kiểm tra "3 Tây" (cả 3 lá đều là J, Q, K)
bool isKillHand(vector<LaBai>& bai) {
    if (bai[0].getSoGoc() >= 11 && bai[1].getSoGoc() >= 11 && bai[2].getSoGoc() >= 11) {
        return true;
    }
    return false;
}

// Tính điểm người chơi
int tinhDiem(vector<LaBai>& bai, bool isTruDiem, int diemTru) {
    if (isKillHand(bai)) return 99;  // "3 Tây" = 99 (điểm đặc biệt)
    int diem = 0;
    for (auto& b : bai) diem += b.getDiem();
    diem %= 10;
    if (isTruDiem && diemTru > 0) {
        diem = (diem - diemTru < 0) ? 0 : diem - diemTru;
    }
    return diem;
}
// MAIN
int main() {
    sf::RenderWindow window(sf::VideoMode({1600, 900}), "CASINO - Vi vo con cua ban");
    window.setFramerateLimit(60);
    sf::Font font;
    if (!font.openFromFile("arial.ttf")) {
        cerr << "Khong tim thay font arial.ttf!\n";
        return -1;
    }

    // list cac tang
    Tang t1 = {"Song Bim Sua", 100000, 1000000, 2, 1.0f, 0};
    Tang t2 = {"Song Sinh Tu", 5000000, 50000000, 4, 3.0f, 0};  // 4 người = 1vs3 bot
    Tang t3 = {"Song Cho Den", 500000, 10000000, 2, 4.0f, 3};   // Trừ 3 điểm
    vector<Tang> cacTang = {t1, t2, t3};
    
    Tang currentTang = t1;
    int currentTangIdx = 0;

    // phase game
    Phase currentPhase = INTRO;
    Inventory inv;
    long long von = 5000000;
    long long tienCuocHienTai = 0;
    long long tienRaiseThem = 0;
    bool buaActive = false;
    bool daBuaQuyetDinh = false;  // Bùa chỉ áp dụng cho lá thứ 3
    string thongBao = "";
    int frameCounter = 0;
    bool daBaoGameOver = false;
    bool daCoPhanHoi = false;  // Cờ để xử lý Fold
    int botXrayChoice = -1;    // Chọn bot nào X-Ray (-1 = chưa chọn)

    // struct bộ bài và lá bài
    BoBai boBai;
    vector<LaBai> baiNguoiChoi, baiNhaCai;
    vector<int> diemCacBot;  // Điểm của các bot (Tầng 2)
    vector<vector<LaBai>> baiBotList;  // Bài của các bot (để X-Ray)
    
    vector<sf::Texture> texNguoiChoi(3), texNhaCai(3);
    vector<sf::Sprite> sprNguoiChoi, sprNhaCai;
    
    // Texture & Sprite cho bot (Tầng 2)
    vector<vector<sf::Texture>> texBot(3, vector<sf::Texture>(3));
    vector<vector<sf::Sprite>> sprBot(3);  // sprBot[bot_id][la_id]

    // nền
    sf::Texture texBackgroundSanh, texBackgroundVanBai;
    texBackgroundSanh.loadFromFile("images/background_sanh.png");
    texBackgroundVanBai.loadFromFile("images/background_van_bai.png");
    sf::Sprite sprBackground(texBackgroundSanh);  // Khởi tạo với texture mặc định
    sprBackground.setPosition({0.f, 0.f});

    // vào ván in game
    while (window.isOpen()) {
        while (const std::optional event = window.pollEvent()) {
            if (event->is<sf::Event::Closed>()) window.close();

            if (const auto* keyPressed = event->getIf<sf::Event::KeyPressed>()) {
                sf::Keyboard::Key code = keyPressed->code;

                // intro
                if (currentPhase == INTRO) {
                    if (code == sf::Keyboard::Key::Space) {
                        currentPhase = MENU;
                    }
                }

                // menu
                else if (currentPhase == MENU) {
                    if (code == sf::Keyboard::Key::Space) {
                        currentPhase = CHON_TANG;
                    }
                }

                // chọn tầng + check tiền
                else if (currentPhase == CHON_TANG) {
                    if (code == sf::Keyboard::Key::Left || code == sf::Keyboard::Key::Up) {
                        currentTangIdx = (currentTangIdx - 1 + cacTang.size()) % cacTang.size();
                    }
                    if (code == sf::Keyboard::Key::Right || code == sf::Keyboard::Key::Down) {
                        currentTangIdx = (currentTangIdx + 1) % cacTang.size();
                    }
                    if (code == sf::Keyboard::Key::Space) {
                        currentTang = cacTang[currentTangIdx];
                        
                        // Kiểm tra tiền có đủ tối thiểu không
                        if (von < currentTang.cuocMin) {
                            thongBao = "KHONG DU TIEN! Tien: " + to_string(von) + " < Toi thieu: " + to_string(currentTang.cuocMin);
                            // Quay về CHON_TANG để chọn lại
                        } else {
                            currentPhase = CHON_CUOC;
                            tienCuocHienTai = currentTang.cuocMin;
                            daCoPhanHoi = false;
                        }
                    }
                }

                // chọn mức cược
                else if (currentPhase == CHON_CUOC) {
                    if (code == sf::Keyboard::Key::Up) {
                        if (tienCuocHienTai + 100000 <= von && tienCuocHienTai + 100000 <= currentTang.cuocMax)
                            tienCuocHienTai += 100000;
                    }
                    if (code == sf::Keyboard::Key::Down) {
                        if (tienCuocHienTai - 100000 >= currentTang.cuocMin)
                            tienCuocHienTai -= 100000;
                    }
                    if (code == sf::Keyboard::Key::Space) {
                        // chia bài & vào trận
                        baiNguoiChoi.clear();
                        baiNhaCai.clear();
                        diemCacBot.clear();
                        baiBotList.clear();
                        sprNguoiChoi.clear();
                        sprNhaCai.clear();
                        // Reset sprBot toàn bộ
                        for (auto& v : sprBot) v.clear();
                        sprBot.clear();
                        sprBot.resize(3);  // 3 bot tối đa

                        boBai.taoBoBaiMoi();
                        boBai.xaoBai();

                        // Chia 3 lá cho người chơi và nhà cái
                        for (int i = 0; i < 3; i++) {
                            baiNguoiChoi.push_back(boBai.chiaMotLa());
                            baiNhaCai.push_back(boBai.chiaMotLa());
                            
                            // Lật 2 lá đầu, úp lá thứ 3
                            if (i < 2) {
                                baiNguoiChoi[i].latBai();
                                baiNhaCai[i].latBai();
                            }
                        }

                        // Chia bài cho các bot (nếu Tầng 2)
                        if (currentTang.songuoichoi > 2) {
                            for (int b = 0; b < currentTang.songuoichoi - 1; b++) {  // soNguoiChoi - 1 = 3 bot
                                vector<LaBai> baiBotTam;
                                for (int i = 0; i < 3; i++) {
                                    LaBai laBotTam = boBai.chiaMotLa();
                                    // Lật 2 lá đầu, úp lá thứ 3
                                    if (i < 2) {
                                        laBotTam.latBai();
                                    }
                                    baiBotTam.push_back(laBotTam);
                                }
                                int diemBot = tinhDiem(baiBotTam, false, 0);
                                diemCacBot.push_back(diemBot);
                                baiBotList.push_back(baiBotTam);  // Lưu bài bot để X-Ray
                            }
                        }

                        // Tạo sprite cho người chơi
                        for (int i = 0; i < 3; i++) {
                            texNguoiChoi[i].loadFromFile(baiNguoiChoi[i].getFileName());
                            sf::Sprite sP(texNguoiChoi[i]);
                            sP.setScale({0.50f, 0.50f});
                            sP.setPosition({520.f + (i * 180.f), 560.f});  // Giữa màn hình, phía dưới (giảm Y để tránh thừa phần)
                            sprNguoiChoi.push_back(sP);

                            texNhaCai[i].loadFromFile(baiNhaCai[i].getFileName());
                            sf::Sprite sD(texNhaCai[i]);
                            sD.setScale({0.50f, 0.50f});
                            sD.setPosition({520.f + (i * 180.f), 50.f});  // Giữa màn hình, phía trên (chỉ Tầng 1, 3)
                            sprNhaCai.push_back(sD);
                        }

                        // Tạo sprite cho bot (nếu Tầng 2)
                        if (currentTang.songuoichoi > 2) {
                            for (int b = 0; b < (int)baiBotList.size(); b++) {
                                sprBot[b].clear();
                                float posX = 80.f + (b * 500.f);  // Bot 1, 2, 3 - giãn cách hơn
                                for (int i = 0; i < 3; i++) {
                                    texBot[b][i].loadFromFile(baiBotList[b][i].getFileName());
                                    sf::Sprite sBot(texBot[b][i]);
                                    sBot.setScale({0.45f, 0.45f});
                                    sBot.setPosition({posX + (i * 130.f), 160.f});
                                    sprBot[b].push_back(sBot);
                                }
                            }
                        }

                        currentPhase = DOI_QUYET_DINH;
                        buaActive = false;
                        daBuaQuyetDinh = false;
                        daCoPhanHoi = false;
                        thongBao = "";
                    }
                    if (code == sf::Keyboard::Key::Escape) {
                        currentPhase = CHON_TANG;
                    }
                }

                // các decision trong trận
                else if (currentPhase == DOI_QUYET_DINH) {
                    if (code == sf::Keyboard::Key::C) {
                        // CALL - Lật lá thứ 3
                        currentPhase = KET_QUA;
                        daCoPhanHoi = false;
                    }
                    else if (code == sf::Keyboard::Key::F) {
                        // FOLD - Thua mất 1 nửa tiền, thắng không được gì
                        von -= (tienCuocHienTai / 2);
                        currentPhase = KET_QUA;
                        daCoPhanHoi = true;  // Cờ để biết đã FOLD
                        thongBao = "DA FOLD! Mat -" + to_string(tienCuocHienTai / 2) + " tien cuoc.\nSPACE de ve Menu.";
                    }
                    else if (code == sf::Keyboard::Key::R) {
                        // RAISE
                        tienRaiseThem = 0;
                        currentPhase = CHON_RAISE;
                    }
                    else if (code == sf::Keyboard::Key::M && von >= tienCuocHienTai + 2000000) {
                        // MUA KÍNH X-RAY - Đảm bảo nếu thua vẫn đủ tiền trả cược
                        von -= 2000000;
                        inv.xray++;
                        thongBao = "DA MUA KINH X-RAY (+1)";
                    }
                    else if (code == sf::Keyboard::Key::B && von >= tienCuocHienTai + 5000000 && !buaActive) {
                        // MUA BÙA BÌNH AN - Đảm bảo nếu thua vẫn đủ tiền trả cược
                        von -= 5000000;
                        buaActive = true;
                        daBuaQuyetDinh = false;  // Chưa áp dụng cho lá 3
                        thongBao = "DA MUA BUA BINH AN! (Tan +30% J,Q,K)";
                    }
                    else if (code == sf::Keyboard::Key::X && inv.xray > 0) {
                        // DÙNG X-RAY
                        if (currentTang.songuoichoi > 2) {
                            // Tầng 2: Chọn bot nào
                            currentPhase = CHON_BOT_XRAY;
                            botXrayChoice = -1;
                            thongBao = "CHON BOT DE X-RAY (1/2/3)";
                        } else {
                            // Tầng 1, 3: Lật bài nhà cái
                            inv.xray--;
                            baiNhaCai[2].latBai();
                            texNhaCai[2].loadFromFile(baiNhaCai[2].getFileName());
                            sprNhaCai[2].setTexture(texNhaCai[2]);
                            thongBao = "DA DUNG X-RAY! Thay bai nha cai: " + baiNhaCai[2].docTenBai();
                        }
                    }
                }

                // chọn bot để nhìn
                else if (currentPhase == CHON_BOT_XRAY) {
                    if (code == sf::Keyboard::Key::Num1) {
                        botXrayChoice = 0;
                    } else if (code == sf::Keyboard::Key::Num2) {
                        botXrayChoice = 1;
                    } else if (code == sf::Keyboard::Key::Num3) {
                        botXrayChoice = 2;
                    }

                    // Nếu chọn bot hợp lệ
                    if (botXrayChoice >= 0 && botXrayChoice < (int)baiBotList.size()) {
                        inv.xray--;
                        if (baiBotList[botXrayChoice].size() > 2) {
                            baiBotList[botXrayChoice][2].latBai();
                            // Update texture trên sprite bot
                            texBot[botXrayChoice][2].loadFromFile(baiBotList[botXrayChoice][2].getFileName());
                            sprBot[botXrayChoice][2].setTexture(texBot[botXrayChoice][2]);
                        }
                        thongBao = "DA DUNG X-RAY! Bot " + to_string(botXrayChoice + 1) + " la 3: " + baiBotList[botXrayChoice][2].docTenBai();
                        currentPhase = DOI_QUYET_DINH;
                        botXrayChoice = -1;
                    }
                }

                // raise
                else if (currentPhase == CHON_RAISE) {
                    if (code == sf::Keyboard::Key::Up) {
                        if (tienCuocHienTai + tienRaiseThem + 100000 <= von && tienCuocHienTai + tienRaiseThem + 100000 <= currentTang.cuocMax)
                            tienRaiseThem += 100000;
                    }
                    if (code == sf::Keyboard::Key::Down) {
                        if (tienRaiseThem >= 100000)
                            tienRaiseThem -= 100000;
                    }
                    if (code == sf::Keyboard::Key::Enter) {
                        tienCuocHienTai += tienRaiseThem;
                        currentPhase = KET_QUA;
                        daCoPhanHoi = false;
                    }
                    if (code == sf::Keyboard::Key::Escape) {
                        currentPhase = DOI_QUYET_DINH;
                    }
                }

                //end round
                else if (currentPhase == KET_QUA) {
                    if (code == sf::Keyboard::Key::Space) {
                        // Kiểm tra điều kiện thắng/thua
                        if (von >= 200000000) {
                            currentPhase = GAME_OVER;
                            daBaoGameOver = false;
                        } else if (von <= 0) {
                            currentPhase = GAME_OVER;
                            daBaoGameOver = false;
                        } else {
                            currentPhase = MENU;
                        }
                    }
                }

                // game over
                else if (currentPhase == GAME_OVER) {
                    if (code == sf::Keyboard::Key::Space) {
                        // Restart game
                        von = 5000000;
                        inv = Inventory();
                        currentPhase = INTRO;
                        daBaoGameOver = false;
                    }
                }
            }
        }

        // logic game (bonus)
        // Logic tính kết quả khi bật bài thứ 3 (và không phải FOLD)
        if (currentPhase == KET_QUA && !baiNguoiChoi[2].dangNgua() && !daCoPhanHoi) {
            // Lật bài thứ 3 nếu chưa lật
            baiNguoiChoi[2].latBai();
            
            // Update texture trên sprite
            texNguoiChoi[2].loadFromFile(baiNguoiChoi[2].getFileName());
            sprNguoiChoi[2].setTexture(texNguoiChoi[2]);

            // Tầng 1, 3: Lật bài nhà cái
            if (currentTang.songuoichoi == 2) {
                baiNhaCai[2].latBai();
                texNhaCai[2].loadFromFile(baiNhaCai[2].getFileName());
                sprNhaCai[2].setTexture(texNhaCai[2]);
            }
            // Tầng 2: Lật lá thứ 3 của tất cả bot
            else {
                for (int b = 0; b < (int)baiBotList.size(); b++) {
                    if (baiBotList[b].size() > 2) {
                        baiBotList[b][2].latBai();
                        texBot[b][2].loadFromFile(baiBotList[b][2].getFileName());
                        sprBot[b][2].setTexture(texBot[b][2]);
                    }
                }
            }

            // Nếu mua bùa, tăng tỷ lệ bốc J,Q,K cho lá thứ 3
            if (buaActive && !daBuaQuyetDinh) {
                daBuaQuyetDinh = true;
            if (buaActive && rand() % 100 < 30) {
                    // Thay lá người chơi thành J, Q, hoặc K
                    baiNguoiChoi[2] = LaBai(11 + rand() % 3, rand() % 4);
                    texNguoiChoi[2].loadFromFile(baiNguoiChoi[2].getFileName());
                    sprNguoiChoi[2].setTexture(texNguoiChoi[2]);
                }
            }

            // Tính điểm
            bool isT3 = (currentTang.ten == "Song Cho Den");
            int diemNguoiChoi = tinhDiem(baiNguoiChoi, isT3, isT3 ? currentTang.diemTru : 0);
            int diemNhaCai = tinhDiem(baiNhaCai, false, 0);

            // Xử lý Tầng 2 - "Nhất ăn tất"
            if (currentTang.songuoichoi > 2) {
                // Tính lại điểm bot sau khi lật
                diemCacBot.clear();
                for (int b = 0; b < (int)baiBotList.size(); b++) {
                    int diemBot = tinhDiem(baiBotList[b], false, 0);
                    diemCacBot.push_back(diemBot);
                }
                
                // Kiểm tra nếu người chơi thắng tất cả
                bool thangTatCa = true;
                for (int d : diemCacBot) {
                    if (diemNguoiChoi <= d) {
                        thangTatCa = false;
                        break;
                    }
                }
                if (thangTatCa) {
                    long long phuongThuong = (long long)(tienCuocHienTai * currentTang.thuongThang);
                    von += phuongThuong;
                    thongBao = "THANG TAT CA CHA BOT! +" + to_string(phuongThuong) + "\nDiem Ban: " + to_string(diemNguoiChoi);
                    for (int i = 0; i < (int)diemCacBot.size(); i++) {
                        thongBao += " | Bot " + to_string(i + 1) + ": " + to_string(diemCacBot[i]);
                    }
                    thongBao += "\nSPACE de ve Menu.";
                } else {
                    von -= tienCuocHienTai;
                    thongBao = "THUA! -" + to_string(tienCuocHienTai) + "\nDiem Ban: " + to_string(diemNguoiChoi);
                    for (int i = 0; i < (int)diemCacBot.size(); i++) {
                        thongBao += " | Bot " + to_string(i + 1) + ": " + to_string(diemCacBot[i]);
                    }
                    thongBao += "\nSPACE de ve Menu.";
                }
            } else {
                // Tầng 1 & 3: 1vs1
                if (diemNguoiChoi > diemNhaCai) {
                    long long phuongThuong = (long long)(tienCuocHienTai * currentTang.thuongThang);
                    von += phuongThuong;
                    thongBao = "THANG! +" + to_string(phuongThuong) + " | Ban " + to_string(diemNguoiChoi) + " - Dich " + to_string(diemNhaCai) + "\nSPACE de ve Menu.";
                } else {
                    von -= tienCuocHienTai;
                    thongBao = "THUA! -" + to_string(tienCuocHienTai) + " | Ban " + to_string(diemNguoiChoi) + " - Dich " + to_string(diemNhaCai) + "\nSPACE de ve Menu.";
                }
            }
        }

        // đổi nền
        if (currentPhase == CHON_CUOC || currentPhase == CHON_TANG || currentPhase == MENU || currentPhase == INTRO) {
            sprBackground.setTexture(texBackgroundSanh);
            sprBackground.setScale({1600.f / texBackgroundSanh.getSize().x, 900.f / texBackgroundSanh.getSize().y});
        } else {
            sprBackground.setTexture(texBackgroundVanBai);
            sprBackground.setScale({1600.f / texBackgroundVanBai.getSize().x, 900.f / texBackgroundVanBai.getSize().y});
        }

        // build giao diện
        window.clear(sf::Color(20, 80, 20));
        
        // Vẽ background
        window.draw(sprBackground);

        // Status bar
        string status = "TAI KHOAN: " + to_string(von) + " VND";
        if (von >= 200000000) status += " [THANG!!!]";
        if (von <= 0) status += " [THUA!]";
        status += " | X-Ray: " + to_string(inv.xray) + " | Bua: " + (buaActive ? "Co" : "Khong");
        
        sf::Text txtStatus(font, status);
        txtStatus.setCharacterSize(20);
        txtStatus.setFillColor(sf::Color::Yellow);
        txtStatus.setPosition({20.f, 20.f});
        
        // Vẽ nền cho status
        sf::RectangleShape bgStatus({550.f, 30.f});
        bgStatus.setPosition({15.f, 15.f});
        bgStatus.setFillColor(sf::Color(0, 0, 0, 150));  // Semi-transparent đen
        window.draw(bgStatus);
        window.draw(txtStatus);

        // Tầng hiện tại
        if (currentPhase != INTRO) {
            sf::Text txtTang(font, "TANG: " + currentTang.ten + " | Cuoc: " + to_string(currentTang.cuocMin) + " - " + to_string(currentTang.cuocMax));
            txtTang.setCharacterSize(18);
            txtTang.setFillColor(sf::Color::Cyan);
            txtTang.setPosition({20.f, 50.f});
            
            // Vẽ nền cho tang info
            sf::RectangleShape bgTang({500.f, 28.f});
            bgTang.setPosition({15.f, 45.f});
            bgTang.setFillColor(sf::Color(0, 0, 0, 150));
            window.draw(bgTang);
            window.draw(txtTang);
        }

        if (currentPhase == INTRO) {
            thongBao = "===== CASINO - VI VO CON CUA BAN =====\n"
                      "Cau chuyen: Ban la coder luong 8 trieu/thang.\n"
                      "Vo vua sinh con, chi phi lon. 8 trieu khong du!\n"
                      "Ban vao casino voi 5 trieu, muc tieu 200 trieu de lo gia dinh.\n\n"
                      "LUAT CHOI: \n"
                      "- 3 la bai, tong diem chia du cho 10\n"
                      "- Thua de mat 1/2 tien cuoc, Thang de duoc thuong\n"
                      "- 'Ba Tay' (J,Q,K tren 3 la) = diem cao nhat\n\n"
                      "Nhan SPACE de bat dau!";
        }
        else if (currentPhase == MENU) {
            thongBao = "===== MENU CHINH =====\n"
                      "Tien hien tai: " + to_string(von) + " VND\n"
                      "Muc tieu: 200.000.000 VND\n\n"
                      "Nhan SPACE de chon TANG!";
        }
        else if (currentPhase == CHON_TANG) {
            thongBao = "===== CHON TANG =====\n";
            for (int i = 0; i < cacTang.size(); i++) {
                if (i == currentTangIdx) thongBao += "> ";
                else thongBao += "  ";
                thongBao += cacTang[i].ten + " (Cuoc: " + to_string(cacTang[i].cuocMin) + " - " + to_string(cacTang[i].cuocMax) + ")";
                if (von < cacTang[i].cuocMin) thongBao += " [KHONG DU TIEN]";
                thongBao += "\n";
            }
            thongBao += "\nMui tien traI/Phai de chon | SPACE de vao";
        }
        else if (currentPhase == CHON_CUOC) {
            thongBao = "===== CHON TIEN CUOC =====\n"
                      "Tong tien cuoc hien tai: " + to_string(tienCuocHienTai) + " VND\n"
                      "(Toi thieu: " + to_string(currentTang.cuocMin) + " - Toi da: " + to_string(currentTang.cuocMax) + ")\n\n"
                      "Mui ten len/xuong de chinh tien cuoc (+/- 100k)\n"
                      "SPACE de DEAL | ESC de quay lai";
        }
        else if (currentPhase == DOI_QUYET_DINH) {
            thongBao = "===== TRONG TRAN (DA LAT 2 LA) =====\n"
                      "Tien cuoc: " + to_string(tienCuocHienTai) + " VND\n\n"
                      "QUYET DINH:\n"
                      "C - CALL (Tat co)\n"
                      "F - FOLD (Bo ban, mat 1/2 tien cuoc)\n"
                      "R - RAISE (To them)\n\n"
                      "VIEN TRO:\n"
                      "M - Mua Kinh X-Ray (2 tr, xem bai doi thu) [Co: " + to_string(inv.xray) + "]\n"
                      "B - Mua Bua Binh An (5 tr, +30% J,Q,K)\n"
                      "X - Dung X-Ray";
        }
        else if (currentPhase == CHON_BOT_XRAY) {
            thongBao = "===== CHON BOT DE X-RAY =====\n"
                      "1 - Bot 1\n"
                      "2 - Bot 2\n"
                      "3 - Bot 3\n\n"
                      "Nhan phim so de chon!";
        }
        else if (currentPhase == CHON_RAISE) {
            thongBao = "===== DANG TO THEM =====\n"
                      "Tien cuoc ban dau: " + to_string(tienCuocHienTai - tienRaiseThem) + " VND\n"
                      "Tien to them: " + to_string(tienRaiseThem) + " VND\n"
                      "TONG TIEN CUOC MOI: " + to_string(tienCuocHienTai) + " VND\n\n"
                      "Mui tien len/xuong de chinh to them\n"
                      "ENTER de xac nhan | ESC de huy";
        }
        else if (currentPhase == KET_QUA) {
            // Hiển thị kết quả - giữ nguyên
        }
        else if (currentPhase == GAME_OVER) {
            if (von >= 200000000) {
                thongBao = "===== CHIEN THANG! =====\n"
                          "Ban da kiếm được: " + to_string(von) + " VND\n"
                          "Nhat duoc muc tieu 200 trieu!\n"
                          "Gia dinh ban da duoc cuu!\n\n"
                          "Nhan SPACE de RESTART";
            } else {
                thongBao = "===== CHIEN THUA! =====\n"
                          "Tien cua ban: " + to_string(von) + " VND\n"
                          "Co mot lan nua!\n"
                          "Gia dinh ban dang dat toi...\n\n"
                          "Nhan SPACE de RESTART";
            }
        }

        // Hiển thị thông báo chính
        sf::Text txtMsg(font, thongBao);
        txtMsg.setCharacterSize(16);
        txtMsg.setFillColor(sf::Color::Cyan);
        txtMsg.setPosition({20.f, 100.f});
        
        // Vẽ nền cho message
        sf::RectangleShape bgMsg({500.f, 320.f});
        bgMsg.setPosition({15.f, 95.f});
        bgMsg.setFillColor(sf::Color(0, 0, 0, 150));
        window.draw(bgMsg);
        window.draw(txtMsg);

        // Vẽ bài (nếu đang chơi)
        if (currentPhase == DOI_QUYET_DINH || currentPhase == CHON_RAISE || currentPhase == KET_QUA || currentPhase == CHON_BOT_XRAY) {
            // Vẽ bài đối thủ (Tầng 1, 3)
            if (currentTang.songuoichoi == 2) {
                for (auto& s : sprNhaCai) window.draw(s);
            }
            // Vẽ bài bot (Tầng 2)
            else {
                for (int b = 0; b < sprBot.size(); b++) {
                    for (auto& s : sprBot[b]) window.draw(s);
                }
            }

            // Vẽ bài người chơi (dưới)
            for (auto& s : sprNguoiChoi) window.draw(s);

            // Hiển thị điểm tạm tính (nếu đã lật 2 lá)
            if (baiNguoiChoi[0].dangNgua() && baiNguoiChoi[1].dangNgua()) {
                int diemTamTinh = (baiNguoiChoi[0].getDiem() + baiNguoiChoi[1].getDiem()) % 10;
                sf::Text txtDiem(font, "Diem tam: " + to_string(diemTamTinh));
                txtDiem.setCharacterSize(18);
                txtDiem.setFillColor(sf::Color::Green);
                txtDiem.setPosition({700.f, 380.f});  // Giữa hai hàng bài                
                // Vẽ nền cho điểm
                sf::RectangleShape bgDiem({170.f, 26.f});
                bgDiem.setPosition({695.f, 375.f});
                bgDiem.setFillColor(sf::Color(0, 0, 0, 150));
                window.draw(bgDiem);
                window.draw(txtDiem);
            }
        }

        window.display();
    }

    return 0;
}

