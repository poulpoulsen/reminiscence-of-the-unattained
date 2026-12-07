#pragma once
// ============================================================================
// PartitaCore.hpp – Engine der 10-Band-Filterbank "Partita"
//
// Rack-frei (nur Standardbibliothek), C++11. Template ueber den Signaltyp T:
// float fuer Tests, rack::simd::float_4 fuer 4 Kanaele gleichzeitig im Modul.
//
// Modell ("vereinfacht", Entscheidung 2026-12-07):
//  - jedes Band wird unabhaengig gerechnet, die Busabgriffe sind ideal
//    (keine Belastung durch die Nachbarbaender)
//  - alle Uebertragungsfunktionen werden aus den Bauteilwerten des
//    Originalplans berechnet und bilinear (mit Prewarping) diskretisiert
//  - Polaritaet und Pegel wie im Original; ODD + EVEN = SUM
//
// Signalfluss:
//   IN -> Eingangsstufe (-39k/33k, Koppel-C 0,47u)
//      -> linke Spalte:  Tiefpass A, Bandpaesse B D F H
//      -> Inverter (-1) -> rechte Spalte: Bandpaesse C E G I, Hochpass J
//   Busabgriffe (ideal): 3k3/150R/330R -> P = 480/3780 (B, I), Q = 330/3780 (Rest)
//   Ausgangsstufe: Summierwiderstand 33k (B, H: 39k) -> 56k (invertierend)
//                  -> Koppel-C 0,47u/33k -> 22k (invertierend)
//
// Die 100p-Kondensatoren parallel zu den Rueckkopplungswiderstaenden ergeben
// Tiefpaesse 1. Ordnung bei 28-72 kHz (Hoehenabfall ca. 2 dB bei 15 kHz am SUM).
// Liegen sie zu nah an der Nyquistgrenze, wuerde die bilineare Transformation
// sie auf 15-18 kHz falten; dann wird stattdessen ein Einpol-Tiefpass benutzt,
// dessen Betrag bei 0,25 fs mit dem analogen uebereinstimmt (hfPole()).
// ============================================================================

#include <cmath>
#include <complex>

