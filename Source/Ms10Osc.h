// VCO modele MS-10 (v29) : modele « circuit » cale sur les enregistrements du VCO du Korg MS-10 du proprietaire (29 nov. 2026).
// Dent de scie : rampe droite -> retombee douce des aigus (pas de coupure brutale : plus de vaguelettes / phenomene de Gibbs).
//                La courbure de la rampe (liaison ~51 Hz mesuree) vient de la chaine d'Orage elle-meme (HPF K-2 + coupe-continu).
// Triangle     : pointes arrondies (tanh, k = 1,68 : harmoniques impairs mesures a 2,8 dB pres) + legere asymetrie (harmonique 2 a -27 dB)
//                -> meme retombee.
// Impulsion    : deux dents de scie MS-10 decalees (le potard PW reste libre).
// Verifie au banc contre la forme d'onde reelle (do 2) : voir MS10-K2-mesure/analyse/forme.py. Tables par groupe de 2 demi-tons, harmoniques sous ~20 kHz
// (et sous 0,45 fs) : pas de repliement de spectre. Aucune dependance JUCE.
#pragma once
#include <cmath>
#include <complex>
#include <vector>
#include <algorithm>

namespace ms10
{
class Bank
{
public:
    static constexpr int kN = 4096, kTables = 64, kStep = 2;      // table t : notes MIDI 2t .. 2t+1
    // liaison capacitive : PAS dans les tables. Mesure : une rampe droite passee dans la chaine d'Orage (HPF K-2 au minimum + coupe-continu)
    // se courbe deja comme le vrai MS-10 ; l'ajouter ici la comptait deux fois (rampe trop courbee).
    static constexpr double kTriShape = 1.68;                      // arrondi des pointes du triangle (tanh)
    static constexpr double kTriH2Db = -27.0, kTriH2Phase = -2.6;  // asymetrie du triangle (harmonique 2, mesure)

    void build (float fs)
    {
        if (std::fabs (fs - built) < 1.f) return;
        built = fs;
        triShape();
        saw.assign ((size_t) kTables * (kN + 1), 0.f); tri.assign ((size_t) kTables * (kN + 1), 0.f);
        std::vector<std::complex<double>> X (kN);
        const double pi = 3.14159265358979;
        for (int t = 0; t < kTables; ++t)
        {
            const double fNote = 440.0 * std::pow (2.0, ((double) (t * kStep) + 0.5 * (kStep - 1) - 69.0) / 12.0);
            const double fTop = 440.0 * std::pow (2.0, ((double) (t * kStep + kStep) - 69.0) / 12.0);
            const double fMax = std::min (20000.0, 0.45 * (double) fs);
            const int nh = std::max (1, std::min (kN / 2 - 1, (int) (fMax / fTop)));
            for (int w = 0; w < 2; ++w)
            {
                std::fill (X.begin(), X.end(), std::complex<double> (0.0, 0.0));
                for (int n = 1; n <= nh; ++n)
                {
                    const double f = (double) n * fNote;
                    const double fade = taper (f, fMax);                                                // retombee douce des aigus
                    const std::complex<double> base = w == 0 ? std::polar (2.0 / (pi * n), pi / 2.0)  // rampe montante 2ph - 1
                                                             : triC[(size_t) n];
                    X[(size_t) n] = base * fade;
                }
                ifft (X);
                float* dst = (w == 0 ? saw.data() : tri.data()) + (size_t) t * (kN + 1);
                for (int k = 0; k < kN; ++k) dst[k] = (float) X[(size_t) k].real();
                dst[kN] = dst[0];
            }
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
    std::vector<std::complex<double>> triC;

    static float look (const float* tb, float ph)
    {
        const float x = ph * (float) kN; const int i = std::min (kN - 1, std::max (0, (int) x)); const float f = x - (float) i;
        return tb[i] + f * (tb[i + 1] - tb[i]);
    }
    // retombee en cosinus sur la derniere demi-octave avant fMax : les derniers harmoniques s'effacent au lieu d'etre coupes net
    static double taper (double f, double fMax)
    {
        const double f0 = fMax * 0.7071;
        if (f <= f0) return 1.0;
        if (f >= fMax) return 0.0;
        return 0.5 + 0.5 * std::cos (3.14159265358979 * (f - f0) / (fMax - f0));
    }
    // harmoniques du triangle MS-10 : tanh (k * triangle) normalise, fondamental cale sur celui du triangle ideal, + harmonique 2 mesure
    void triShape()
    {
        if (! triC.empty()) return;
        std::vector<std::complex<double>> a ((size_t) kN);
        for (int k = 0; k < kN; ++k)
        {
            const double ph = (double) k / (double) kN, tr = 4.0 * std::fabs (ph - 0.5) - 1.0;
            a[(size_t) k] = std::tanh (kTriShape * tr);
        }
        fft (a);                                                       // a[n] = sum x e^{-2i pi n k / N}
        triC.assign ((size_t) kN / 2, std::complex<double> (0.0, 0.0));
        const double pi = 3.14159265358979, g = (8.0 / (pi * pi)) / std::abs (a[1]) ;
        for (int n = 1; n < kN / 2; ++n) triC[(size_t) n] = a[(size_t) n] * g;               // x = (2/N) sum |a_n| cos (n th + arg a_n) : meme convention que ifft
        triC[2] += std::polar ((8.0 / (pi * pi)) * std::pow (10.0, kTriH2Db / 20.0), kTriH2Phase);
    }
    static void fft (std::vector<std::complex<double>>& a)        // directe : conj (ifft (conj))
    {
        for (auto& v : a) v = std::conj (v);
        ifft (a);
        for (auto& v : a) v = std::conj (v);
    }
    // x[k] = sum_n X[n] e^{+2i pi n k / N} (radix 2) ; avec X[n] pour n > 0 seulement, la partie reelle donne sum |X| cos (n th + arg X)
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
