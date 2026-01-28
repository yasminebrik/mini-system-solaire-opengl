#define _CRT_SECURE_NO_WARNINGS
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image_write.h"
#include <iostream>
#include <vector>
#include <cmath>
#include <algorithm>

// --- UTILITAIRES ---
float clamp_local(float x, float minVal, float maxVal) {
    if (x < minVal) return minVal;
    if (x > maxVal) return maxVal;
    return x;
}

float smoothstep_local(float edge0, float edge1, float x) {
    float t = clamp_local((x - edge0) / (edge1 - edge0), 0.0f, 1.0f);
    return t * t * (3.0f - 2.0f * t);
}

// --- PARAMÈTRES FRACTALS (Modélisation réaliste) ---
const int WIDTH = 8192;
const int HEIGHT = 4816;
const int OCTAVES = 9;           
const float PERSISTENCE = 0.5f; 
const float LACUNARITY = 2.2f;

// Hachage statistique 3D pour la cohérence sphérique
float hash3D(int x, int y, int z) {
    int n = x + y * 57 + z * 113;
    n = (n << 13) ^ n;
    return (1.0f - ((n * (n * n * 15731 + 789221) + 1376312589) & 0x7fffffff) / 1073741824.0f);
}

// Interpolation cosinus
float interpolate(float a, float b, float x) {
    float ft = x * 3.1415927f;
    float f = (1.0f - cosf(ft)) * 0.5f;
    return a * (1.0f - f) + b * f;
}

// Bruit de base 3D 
float get_noise_3D(float x, float y, float z) {
    int ix = (int)floor(x), iy = (int)floor(y), iz = (int)floor(z);
    float fx = x - (float)ix, fy = y - (float)iy, fz = z - (float)iz;

    auto get_v = [&](int dx, int dy, int dz) { return hash3D(ix + dx, iy + dy, iz + dz); };

    float i1 = interpolate(get_v(0, 0, 0), get_v(1, 0, 0), fx);
    float i2 = interpolate(get_v(0, 1, 0), get_v(1, 1, 0), fx);
    float i3 = interpolate(get_v(0, 0, 1), get_v(1, 0, 1), fx);
    float i4 = interpolate(get_v(0, 1, 1), get_v(1, 1, 1), fx);

    float ii1 = interpolate(i1, i2, fy);
    float ii2 = interpolate(i3, i4, fy);

    return interpolate(ii1, ii2, fz);
}

// Générateur fBm 3D
float fractal_brownian_motion(float x, float y, float z) {
    float total = 0, amp = 1.0f, freq = 1.0f, max_v = 0;
    for (int i = 0; i < OCTAVES; i++) {
        total += get_noise_3D(x * freq, y * freq, z * freq) * amp;
        max_v += amp;
        amp *= PERSISTENCE;
        freq *= LACUNARITY;
    }
    return total / max_v;
}

int main() {
    std::vector<unsigned char> pixels(WIDTH * HEIGHT * 4);
    const float PI = 3.1415926535f;

    std::cout << "Generation de la texture equirectangulaire (8K)..." << std::endl;

#pragma omp parallel for 
    for (int j = 0; j < HEIGHT; j++) {
        for (int i = 0; i < WIDTH; i++) {
            // 1. Calcul des angles pour la projection équirectangulaire
            float theta = ((float)i / WIDTH) * 2.0f * PI; // Longitude [0, 2PI]
            float phi = ((float)j / HEIGHT) * PI;         // Latitude [0, PI]

            // 2. Conversion en coordonnées 3D sur la sphère (échantillonnage volumique)
            float nx = sinf(phi) * cosf(theta);
            float ny = cosf(phi);
            float nz = sinf(phi) * sinf(theta);

            // 3. Fréquence de base (Zoom sur les amas de nuages)
            float scale = 4.5f;
            float val = (fractal_brownian_motion(nx * scale, ny * scale, nz * scale) + 1.0f) * 0.5f;

            // 4. Grammaire de formes (Densité et Alpha)
            float density = powf(val, 1.6f);
            float alpha = smoothstep_local(0.35f, 0.65f, density);

            int idx = (j * WIDTH + i) * 4;
            pixels[idx + 0] = 255; pixels[idx + 1] = 255; pixels[idx + 2] = 255;
            pixels[idx + 3] = (unsigned char)(alpha * 255.0f);
        }
        if (j % 500 == 0) std::cout << "Progres : " << (j * 100 / HEIGHT) << "%" << std::endl;
    }

    std::cout << "Ecriture du fichier PNG (cela peut prendre un moment en 8K)..." << std::endl;
    stbi_write_png("clouds_equirectangular_8K.png", WIDTH, HEIGHT, 4, pixels.data(), WIDTH * 4);
    std::cout << "Termine ! Utilisez 'clouds_equirectangular_8K.png' sur votre sphere." << std::endl;

    return 0;
}