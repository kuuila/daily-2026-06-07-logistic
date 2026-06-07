// Logistic Map: Period-Doubling Route to Chaos
// r ∈ [0, 4], x_{n+1} = r·x_n·(1-x_n)
// Feigenbaum constant δ = 4.6692...
// 🦋 一行迭代改变世界

#include <SFML/Graphics.hpp>
#include <vector>
#include <cmath>
#include <complex>
#include <fstream>

#include <cstring>
using namespace std;

const int W = 1200, H = 700;
const int TRANSIT = 2000; // 过渡期
const int SAMPLES = 300;     // 收敛后取样数

// 固定点
double fixed_point(double r) { return r <= 1.0 ? 0.0 : (r - 1.0) / r; }

// 分岔点检测：迭代足够长后，检查是否收敛到周期轨道
bool is_period_n(double r, int n, int max_iter = 10000) {
    double x = 0.1;
    for (int i = 0; i < TRANSIT; i++) x = r * x * (1 - x);
    if (isnan(x) || isinf(x)) return false;
    
    vector<double> orbit;
    for (int i = 0; i < max_iter; i++) {
        x = r * x * (1 - x);
        if (isnan(x) || isinf(x)) return false;
        orbit.push_back(x);
        if ((int)orbit.size() >2000) return false;
    }
    
    // 找最小周期
    for (int p = 1; p <= n; p++) {
        bool ok = true;
        for (int k = 0; k < min(p, 50); k++) {
            double expected = orbit[orbit.size() - 1 - k];
            double actual = orbit[orbit.size() - 1 - k - p];
            if (fabs(expected - actual) > 1e-4) { ok = false; break; }
        }
        if (ok && p == n) return true;
    }
    return false;
}

// 李雅普诺夫指数 λ = lim_{n→∞} (1/n) Σ ln|r-2rx|
double lyapunov(double r, int n = 2000) {
    double x = 0.1, sum = 0;
    for (int i = 0; i < n; i++) {
        x = r * x * (1 - x);
        if (isnan(x) || isinf(x) || x <= 0 || x >= 1) return -100;
        sum += log(fabs(r - 2 * r * x));
    }
    return sum / n;
}