namespace partita {

enum Band { BAND_A, BAND_B, BAND_C, BAND_D, BAND_E, BAND_F, BAND_G, BAND_H,
            BAND_I, BAND_J, NUM_BANDS };

// Nennfrequenzen (Panelbeschriftung); A und J sind Tief- bzw. Hochpass
static const float NOMINAL_HZ[NUM_BANDS] = {
    100.f, 200.f, 350.f, 500.f, 700.f, 1000.f, 1400.f, 2000.f, 3200.f, 7000.f };

// ODD = A C E G I, EVEN = B D F H J
inline bool isOdd(int band) { return (band % 2) == 0; }

// ----------------------------------------------------------------------------
// CV-Kennlinie: 0..10 V -> 0..1, exponentiell mit 6 dB pro Volt.
// 10 V = 1 (0 dB), 9 V = -6 dB, ... Genau 0 bei 0 V (die Kurve wird so
// verschoben, dass sie bei 0 V auf null endet; oberhalb ~1 V praktisch
// reine 6-dB/V-Kennlinie, bei 0 V ca. -60 dB -> aus).
// ----------------------------------------------------------------------------
inline float cvToGain(float volts) {
    if (volts <= 0.f) return 0.f;
    if (volts >= 10.f) return 1.f;
    const float floor = 1.f / 1024.f;                 // 2^-10 = -60,2 dB
    return (std::exp2(volts - 10.f) - floor) / (1.f - floor);
}

// ----------------------------------------------------------------------------
// Koeffizienten (in double entworfen, als float gespeichert)
// ----------------------------------------------------------------------------
struct Coef2 { float b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0; };
struct Coef1 { float b0 = 1, b1 = 0, a1 = 0; };

// Bilineare Transformation 2. Ordnung:
// H(s) = (n2 s^2 + n1 s + n0) / (d2 s^2 + d1 s + d0),  s = K (1 - z^-1)/(1 + z^-1)
inline Coef2 bilinear2(double n2, double n1, double n0,
                       double d2, double d1, double d0, double K) {
    const double K2 = K * K;
    const double A0 = d2 * K2 + d1 * K + d0;
    Coef2 c;
    c.b0 = float((n2 * K2 + n1 * K + n0) / A0);
    c.b1 = float(2.0 * (n0 - n2 * K2) / A0);
    c.b2 = float((n2 * K2 - n1 * K + n0) / A0);
    c.a1 = float(2.0 * (d0 - d2 * K2) / A0);
    c.a2 = float((d2 * K2 - d1 * K + d0) / A0);
    return c;
}

// Bilineare Transformation 1. Ordnung: H(s) = (n1 s + n0) / (d1 s + d0)
inline Coef1 bilinear1(double n1, double n0, double d1, double d0, double K) {
    const double A0 = d1 * K + d0;
    Coef1 c;
    c.b0 = float((n1 * K + n0) / A0);
    c.b1 = float((n0 - n1 * K) / A0);
    c.a1 = float((d0 - d1 * K) / A0);
    return c;
}

// (eigene Konstante, M_PI ist im C++-Standard nicht garantiert)
inline double M_PI_D() { return 3.14159265358979323846; }

// Prewarping: bei f_warp stimmt die digitale Frequenz exakt mit der analogen
inline double warpK(double fWarp, double fs) {
    const double fw = std::fmin(fWarp, 0.45 * fs);
    const double w = 2.0 * M_PI_D() * fw;
    return w / std::tan(w / (2.0 * fs));
}

// Tiefpass 1. Ordnung 1/(1 + s/wp) fuer hohe Polfrequenzen (siehe oben).
// fp < 0,3 fs: bilinear mit Prewarping auf fp.
// sonst: y = (1-a) x + a y1 mit |H| bei f_m = 0,25 fs gleich dem analogen Betrag.
inline Coef1 hfPole(double fp, double fs) {
    if (fp < 0.3 * fs)
        return bilinear1(0.0, 1.0, 1.0 / (2.0 * M_PI_D() * fp), 1.0, warpK(fp, fs));
    const double fm = 0.25 * fs;
    const double g2 = 1.0 / (1.0 + (fm / fp) * (fm / fp));     // analoger Betrag^2
    const double cw = std::cos(2.0 * M_PI_D() * fm / fs);
    const double p = 1.0 - g2 * cw, q = 1.0 - g2;
    const double a = (p - std::sqrt(p * p - q * q)) / q;       // kleinere Loesung, |a| < 1
    Coef1 c;
    c.b0 = float(1.0 - a); c.b1 = 0.f; c.a1 = float(-a);
    return c;
}

// Reelle Nullstelle von a3 s^3 + a2 s^2 + a1 s + a0 (a3 > 0, a0 > 0, alle
// Pole stabil -> reelle Nullstelle < 0). Bisektion, garantiert konvergent.
inline double realRootCubic(double a3, double a2, double a1, double a0) {
    double bound = 1.0 + std::fmax(std::fabs(a2 / a3),
                          std::fmax(std::fabs(a1 / a3), std::fabs(a0 / a3)));
    double lo = -bound, hi = 0.0;               // p(lo) < 0, p(0) = a0 > 0
    for (int i = 0; i < 200; i++) {
        double mid = 0.5 * (lo + hi);
        double p = ((a3 * mid + a2) * mid + a1) * mid + a0;
        if (p < 0.0) lo = mid; else hi = mid;
    }
    return 0.5 * (lo + hi);
}

// Analoges Filter 3. Ordnung, zerlegt in Biquad * 1. Ordnung:
//   H(s) = g * (n2 s^2 + n1 s + n0)/(q2 s^2 + q1 s + q0) * (m1 s + m0)/(s - r)
// Der Nenner a3 s^3 + a2 s^2 + a1 s + a0 wird an seiner reellen Nullstelle r
// abgespalten: = (s - r)(a3 s^2 + q1 s + q0).
struct Analog3 {
    double a3, a2, a1, a0;          // Nenner
    double n2, n1, n0;              // Zaehler-Anteil im Biquad
    double m1, m0;                  // Zaehler-Anteil in der 1. Ordnung
    double g;                       // Vorfaktor
};

inline void design3(const Analog3& an, double K, Coef2& c2, Coef1& c1) {
    const double r = realRootCubic(an.a3, an.a2, an.a1, an.a0);
    const double q2 = an.a3;
    const double q1 = an.a2 + an.a3 * r;
    const double q0 = an.a1 + q1 * r;
    c2 = bilinear2(an.g * an.n2, an.g * an.n1, an.g * an.n0, q2, q1, q0, K);
    c1 = bilinear1(an.m1, an.m0, 1.0, -r, K);
}

// ----------------------------------------------------------------------------
// Bauteilwerte (Originalplan, Abgleich nach Tabelle II der Referenzanalyse)
// Bandpass (Twin-T-Variante): R1 = 15k, C1 = C3 (Rueckkopplung / vom Bus),
// C2 in Serie zum invertierenden Eingang, R2 = Festwiderstand + 100k-Trimmer,
// R3 = 20k-Trimmer.
// ----------------------------------------------------------------------------
struct BandpassParts { double c13, c2, r2, r3, tap, rSum; bool rightColumn; };

static const double TAP_P = 480.0 / 3780.0;   // Abgriff ueber 150R + 330R
static const double TAP_Q = 330.0 / 3780.0;   // Abgriff ueber 330R

// Index 0..7 = Baender B..I
static const BandpassParts BP_PARTS[8] = {
    {47e-9,  10e-9,   93.0e3,  13.98e3, TAP_P, 39e3, false},  // B  200 Hz
    {22e-9,  4.7e-9,  136.6e3, 14.04e3, TAP_Q, 33e3, true },  // C  350 Hz
    {22e-9,  2.2e-9,  149.5e3, 13.15e3, TAP_Q, 33e3, false},  // D  500 Hz
    {10e-9,  1.5e-9,  242.0e3, 12.41e3, TAP_Q, 33e3, true },  // E  700 Hz
    {10e-9,  910e-12, 199.5e3, 12.75e3, TAP_Q, 33e3, false},  // F  1 kHz
    {4.7e-9, 910e-12, 209.8e3, 12.74e3, TAP_Q, 33e3, true },  // G  1,4 kHz
    {4.7e-9, 470e-12, 200.5e3, 13.4e3,  TAP_Q, 39e3, false},  // H  2 kHz
    {2.2e-9, 470e-12, 171.2e3, 11.3e3,  TAP_P, 33e3, true },  // I  3,2 kHz
};

// Bandpass: H(s) = -(b2 s^2 + b1 s) / (a3 s^3 + a2 s^2 + a1 s + 1)
inline Analog3 bandpassAnalog(const BandpassParts& p) {
    const double R1 = 15e3, R2 = p.r2, R3 = p.r3;
    const double C1 = p.c13, C2 = p.c2, C3 = p.c13;
    Analog3 an;
    an.a3 = R1 * R2 * R3 * C1 * C2 * C3;
    an.a2 = R1 * (R2 + R3) * C2 * C3;
    an.a1 = R1 * (C2 + C3);
    an.a0 = 1.0;
    const double b2 = R2 * R3 * C1 * C2 + R1 * R3 * C1 * (C2 + C3);
    const double b1 = (R2 + R3) * C2 + R3 * C1;
    // -(b2 s + b1) * s  ->  Biquad-Zaehler: s, 1. Ordnung: (b2 s + b1)
    an.n2 = 0.0; an.n1 = 1.0; an.n0 = 0.0;
    an.m1 = b2;  an.m0 = b1;
    an.g = -p.tap;                  // Vorzeichen des Abschnitts * Busabgriff
    return an;
}

// Tiefpass A: Sallen-Key 3. Ordnung, 3 x 56k, C 47n / 0,22u / 1n5, Folger
// H(s) = 1 / (1 + s(ta + 3tc) + s^2 2tc(ta + tb) + s^3 ta tb tc)
inline Analog3 lowpassAnalog() {
    const double R = 56e3;
    const double ta = R * 47e-9, tb = R * 0.22e-6, tc = R * 1.5e-9;
    Analog3 an;
    an.a3 = ta * tb * tc; an.a2 = 2.0 * tc * (ta + tb); an.a1 = ta + 3.0 * tc; an.a0 = 1.0;
    an.n2 = 0.0; an.n1 = 0.0; an.n0 = 1.0;
    an.m1 = 0.0; an.m0 = 1.0;
    an.g = 1.0;
    return an;
}

// Hochpass J: Sallen-Key 3. Ordnung, 3 x 2n2, R 6k8 / 1k5 / 220k, Folger
// H(s) = s^3 TaTbTc / (s^3 TaTbTc + s^2 (TbTc + 3TaTb) + s 2(Ta + Tb) + 1)
inline Analog3 highpassAnalog() {
    const double C = 2.2e-9;
    const double Ta = C * 6.8e3, Tb = C * 1.5e3, Tc = C * 220e3;
    Analog3 an;
    an.a3 = Ta * Tb * Tc; an.a2 = Tb * Tc + 3.0 * Ta * Tb; an.a1 = 2.0 * (Ta + Tb); an.a0 = 1.0;
    an.n2 = Ta * Tb * Tc; an.n1 = 0.0; an.n0 = 0.0;     // s^3 = s^2 * s
    an.m1 = 1.0; an.m0 = 0.0;
    an.g = 1.0;
    return an;
}

// ----------------------------------------------------------------------------
// Filterbausteine (transponierte Direktform II), Zustand im Signaltyp T
// ----------------------------------------------------------------------------
template <typename T>
struct Biquad {
    T z1 = 0.f, z2 = 0.f;
    inline T process(const Coef2& c, T x) {
        T y = x * c.b0 + z1;
        z1 = x * c.b1 - y * c.a1 + z2;
        z2 = x * c.b2 - y * c.a2;
        return y;
    }
    void reset() { z1 = 0.f; z2 = 0.f; }
};

template <typename T>
struct OnePole {
    T z1 = 0.f;
    inline T process(const Coef1& c, T x) {
        T y = x * c.b0 + z1;
        z1 = x * c.b1 - y * c.a1;
        return y;
    }
    void reset() { z1 = 0.f; }
};

// ----------------------------------------------------------------------------
// Koeffizientensatz (fuer alle Kanaele gleich, nur von der Abtastrate abhaengig)
// ----------------------------------------------------------------------------
struct PartitaCoefs {
    Coef1 inStage;                 // Eingangsstufe mit Koppel-C
    Coef1 inLp;                    // Eingangsstufe 39k||100p
    float inverter = -1.f;         // Inverter rechte Spalte
    Coef1 invLp;                   // Inverter 33k||100p
    Coef2 band2[NUM_BANDS];        // Biquad je Band
    Coef1 band1[NUM_BANDS];        // 1. Ordnung je Band
    float weight[NUM_BANDS];       // 33k / Summierwiderstand
    Coef1 outStage;                // 56k, Koppel-C 0,47u/33k, 22k
    Coef1 outLp;                   // 56k||100p und 22k||100p zusammengefasst
    double fs = 0.0;

