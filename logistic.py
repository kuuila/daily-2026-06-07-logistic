#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
Logistic Map — Period-Doubling Route to Chaos
x_{n+1} = r · x_n · (1-x_n) r ∈ [2.5, 4.0]
Feigenbaum constant δ = 4.6692...
🦋 一行迭代改变世界
"""

import math
from PIL import Image, ImageDraw, ImageFont

W, H = 1200, 750
BIF_H = 480
LYP_H = 120
INFO_Y = BIF_H + LYP_H

R_MIN, R_MAX = 2.5, 4.0
N_R = 2500
TRANSIT = 4000
SAMPLES = 250
MAG = 3


def lyapunov(r, n=2000):
    x = 0.1
    s = 0.0
    for _ in range(n):
        x = r * x * (1.0 - x)
        if x <= 0.0 or x >= 1.0:
            return -100.0
        s += math.log(abs(r - 2.0 * r * x))
    return s / n


def compute_bifurcation():
    print("Computing bifurcation diagram...")
    data = []
    for i in range(N_R):
        r = R_MIN + (R_MAX - R_MIN) * i / (N_R - 1.0)
        x = 0.1
        for _ in range(TRANSIT):
            x = r * x * (1.0 - x)
        row = []
        for _ in range(SAMPLES):
            x = r * x * (1.0 - x)
            if 0.0 < x < 1.0:
                row.append(x)
        data.append(row)
        if i % 500 == 0:
            print(f"  r={r:.3f} ({i}/{N_R})")
    return data


def compute_lyapunov():
    print("Computing Lyapunov exponents...")
    lyap = []
    step = max(1, N_R // 200)
    for i in range(0, N_R, step):
        r = R_MIN + (R_MAX - R_MIN) * i / (N_R - 1.0)
        lam = lyapunov(r)
        lyap.append((i, lam))
    return lyap


def render(data, lyap_data):
    print("Rendering...")
    img = Image.new("RGB", (W * MAG, H * MAG))
    pix = img.load()

    for i, row in enumerate(data):
        r = R_MIN + (R_MAX - R_MIN) * i / (N_R - 1.0)
        px = int((r - R_MIN) / (R_MAX - R_MIN) * (W * MAG - 1))
        n = len(row)
        for x in row:
            py = int((1.0 - x) * BIF_H * MAG)
            if n == 1:
                c = (255, 255, 200)
            elif n == 2:
                c = (80, 255, 255)
            elif n <= 4:
                c = (130, 130, 255)
            elif n <= 8:
                c = (220, 100, 255)
            else:
                c = (255, 60, 30)
            for dy in range(MAG):
                for dx in range(MAG):
                    py2 = py + dy
                    px2 = px + dx
                    if BIF_H * MAG > py2 >= 0 and W * MAG > px2 >= 0:
                        pix[px2, py2] = c

    for (i, lam) in lyap_data:
        r = R_MIN + (R_MAX - R_MIN) * i / (N_R - 1.0)
        px = int((r - R_MIN) / (R_MAX - R_MIN) * (W * MAG - 1))
        frac = max(0.0, min(1.0, (lam + 3.0) / 3.0))
        lyap_y = int(BIF_H * MAG + (1.0 - frac) * LYP_H * MAG - 1)
        c = (255, 50, 50) if lam > 0 else (50, 255, 50)
        for dy in range(MAG):
            py2 = lyap_y + dy
            if (BIF_H + LYP_H) * MAG > py2 >= BIF_H * MAG and 0 <= px < W * MAG:
                pix[px, py2] = c

    base_y = int(BIF_H * MAG + (1.0 - (0.0 + 3.0) / 3.0) * LYP_H * MAG - 1)
    for px in range(W * MAG):
        pix[px, base_y] = (160, 160, 160)

    try:
        font = ImageFont.truetype("/usr/share/fonts/truetype/dejavu/DejaVuSansMono.ttf", 16 * MAG)
        font_sm = ImageFont.truetype("/usr/share/fonts/truetype/dejavu/DejaVuSansMono.ttf", 13 * MAG)
    except Exception:
        font = ImageFont.load_default()
        font_sm = font

    draw = ImageDraw.Draw(img)
    draw.rectangle((0, INFO_Y * MAG, W * MAG, H * MAG), fill=(8, 8, 20))

    draw.text((10*MAG, INFO_Y*MAG + 10*MAG),
             "Logistic Map — Period-Doubling Route to Chaos  🦋",
             fill=(200, 220, 255), font=font)
    draw.text((10*MAG, INFO_Y*MAG + 50*MAG),
             "x_{n+1} = r·x_n·(1-x_n)  r ∈ [2.5, 4.0]  |  Feigenbaum δ = 4.6692...",
             fill=(150, 170, 220), font=font_sm)
    draw.text((10*MAG, INFO_Y*MAG + 80*MAG),
             "White=Period-1  Cyan=Period-2  Blue=Period-4  Purple=Period-8  Red=Chaos",
             fill=(180, 180, 180), font=font_sm)
    draw.text((10*MAG, INFO_Y*MAG + 110*MAG),
             "Bottom panel: Lyapunov λ>0 (red)=chaos  λ<0 (green)=order",
             fill=(180, 180, 180), font=font_sm)
    draw.text((10*MAG, INFO_Y*MAG + 140*MAG),
             "Despite simple deterministic rules, long-term behavior is unpredictable",
             fill=(255, 100, 100), font=font_sm)

    img = img.resize((W, H), Image.LANCZOS)
    img.save("/root/.openclaw/workspace/daily-2026-06-07-logistic/bifurcation.png")
    print("Saved: bifurcation.png")


def main():
    import time
    t0 = time.time()
    data = compute_bifurcation()
    lyap_data = compute_lyapunov()
    render(data, lyap_data)
    print(f"Total: {time.time()-t0:.1f}s")


if __name__ == "__main__":
    main()