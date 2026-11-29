// VCO modele MS-10 (v28) : tables d'onde construites a partir des enregistrements du VCO du Korg MS-10 du proprietaire (Ms10Waves.h).
// Pour chaque groupe de 2 demi-tons, une table de 4096 points : chaque harmonique = celui de l'onde ideale d'Orage corrige (gain + phase)
// par l'ecart mesure, interpole entre les notes mesurees (do 1 a do 6) ; seuls les harmoniques sous ~20 kHz (et sous 0,45 fs) sont gardes :
// pas de repliement de spectre. La dent de scie et le triangle viennent directement des mesures ; l'impulsion est faite de deux dents de scie
// MS-10 decalees (comme dans le VCO), ce qui garde le potard PW. Aucune dependance JUCE.
#pragma once
#include <cmath>
#include <complex>
#include <vector>
#include <algorithm>
#include "Ms10Waves.h"

namespace ms10
{
class Bank
{
public:
    static constexpr int kN = 4096, kTables = 64, kStep = 2;      // table t : notes MIDI 2t .. 2t+1

    void build (float fs)
    {
        if (std::fabs (fs - built) < 1.f) return;
        built = fs;
        saw.assign ((size_t) kTables * (kN + 1), 0.f); tri.assign ((size_t) kTables * (kN + 1), 0.f);
        std::vector<std::complex<double>> X (kN);
        for (int t = 0; t < kTables; ++t)
            for (int w = 0; w < 2; ++w)
            {
                const double note = (double) (t * kStep) + 0.5 * (kStep - 1);
                const double fTop = 440.0 * std::pow (2.0, ((double) (t * kStep + kStep) - 69.0) / 12.0);   // haut du groupe (+ un demi-ton de marge)
                const int nh = std::max (1, std::min (kN / 2 - 1, (int) (std::min (20000.0, 0.45 * (double) fs) / fTop)));
                std::fill (X.begin(), X.end(), std::complex<double> (0.0, 0.0));
                for (int n = 1; n <= nh; ++n) X[(size_t) n] = coef (w == 1, n, note);
                ifft (X);
                float* dst = (w == 0 ? saw.data() : tri.data()) + (size_t) t * (kN + 1);
                for (int k = 0; k < kN; ++k) dst[k] = (float) X[(size_t) k].real();
                dst[kN] = dst[0];
            }
    }
    static int tableFor (float hz)
    {
        const float note = 69.f + 12.f * std::log2 (std::max (1.f, hz) / 440.f);
        return std::min (kTables - 1, std::max (0, (int) (note / (float) kStep)));
    }
    float sawAt (int t, float ph) const { return look (saw.data() + (size_t) t * (kN + 1), ph); }
    float triAt (int t, float ph) const { return look (tri.data() + (size_t) t * (kN + 1), ph); }
    // impulsion : deux dents de scie MS-10 decalees de pw (meme convention que sy::osc : +1 pour ph < pw)
    float pulseAt (int t, float ph, float pw) const
    {
        float p2 = ph - pw; if (p2 < 0.f) p2 += 1.f;
        return sawAt (t, p2) - sawAt (t, ph) + (2.f * pw - 1.f);
    }
    bool ready() const { return built > 0.f; }

private:
    float built = 0.f;
    std::vector<float> saw, tri;

    static float look (const float* tb, float ph)
    {
        const float x = ph * (float) kN; const int i = std::min (kN - 1, std::max (0, (int) x)); const float f = x - (float) i;
        return tb[i] + f * (tb[i + 1] - tb[i]);
    }
    // ecart mesure (complexe) pour l'harmonique n d'une note : interpolation entre les deux notes mesurees encadrantes
    static std::complex<double> ecart (const WaveData& d, int n, double note, bool& absolu, bool tri)
    {
        const double u = std::min ((double) (kNotes - 1), std::max (0.0, (note - (double) kNote[0]) / 12.0));
        const int i = std::min (kNotes - 2, (int) u); const double a = u - (double) i;
        auto at = [&] (int j)
        {
            const bool pair = tri && (n % 2 == 0);
            double g, p;
            if (n <= kHarm) { g = d.db[j][n - 1]; p = d.ph[j][n - 1]; }
            else { g = pair ? -120.0 : d.hiDb[j]; p = 0.0; }
            return std::polar (std::pow (10.0, g / 20.0), p);
        };
        absolu = tri && (n % 2 == 0);
        return (1.0 - a) * at (i) + a * at (i + 1);
    }
    static std::complex<double> coef (bool tri, int n, double note)
    {
        const double pi = 3.14159265358979;
        bool absolu = false;
        const auto e = ecart (tri ? kTri : kSaw, n, note, absolu, tri);
        if (! tri) return e * std::polar (2.0 / (pi * n), pi / 2.0);                 // 2ph - 1 : harmoniques 2/(pi n), phase +pi/2 (forme cosinus)
        if (absolu) return e * (8.0 / (pi * pi));                                     // pairs du triangle : niveau absolu (relatif au fondamental ideal)
        return e * (8.0 / (pi * pi * (double) n * (double) n));                       // 4|ph-0.5|-1 : 8/(pi n)^2, n impairs
    }
    // x[k] = sum_n Re(X[n] e^{+2i pi n k / N}) : FFT inverse (radix 2) puis partie reelle * 1 (X ne contient que n > 0)
    static void ifft (std::vector<std::complex<double>>& a)
    {
        const int n = (int) a.size();
        for (int i = 1, j = 0; i < n; ++i)
        {
            int bit = n >> 1;
            for (; j & bit; bit >>= 1) j ^= bit;
            j ^= bit;
            if (i < j) std::swap (a[(size_t) i], a[(size_t) j]);
        }
        for (int len = 2; len <= n; len <<= 1)
        {
            const double ang = 2.0 * 3.14159265358979 / (double) len;
            const std::complex<double> wl (std::cos (ang), std::sin (ang));
            for (int i = 0; i < n; i += len)
            {
                std::complex<double> w (1.0, 0.0);
                for (int j = 0; j < len / 2; ++j)
                {
                    const auto u = a[(size_t) (i + j)], v = a[(size_t) (i + j + len / 2)] * w;
                    a[(size_t) (i + j)] = u + v; a[(size_t) (i + j + len / 2)] = u - v;
                    w *= wl;
                }
            }
        }
    }
};
}