    void design(double sampleRate) {
        fs = sampleRate;
        const double K1k = warpK(1000.0, fs);
        // Eingang: -(39k/33k) * s t1/(1 + s t1)
        {
            const double t1 = 33e3 * 0.47e-6;
            inStage = bilinear1(-(39.0 / 33.0) * t1, 0.0, t1, 1.0, K1k);
        }
        const double TWO_PI = 2.0 * M_PI_D();
        inLp = hfPole(1.0 / (TWO_PI * 39e3 * 100e-12), fs);          // 40,8 kHz
        invLp = hfPole(1.0 / (TWO_PI * 33e3 * 100e-12), fs);         // 48,2 kHz
        {
            // 28,4 kHz und 72,3 kHz -> ein Ersatzpol (1/f^2 addiert) = 26,4 kHz
            const double f1 = 1.0 / (TWO_PI * 56e3 * 100e-12), f2 = 1.0 / (TWO_PI * 22e3 * 100e-12);
            outLp = hfPole(1.0 / std::sqrt(1.0 / (f1 * f1) + 1.0 / (f2 * f2)), fs);
        }
        // Tief- und Hochpass
        design3(lowpassAnalog(), warpK(100.0, fs), band2[BAND_A], band1[BAND_A]);
        design3(highpassAnalog(), warpK(4000.0, fs), band2[BAND_J], band1[BAND_J]);
        weight[BAND_A] = 1.f;
        weight[BAND_J] = 1.f;
        // Bandpaesse
        for (int i = 0; i < 8; i++) {
            const int b = BAND_B + i;
            design3(bandpassAnalog(BP_PARTS[i]), warpK(NOMINAL_HZ[b], fs),
                    band2[b], band1[b]);
            weight[b] = float(33e3 / BP_PARTS[i].rSum);
        }
        // Ausgang: (-56k/33k) * s t37/(1 + s t37) * (-22k/33k)
        {
            const double t37 = 33e3 * 0.47e-6;
            outStage = bilinear1((56.0 / 33.0) * (22.0 / 33.0) * t37, 0.0, t37, 1.0, K1k);
        }
    }

