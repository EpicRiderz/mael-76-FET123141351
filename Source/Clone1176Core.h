// Framework-independent DSP core. Port of model.py / model3.py (simulate3):
//   u = HPF(x) * inGain * k0
//   s = gain cell in a feedback topology, detector states v (fast) and w (slow)
//   y = s * outGain
// Stereo is linked: the detector sees max(|uL|, |uR|) and both channels get the same gain.
#pragma once
#include <algorithm>
#include <cmath>
#include "ModelData.h"

namespace clone1176 {

constexpr double kPi = 3.14159265358979323846;

// Linear interpolation of a 41-point knob taper (position 0..1 -> dB).
inline double taperDb(const double* tab, double pos)
{
    pos = std::min(1.0, std::max(0.0, pos));
    const double q = pos * 40.0;
    const int i = std::min(39, (int) q);
    const double f = q - i;
    return tab[i] + f * (tab[i + 1] - tab[i]);
}

class Core
{
public:
    void prepare(double sampleRate)
    {
        sr = sampleRate;
        designHpf();
        setRatio(ratioIdx);
        setTimes(attackKnob, releaseKnob);
        reset();
    }

    void reset()
    {
        v = w = 0.0;
        for (auto& c : hpf)
            for (Hpf* h : {&c.s2, &c.s1a, &c.s1b}) h->z1 = h->z2 = 0.0;
        grDb = 0.0;
    }

    void setRatio(int idx)
    {
        ratioIdx = std::min(4, std::max(0, idx));
        fit = &kFits[ratioIdx];
        k0 = std::pow(10.0, fit->g0Db / 20.0);
        k1 = kcoef(fit->tc1);
        k2 = kcoef(fit->tc2);
        ks = kcoef(fit->ts);
        setTimes(attackKnob, releaseKnob);
    }

    // Knobs run 1..7 (continuous); time constants are interpolated in the log domain.
    void setTimes(double attack, double release)
    {
        attackKnob = attack;
        releaseKnob = release;
        ka = kcoef(interpTau(fit->ta, attack));
        kr = kcoef(interpTau(fit->tr, release));
    }

    double lastGrDb() const { return grDb; }

    // Process one frame. nch is 1 or 2. Returns gain reduction in dB.
    double processFrame(double* x, int nch, double inGain, double outGain)
    {
        double u[2];
        for (int c = 0; c < nch; ++c)
            u[c] = hpfProcess(c, x[c]) * inGain * k0;

        double au = std::fabs(u[0]);
        if (nch > 1) au = std::max(au, std::fabs(u[1]));

        const double T = fit->T, emax = fit->emax, cmax = fit->cmax, alpha = fit->alpha;
        const double cw = alpha * w;
        double gr = grTable(v + cw);
        double a = au * dbToLin(-gr);
        double e = std::min(a - T, emax);
        if (e > v)
        {
            // Feedback loop solved without unit delay: bisection on the attacking sample.
            double lo = T + v, hi = a;
            for (int i = 0; i < 24; ++i)
            {
                const double mid = 0.5 * (lo + hi);
                const double em = std::min(mid - T, emax);
                const double vv = v + ka * (em - v);
                if (mid - au * dbToLin(-grTable(vv + cw)) > 0.0) hi = mid; else lo = mid;
            }
            a = 0.5 * (lo + hi);
            e = std::min(a - T, emax);
            v += ka * (e - v);
            gr = grTable(v + cw);
        }
        (void) cmax;

        const double g = au > 1e-30 ? a / au : dbToLin(-gr);
        for (int c = 0; c < nch; ++c)
            x[c] = u[c] * g * outGain;

        const double dv = kr * v + k1 * (v - w);
        w += k2 * (v - w) - ks * w;
        v -= dv;
        if (v < 1e-18) v = 0.0;      // avoid denormals
        if (w < 1e-18) w = 0.0;

        grDb = gr;
        return gr;
    }

private:
    struct Hpf { double b0, b1, b2, a1, a2, z1 = 0, z2 = 0; };

    double sr = 48000.0;
    int ratioIdx = 0;
    const RatioFit* fit = &kFits[0];
    double attackKnob = 4.0, releaseKnob = 4.0;
    double k0 = 1.0, k1 = 0, k2 = 0, ks = 0, ka = 0, kr = 0;
    double v = 0.0, w = 0.0, grDb = 0.0;

    // 2nd-order section + two 1st-order sections, per channel. Bilinear transform, no prewarp
    // (matches scipy.signal.bilinear_zpk as used by model.hpf_sos).
    struct Chan { Hpf s2, s1a, s1b; };
    Chan hpf[2];
    Chan hpfCoefs;

    double kcoef(double tau) const { return 1.0 - std::exp(-1.0 / (tau * sr)); }
    static double dbToLin(double d) { return std::exp(d * 0.11512925464970229); }

    static double interpTau(const double* t, double knob)
    {
        knob = std::min(7.0, std::max(1.0, knob));
        const double q = knob - 1.0;
        const int i = std::min(5, (int) q);
        const double f = q - i;
        return std::exp(std::log(t[i]) + f * (std::log(t[i + 1]) - std::log(t[i])));
    }

    double grTable(double c) const
    {
        if (c <= 0.0) return 0.0;
        const double* tab = fit->tab;
        constexpr int n = 32;
        const double q = c / fit->cmax * (n - 1);
        if (q >= n - 1)
        {
            const int m = n / 4;
            const double slope = (tab[n - 1] - tab[n - 1 - m]) / m;
            return tab[n - 1] + slope * (q - (n - 1));
        }
        const int i = (int) q;
        const double f = q - i;
        return tab[i] + f * (tab[i + 1] - tab[i]);
    }

    void designHpf()
    {
        const double K = 2.0 * sr;
        const double f0 = kHpf[0], Q = kHpf[1];
        const double w0 = 2.0 * kPi * f0;
        const double A = K * K, B = K * w0 / Q, C = w0 * w0;
        const double a0 = A + B + C;
        Hpf s2{A / a0, -2.0 * A / a0, A / a0, 2.0 * (C - A) / a0, (A - B + C) / a0};
        auto first = [&](double f) {
            const double wc = 2.0 * kPi * f;
            const double b = K / (K + wc);
            return Hpf{b, -b, 0.0, (wc - K) / (K + wc), 0.0};
        };
        hpfCoefs = {s2, first(kHpf[2]), first(kHpf[3])};
        for (auto& c : hpf) c = hpfCoefs;
    }

    static double run(Hpf& h, double x)
    {
        const double y = h.b0 * x + h.z1;
        h.z1 = h.b1 * x - h.a1 * y + h.z2;
        h.z2 = h.b2 * x - h.a2 * y;
        return y;
    }

    double hpfProcess(int c, double x)
    {
        return run(hpf[c].s1b, run(hpf[c].s1a, run(hpf[c].s2, x)));
    }
};

} // namespace clone1176
