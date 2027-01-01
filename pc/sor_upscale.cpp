// The HUD sheet of the player's own disc made 4 times bigger and sharp by a small neural network (26/12/2026, the author:
// «dare le immagini di campione a qualche IA... rifarlo uguale ma a risoluzione più alta»). Capcom's drawing can never be in the
// package: so the network is, and every player's game makes the picture from his disc, once (sor_fogli.cpp).
//
// Network: realesr-animevideov3 x4 (Real-ESRGAN, BSD 3-Clause, Copyright (c) 2021 Xintao Wang), resources/upscale-x4.bin =
// its ncnn weights, unchanged: 17 convolutions 3x3 with a PReLU after each, one convolution to 48, pixel shuffle, plus the picture
// itself enlarged. Run here on the processor, all cores: no other program, no video card needed.
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
#include <thread>
#include <vector>
#include <immintrin.h>

namespace
{
    struct Conv
    {
        int in = 0, out = 0;
        std::vector<float> w, b, slope; // w[out][in][9]
    };
    std::vector<Conv> g_net;

    float half(uint16_t h)
    {
        const uint32_t s = (h & 0x8000u) << 16, e = (h >> 10) & 31u, m = h & 1023u;
        uint32_t v;
        if (e == 0)
            return (s ? -1.f : 1.f) * std::ldexp(float(m), -24);
        v = s | (e == 31 ? 0x7F800000u : (e + 112u) << 23) | (m << 13);
        float f;
        std::memcpy(&f, &v, 4);
        return f;
    }

    bool load(const std::string &bytes)
    {
        size_t at = 0;
        std::vector<Conv> net;
        for (int l = 0; l < 18; ++l)
        {
            Conv c;
            c.in = l ? 64 : 3;
            c.out = l < 17 ? 64 : 48;
            const size_t n = size_t(c.in) * c.out * 9, half2 = (n * 2 + 3) & ~size_t(3);
            const size_t need = 4 + half2 + 4 * size_t(c.out) * (l < 17 ? 2 : 1);
            uint32_t tag = 0;
            if (at + need > bytes.size())
                return false;
            std::memcpy(&tag, bytes.data() + at, 4);
            if (tag != 0x01306B47u) // ncnn: 16-bit floats
                return false;
            at += 4;
            c.w.resize(n);
            for (size_t i = 0; i < n; ++i)
            {
                uint16_t h;
                std::memcpy(&h, bytes.data() + at + i * 2, 2);
                c.w[i] = half(h);
            }
            at += half2;
            c.b.resize(c.out);
            std::memcpy(c.b.data(), bytes.data() + at, 4 * size_t(c.out));
            at += 4 * size_t(c.out);
            if (l < 17)
            {
                c.slope.resize(c.out);
                std::memcpy(c.slope.data(), bytes.data() + at, 4 * size_t(c.out));
                at += 4 * size_t(c.out);
            }
            net.push_back(std::move(c));
        }
        if (at != bytes.size())
            return false;
        g_net = std::move(net);
        return true;
    }

    // 32 points of one row, two output planes together: sums over the inputs of the nine products. The inputs of 32 points
    // (3 rows of 64 planes, 24 KB) stay in the processor's nearest memory while all the outputs are made from them (29/12/2026:
    // plane after plane, as before, every output read the whole picture again from the main memory). They are copied side by
    // side first (near: 3 rows of kNear for every input), or rows far apart would push each other out of it.
    constexpr int kBlock = 32, kNear = kBlock + 2;
    __attribute__((target("avx2,fma"))) void blockFast(const Conv &c, int o, const float *near, float *out)
    {
        __m256 s[8];
#pragma GCC unroll 8 // without it the eight sums live in memory, not in the registers
        for (int v = 0; v < 8; ++v)
            s[v] = _mm256_set1_ps(c.b[o + v / 4]);
        const float *k = &c.w[size_t(o) * c.in * 9], *m = k + size_t(c.in) * 9;
        for (int i = 0; i < c.in; ++i, k += 9, m += 9)
            for (int j = 0; j < 9; ++j)
            {
                const float *p = near + (i * 3 + j / 3) * kNear + j % 3;
                const __m256 q = _mm256_set1_ps(k[j]), r = _mm256_set1_ps(m[j]);
#pragma GCC unroll 4
                for (int v = 0; v < 4; ++v)
                {
                    const __m256 z = _mm256_loadu_ps(p + v * 8);
                    s[v] = _mm256_fmadd_ps(q, z, s[v]);
                    s[v + 4] = _mm256_fmadd_ps(r, z, s[v + 4]);
                }
            }
#pragma GCC unroll 8
        for (int v = 0; v < 8; ++v)
            _mm256_storeu_ps(out + v * 8, s[v]);
    }
    void blockPlain(const Conv &c, int o, const float *near, float *out)
    {
        for (int n = 0; n < 2; ++n)
            for (int x = 0; x < kBlock; x += 8)
            {
                __m128 s = _mm_set1_ps(c.b[o + n]), t = s;
                const float *k = &c.w[size_t(o + n) * c.in * 9];
                for (int i = 0; i < c.in; ++i, k += 9)
                    for (int j = 0; j < 9; ++j)
                    {
                        const float *p = near + (i * 3 + j / 3) * kNear + x + j % 3;
                        const __m128 q = _mm_set1_ps(k[j]);
                        s = _mm_add_ps(s, _mm_mul_ps(q, _mm_loadu_ps(p)));
                        t = _mm_add_ps(t, _mm_mul_ps(q, _mm_loadu_ps(p + 4)));
                    }
                _mm_storeu_ps(out + n * kBlock + x, s);
                _mm_storeu_ps(out + n * kBlock + x + 4, t);
            }
    }
}