    // --- Nur fuer Tests: digitaler Frequenzgang eines Pfads -----------------
    // path 0..9 = Einzelausgang A..J, 10 = SUM, 11 = ODD, 12 = EVEN (Regler = 1)
    static std::complex<double> h2(const Coef2& c, std::complex<double> zi) {
        return (double(c.b0) + double(c.b1) * zi + double(c.b2) * zi * zi) /
               (1.0 + double(c.a1) * zi + double(c.a2) * zi * zi);
    }
    static std::complex<double> h1(const Coef1& c, std::complex<double> zi) {
        return (double(c.b0) + double(c.b1) * zi) / (1.0 + double(c.a1) * zi);
    }
    std::complex<double> bandResponse(int b, double f) const {
        const std::complex<double> zi = std::polar(1.0, -2.0 * M_PI_D() * f / fs);
        std::complex<double> h = h1(inStage, zi) * h1(inLp, zi);
        const bool right = (b == BAND_J) || (b >= BAND_B && b <= BAND_I && BP_PARTS[b - 1].rightColumn);
        if (right) h *= double(inverter) * h1(invLp, zi);
        return h * h2(band2[b], zi) * h1(band1[b], zi);
    }
    std::complex<double> response(int path, double f) const {
        if (path < NUM_BANDS) return bandResponse(path, f);
        const std::complex<double> zi = std::polar(1.0, -2.0 * M_PI_D() * f / fs);
        std::complex<double> acc = 0.0;
        for (int b = 0; b < NUM_BANDS; b++) {
            if (path == 11 && !isOdd(b)) continue;
            if (path == 12 && isOdd(b)) continue;
            acc += double(weight[b]) * bandResponse(b, f);
        }
        return acc * h1(outStage, zi) * h1(outLp, zi);
    }
};

// ----------------------------------------------------------------------------
// Engine fuer einen Kanal (T = float) bzw. vier Kanaele (T = float_4)
// ----------------------------------------------------------------------------
template <typename T>
struct PartitaCore {
    OnePole<T> inStage, inLp, invLp;
    Biquad<T>  band2[NUM_BANDS];
    OnePole<T> band1[NUM_BANDS];
    OnePole<T> outOdd, outEven, outOddLp, outEvenLp;