int main() {
    sf::RenderWindow win(sf::VideoMode(W, H), "Logistic Map — Period-Doubling to Chaos 🦋");
    win.setFramerateLimit(60);

    const int N = 2000;           // r 方向分辨率
    const double R_MIN = 2.5;
    const double R_MAX = 4.0;
    const int BIF_H = 280;        // 分岔图高度
    const int LYP_H = 100;       // 李雅普诺夫高度
    const int INFO_Y = BIF_H + LYP_H;

    sf::Uint8* pixels = new sf::Uint8[W * H * 4];

    // 预计算分岔数据
    vector<vector<double>> branches(N);
    for (int i = 0; i < N; i++) {
        double r = R_MIN + (R_MAX - R_MIN) * i / (N - 1.0);
        double x = 0.1;
        for (int j = 0; j < TRANSIT; j++) x = r * x * (1 - x);
        for (int j = 0; j < SAMPLES; j++) {
            x = r * x * (1 - x);
            if (!isnan(x) && !isinf(x) && x > 0 && x < 1)
                branches[i].push_back(x);
        }
    }

    // 预计算 Lyapunov
    vector<double> lyap(N);
    for (int i = 0; i < N; i++) {
        double r = R_MIN + (R_MAX - R_MIN) * i / (N - 1.0);
        lyap[i] = lyapunov(r, 3000);
    }

    // 找分岔点
    vector<double> bif_pts;
    for (double r = 2.5; r < 4.0; r += 0.001) {
        if (is_period_n(r, 2) && !is_period_n(r - 0.001, 2))
            bif_pts.push_back(r);
        if (is_period_n(r, 4) && !is_period_n(r - 0.001, 4))
            bif_pts.push_back(r);
        if (is_period_n(r, 8) && !is_period_n(r - 0.001, 8))
            bif_pts.push_back(r);
        if (is_period_n(r, 16))
            bif_pts.push_back(r);
    }

    bool running = true;
    int mouseX = -1, selX = -1;
    double selR = 0;

    while (running) {
        sf::Event ev;
        while (win.pollEvent(ev)) {
            if (ev.type == sf::Event::Closed) running = false;
            if (ev.type == sf::Event::KeyPressed && ev.key.code == sf::Keyboard::Escape) running = false;
            if (ev.type == sf::Event::MouseMoved) mouseX = ev.mouseMove.x;
            if (ev.type == sf::Event::MouseButtonPressed) {
                selX = ev.mouseButton.x;
                selR = R_MIN + (R_MAX - R_MIN) * selX / (W - 1.0);
            }
        }

        memset(pixels, 0, W * H * 4);

        // 1. 分岔图
        for (int i = 0; i < N; i++) {
            double r = R_MIN + (R_MAX - R_MIN) * i / (N - 1.0);
            int px = int((r - R_MIN) / (R_MAX - R_MIN) * (W - 1.0));
            for (double x : branches[i]) {
                int py = BIF_H - 1 - int(x * (BIF_H - 1));
                if (py >= 0 && py < BIF_H && px >= 0 && px < W) {
                    float t = float(i) / N;
                    int rr = int(20 + t * 235), gg = int(30 + t * 80), bb = 255;
                    // 周期1白色，周期2青色，周期4蓝色，混沌红色
                    if (branches[i].size() == 1) { rr = 255; gg = 255; bb = 200; }
                    else if (branches[i].size() == 2) { rr = 100; gg = 255; bb = 255; }
                    else if (branches[i].size() <= 4) { rr = 150; gg = 150; bb = 255; }
                    else { rr = 255; gg = int(80 - t * 60); bb = 50; }
                    int idx = (py * W + px) * 4;
                    pixels[idx] = rr; pixels[idx+1] = gg; pixels[idx+2] = bb; pixels[idx+3] = 255;
                }
            }
        }

        // 分岔线标记
        for (double r : bif_pts) {
            int px = int((r - R_MIN) / (R_MAX - R_MIN) * (W - 1.0));
            for (int py = 0; py < BIF_H; py++) {
                int idx = (py * W + px) * 4;
                pixels[idx] = 255; pixels[idx+1] = 255; pixels[idx+2] = 0; pixels[idx+3] = 200;
            }
        }

        // 分岔图画一条亮线（鼠标悬停r值）
        if (mouseX >= 0 && mouseX < W) {
            for (int py = 0; py < BIF_H; py++) {
                int idx = (py * W + mouseX) * 4;
                pixels[idx] = 255; pixels[idx+1] = 255; pixels[idx+2] = 255; pixels[idx+3] = 100;
            }
        }

        // 2. Lyapunov指数图
        for (int i = 0; i < N; i++) {
            double r = R_MIN + (R_MAX - R_MIN) * i / (N - 1.0);
            int px = int((r - R_MIN) / (R_MAX - R_MIN) * (W - 1.0));
            int lyap_y = BIF_H + LYP_H - 1 - int(fmax(0, fmin(1, (lyap[i] + 3.0) / 3.0)) * (LYP_H - 1));
            if (lyap_y >= BIF_H && lyap_y < BIF_H + LYP_H && px >= 0 && px < W) {
                int idx = (lyap_y * W + px) * 4;
                if (lyap[i] > 0) { pixels[idx] = 255; pixels[idx+1] = 50; pixels[idx+2] = 50; }
                else { pixels[idx] = 50; pixels[idx+1] = 255; pixels[idx+2] = 50; }
                pixels[idx+3] = 255;
            }
        }
        // λ=0线
        int zero_y = BIF_H + LYP_H - 1 - int(fmax(0, fmin(1, (0.0 + 3.0) / 3.0)) * (LYP_H - 1));
        for (int px = 0; px < W; px++) {
            int idx = (zero_y * W + px) * 4;
            pixels[idx] = 180; pixels[idx+1] = 180; pixels[idx+2] = 180; pixels[idx+3] = 200;
        }

        // 3. 信息面板
        sf::Font font;
        bool font_ok = font.loadFromFile("/usr/share/fonts/truetype/dejavu/DejaVuSansMono.ttf");
        #define TXT(sfml_x, y, str, r, g, b) do { \
            if (font_ok) { \
                sf::Text t; t.setFont(font); t.setString(str); t.setPosition(sfml_x, y); \
                t.setFillColor(sf::Color(r,g,b)); t.setCharacterSize(13); win.draw(t); \
            } \
        } while(0)

        // 背景
        for (int py = INFO_Y; py < H; py++)
            for (int px = 0; px < W; px++) {
                int idx = (py * W + px) * 4;
                pixels[idx] = 8; pixels[idx+1] = 8; pixels[idx+2] = 18; pixels[idx+3] = 255;
            }

        TXT(10, INFO_Y + 8,  "Logistic Map — Feigenbaum Route to Chaos", 200, 220, 255);
        TXT(10, INFO_Y + 28, "🦋 x_{n+1} = r·x_n·(1-x_n)  |  r ∈ [2.5, 4.0]", 150, 170, 220);
        TXT(10, INFO_Y + 48, "Period-1 (white) →2 (cyan) → 4 (blue) → 8 → 16 → Chaos (red)", 180, 180, 180);
        TXT(10, INFO_Y + 68, "Lyapunov λ>0 (red) = chaos  |  λ<0 (green) = order", 180, 180, 180);
        TXT(10, INFO_Y + 88, "Feigenbaum δ = 4.6692...  |  Mouse: hover to inspect |  Click: lock r", 140, 140, 160);

        char buf[128];
        if (mouseX >= 0) {
            double r_hover = R_MIN + (R_MAX - R_MIN) * mouseX / (W - 1.0);
            double lam = lyapunov(r_hover, 3000);
            snprintf(buf, sizeof(buf), "r = %.5f  λ = %.4f  %s", r_hover, lam, lam > 0 ? "(CHAOS)" : "(ORDER)");
            TXT(10, INFO_Y + 108, buf, 255, 255, 100);
        }
        if (selX >= 0) {
            snprintf(buf, sizeof(buf), "Selected: r = %.5f", selR);
            TXT(selX, INFO_Y + 8, buf, 100, 255, 150);
            // 显示选择r值的迭代轨迹
            double x = 0.1;
            vector<double> traj(200);
            for (int i = 0; i < 200; i++) {
                x = selR * x * (1 - x);
                traj[i] = x;
            }
            // 在分岔图右边画小图
            int tw = 200, th = 180;
            int tox = W - tw - 10, toy = INFO_Y + 10;
            for (int i = 0; i < 200; i++) {
                int px = tox + int((float)i / 200 * tw);
                int py = toy + th - 1 - int(traj[i] * (th - 1));
                if (px >= 0 && px < W && py >= INFO_Y && py < INFO_Y + th) {
                    int idx = (py * W + px) * 4;
                    pixels[idx] = 255; pixels[idx+1] = 200; pixels[idx+2] = 50; pixels[idx+3] = 255;
                }
            }
            // 框
            TXT(tox, INFO_Y + th + 14, "Trajectory at selected r", 200, 200, 200);
        }

        sf::Texture tex; tex.create(W, H);
        tex.update(pixels);
        sf::Sprite sp(tex);
        win.draw(sp);
        win.display();
    }

    delete[] pixels;
    return 0;
}