bool sorUpscaleLoad(const std::string &file)
{
    if (!g_net.empty())
        return true;
    std::ifstream f(std::filesystem::u8path(file), std::ios::binary);
    return f && load(std::string(std::istreambuf_iterator<char>(f), std::istreambuf_iterator<char>()));
}

// rgb: w * h * 3 values 0..1 -> 4w * 4h * 3. A border of 12 repeated pixels goes around the picture, as the original program does.
bool sorUpscale(const std::vector<float> &rgb, int w, int h, std::vector<float> &out)
{
    if (g_net.empty() || w <= 0 || h <= 0 || rgb.size() != size_t(w) * h * 3)
        return false;
    const int P = 12, W = w + 2 * P, H = h + 2 * P, stride = (W + 2 + 15) & ~7, rows = H + 2;
    const size_t plane = size_t(stride) * rows;
    std::vector<float> a(plane * 64 + 64, 0.f), b(plane * 64 + 64, 0.f);
    for (int c = 0; c < 3; ++c)
        for (int y = 0; y < H; ++y)
            for (int x = 0; x < W; ++x)
                a[c * plane + size_t(y + 1) * stride + x + 1] = rgb[(size_t(std::clamp(y - P, 0, h - 1)) * w + std::clamp(x - P, 0, w - 1)) * 3 + c];
    const bool fast = __builtin_cpu_supports("avx2") && __builtin_cpu_supports("fma");
    const int threads = std::clamp<int>(std::thread::hardware_concurrency(), 1, 32);
    for (const Conv &c : g_net)
    {
        std::atomic<int> next{0};
        auto work = [&] {
            alignas(32) float made[2 * kBlock], near[64 * 3 * kNear + 8];
            for (int y; (y = next++) < H;)
                for (int x = 0; x < W; x += kBlock)
                {
                    const size_t at = size_t(y + 1) * stride + 1 + x;
                    for (int i = 0; i < c.in; ++i)
                        for (int r = 0; r < 3; ++r)
                            std::memcpy(near + (i * 3 + r) * kNear, a.data() + i * plane + at + (r - 1) * stride - 1, kNear * sizeof(float));
                    for (int o = 0; o < c.out; o += 2) // 64 or 48 outputs
                    {
                        (fast ? blockFast : blockPlain)(c, o, near, made);
                        for (int n = 0; n < 2; ++n)
                        {
                            float *q = b.data() + (o + n) * plane + at;
                            const float *z = made + n * kBlock;
                            for (int i = 0, w1 = std::min(kBlock, W - x); i < w1; ++i)
                                q[i] = z[i] < 0 && !c.slope.empty() ? z[i] * c.slope[o + n] : z[i];
                        }
                    }
                }
        };
        std::vector<std::thread> t;
        for (int i = 1; i < threads; ++i)
            t.emplace_back(work);
        work();
        for (std::thread &x : t)
            x.join();
        std::swap(a, b);
    }
    out.resize(size_t(w) * h * 48);
    for (int y = 0; y < h * 4; ++y)
        for (int x = 0; x < w * 4; ++x)
            for (int c = 0; c < 3; ++c)
                out[(size_t(y) * w * 4 + x) * 3 + c] =
                    std::clamp(a[size_t(c * 16 + (y & 3) * 4 + (x & 3)) * plane + size_t(y / 4 + P + 1) * stride + x / 4 + P + 1] + rgb[(size_t(y / 4) * w + x / 4) * 3 + c], 0.f, 1.f);
    return true;
}