    void reset() {
        inStage.reset(); inLp.reset(); invLp.reset();
        for (int b = 0; b < NUM_BANDS; b++) { band2[b].reset(); band1[b].reset(); }
        outOdd.reset(); outEven.reset(); outOddLp.reset(); outEvenLp.reset();
    }

    // in:      Eingangssignal (Volt)
    // gain:    Pegel je Band 0..1 (Regler * CV), wirkt nur auf SUM/ODD/EVEN
    // bandOut: Einzelausgaenge A..J (vor den Reglern, wie im Original)
    // SUM = ODD + EVEN
    inline void process(const PartitaCoefs& c, T in, const T* gain, T* bandOut,
                        T& sumOut, T& oddOut, T& evenOut) {
        const T left = inLp.process(c.inLp, inStage.process(c.inStage, in));
        const T right = invLp.process(c.invLp, left * c.inverter);
        T odd = 0.f, even = 0.f;
        for (int b = 0; b < NUM_BANDS; b++) {
            const bool isRight = (b == BAND_J) || (b == BAND_C) || (b == BAND_E) ||
                                 (b == BAND_G) || (b == BAND_I);
            T y = band2[b].process(c.band2[b], isRight ? right : left);
            y = band1[b].process(c.band1[b], y);
            bandOut[b] = y;
            const T w = y * gain[b] * c.weight[b];
            if (isOdd(b)) odd += w; else even += w;
        }
        oddOut = outOddLp.process(c.outLp, outOdd.process(c.outStage, odd));
        evenOut = outEvenLp.process(c.outLp, outEven.process(c.outStage, even));
        sumOut = oddOut + evenOut;
    }
};


// ----------------------------------------------------------------------------
// Huellkurvenfolger je Band (fuer den Expander)
//
// Gleichrichter + Glaettung mit getrennter Ansprech-/Abfallzeit (gemeinsam
// fuer alle Baender), Ausgang logarithmisch passend zum CV-Eingang:
//   V = 10 + log2(Huellkurve / Bezug)   -> 6,02 dB pro Volt, auf 0..10 V begrenzt
// Bezug je Band: Spitzenwert des Bandsignals bei einem Sinus mit 5 V Spitze
// (10 Vss) am Eingang in der Bandmitte (A: 60 Hz, J: 10 kHz). Damit ergibt
// ein voll ausgesteuertes Band knapp 10 V, und Folger -> CV-Eingang einer
// zweiten Partita gibt die Pegel richtig weiter (Spektraltransfer / Vocoder).
// Hinweis: Mit kurzer Ansprechzeit folgt die Huellkurve den Spitzen, mit
// langer eher dem Mittelwert (Sinus: 2/pi = -3,9 dB, also ca. 0,65 V weniger).
// ----------------------------------------------------------------------------
struct FollowerCoefs {
    float attack = 0.f, release = 0.f;      // Glaettungsfaktoren pro Sample
    float invRef[NUM_BANDS];                // 1 / Bezugspegel je Band

    void design(const PartitaCoefs& c, double fs, double attackSec, double releaseSec) {
        attack = float(1.0 - std::exp(-1.0 / (std::fmax(attackSec, 1e-5) * fs)));
        release = float(1.0 - std::exp(-1.0 / (std::fmax(releaseSec, 1e-5) * fs)));
        for (int b = 0; b < NUM_BANDS; b++) {
            const double fRef = (b == BAND_A) ? 60.0 : (b == BAND_J) ? 10000.0 : NOMINAL_HZ[b];
            const double ref = 5.0 * std::abs(c.bandResponse(b, fRef));
            invRef[b] = float(1.0 / ref);
        }
    }
    // Nur Zeiten neu setzen (Regler bewegt), Bezugspegel bleiben
    void setTimes(double fs, double attackSec, double releaseSec) {
        attack = float(1.0 - std::exp(-1.0 / (std::fmax(attackSec, 1e-5) * fs)));
        release = float(1.0 - std::exp(-1.0 / (std::fmax(releaseSec, 1e-5) * fs)));
    }
};

template <typename T>
struct PartitaFollower {
    T env[NUM_BANDS];

    void reset() { for (int b = 0; b < NUM_BANDS; b++) env[b] = 0.f; }

    // bandIn: Einzelausgaenge aus PartitaCore::process, cvOut: 0..10 V
    inline void process(const FollowerCoefs& c, const T* bandIn, T* cvOut) {
        using std::fabs; using std::fmax; using std::fmin; using std::log2;
        for (int b = 0; b < NUM_BANDS; b++) {
            const T x = fabs(bandIn[b]);
            const T d = x - env[b];
            // steigend: Ansprechzeit, fallend: Abfallzeit (ohne Verzweigung, SIMD-tauglich)
            env[b] = env[b] + fmax(d, T(0.f)) * c.attack + fmin(d, T(0.f)) * c.release;
            const T v = log2(fmax(env[b] * c.invRef[b], T(1e-6f))) + T(10.f);
            cvOut[b] = fmin(fmax(v, T(0.f)), T(10.f));
        }
    }
};

} // namespace partita
