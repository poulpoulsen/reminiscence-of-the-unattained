// ============================================================================
// test_partita_core.cpp – Test der Partita-Engine (ohne Rack)
//
// Bauen und starten (aus dem Plugin-Ordner):
//   g++ -std=c++11 -O2 -I src tests/test_partita_core.cpp -o /tmp/test_partita && /tmp/test_partita
//
// Prueft:
//  1. Digitaler Frequenzgang aller 13 Pfade gegen den analogen Sollwert
//     (Python-Knotenanalyse, tests/partita_reference.h) bei 48, 96 und 192 kHz
//  2. Lage und Hoehe der Bandspitzen (Nennfrequenz, gleiche Pegel am SUM)
//  3. Zeitbereich: Sinus durch process() stimmt mit dem berechneten Frequenzgang
//  4. ODD + EVEN = SUM, Regler 0 = Stille, Einzelausgaenge unabhaengig vom Regler
//  5. CV-Kennlinie
//  6. Huellkurvenfolger: Pegel, 6 dB/V, Stille, Abfallzeit
//  7. Stabilitaet: Impuls klingt ab, keine NaN
//  8. Bandbreite (SVF): Faktor 1 = alter Biquad, Spitzenpegel je Modus,
//     -3-dB-Breite, Spitzenlage, Grenzen 1/8x..16x, Zufallsmodulation stabil
// ============================================================================
#include "PartitaCore.hpp"
#include "partita_reference.h"
#include <cassert>
#include <cstdio>
#include <cmath>
#include <vector>

using namespace partita;

static int fehler = 0;
#define PRUEFE(bed, ...) do { if (!(bed)) { std::printf("FEHLER: " __VA_ARGS__); std::printf("\n"); fehler++; } } while (0)

static double db(std::complex<double> h) { return 20.0 * std::log10(std::abs(h) + 1e-30); }
static const char* PFAD[13] = {"A","B","C","D","E","F","G","H","I","J","SUM","ODD","EVEN"};

// Toleranz fuer den Vergleich mit dem analogen Sollwert. Die bilineare
// Transformation staucht die Frequenzachse zur Nyquistgrenze hin; die
// Abweichung waechst deshalb mit f/fs.
// An steilen Flanken (Hochpass J: 18 dB/Oktave) wirkt sich die kleine
// Frequenzverschiebung staerker auf den Pegel aus.
// Oberhalb 0,2*fs wird nur berichtet, nicht geprueft.
static double toleranz(double f, double fs) {
    double r = f / fs;
    if (r < 0.02) return 0.25;        // bei 48 kHz bis 960 Hz
    if (r < 0.05) return 0.75;        // bis 2,4 kHz
    if (r < 0.1)  return 1.0;         // bis 4,8 kHz
    return 2.0;                       // bis 9,6 kHz
}

static void testFrequenzgang(double fs) {
    PartitaCoefs c; c.design(fs);
    double maxAbw = 0; int maxP = 0; double maxF = 0;
    double hfAbw = 0; int hfP = 0; double hfF = 0;
    for (int p = 0; p < 13; p++) {
        for (int i = 0; i < REF_NUM_F; i++) {
            double f = REF_F[i];
            if (f > 0.2 * fs) {
                double abw = std::fabs(db(c.response(p, f)) - REF_DB[p][i]);
                if (REF_DB[p][i] > -20.0 && abw > hfAbw) { hfAbw = abw; hfP = p; hfF = f; }
                continue;
            }
            double soll = REF_DB[p][i];
            if (soll < -40.0) continue;           // tiefe Sperrbereiche: nur grob relevant
            double ist = db(c.response(p, f));
            double abw = std::fabs(ist - soll);
            if (abw > maxAbw) { maxAbw = abw; maxP = p; maxF = f; }
            PRUEFE(abw <= toleranz(f, fs), "fs=%g Pfad %s f=%g: ist %.3f dB, soll %.3f dB",
                   fs, PFAD[p], f, ist, soll);
        }
    }
    std::printf("  fs=%6.0f Hz: bis 0,2 fs max. %.3f dB (Pfad %s bei %g Hz)", fs, maxAbw, PFAD[maxP], maxF);
    if (hfAbw > 0) std::printf("; darueber (Pegel > -20 dB) %.2f dB (%s bei %g Hz)", hfAbw, PFAD[hfP], hfF);
    std::printf("\n");
}

static void testSpitzen(double fs) {
    PartitaCoefs c; c.design(fs);
    for (int b = BAND_B; b <= BAND_I; b++) {
        double f0 = NOMINAL_HZ[b], bestF = 0, bestDb = -1e9;
        for (double f = f0 * 0.8; f < f0 * 1.25; f *= 1.0002) {
            // Pegel am SUM, nur dieses Band
            double g = db(c.bandResponse(b, f) * double(c.weight[b]));
            if (g > bestDb) { bestDb = g; bestF = f; }
        }
        // Ausgangsstufe bei f0: |56k/33k * 22k/33k| = 1,131 -> +1,07 dB
        bestDb += 20.0 * std::log10((56.0 / 33.0) * (22.0 / 33.0));
        PRUEFE(std::fabs(bestF / f0 - 1.0) < 0.003, "fs=%g Band %s: Spitze bei %.1f Hz statt %.0f Hz",
               fs, PFAD[b], bestF, f0);
        PRUEFE(std::fabs(bestDb - 2.97) < 0.05, "fs=%g Band %s: Spitze %.2f dB am SUM statt +2,97 dB",
               fs, PFAD[b], bestDb);
    }
}

// Sinus durch die Engine, Betrag und Phase per Korrelation messen
static std::complex<double> messeSinus(const PartitaCoefs& c, int pfad, double f, double fs) {
    PartitaCore<float> e; e.reset();
    float gain[NUM_BANDS]; for (int b = 0; b < NUM_BANDS; b++) gain[b] = 1.f;
    float out[NUM_BANDS], sum, odd, even;
    const int einschwing = int(fs * 1.0);                 // 1 s (Koppel-C ~10 Hz)
    const int perioden = 50;
    const int n = int(std::round(perioden * fs / f));
    double re = 0, im = 0;
    for (int i = 0; i < einschwing + n; i++) {
        double ph = 2.0 * M_PI_D() * f * i / fs;
        e.process(c, float(std::sin(ph)), gain, out, sum, odd, even);
        if (i >= einschwing) {
            double y = pfad < NUM_BANDS ? out[pfad] : (pfad == 10 ? sum : pfad == 11 ? odd : even);
            re += y * std::sin(ph); im += y * std::cos(ph);
        }
    }
    return std::complex<double>(2.0 * re / n, 2.0 * im / n);
}

static void testZeitbereich() {
    const double fs = 48000;
    PartitaCoefs c; c.design(fs);
    const int pfade[] = {0, 1, 4, 8, 9, 10, 11, 12};
    const double freqs[] = {100, 200, 700, 3200, 9000, 450, 1200, 2600};
    for (int k = 0; k < 8; k++) {
        double soll = db(c.response(pfade[k], freqs[k]));
        double ist = db(messeSinus(c, pfade[k], freqs[k], fs));
        PRUEFE(std::fabs(ist - soll) < 0.02, "Zeitbereich Pfad %s f=%g: %.4f dB statt %.4f dB",
               PFAD[pfade[k]], freqs[k], ist, soll);
    }
    std::printf("  Sinusmessung = berechneter Frequenzgang (8 Pfade)\n");
}

static void testSummenUndRegler() {
    const double fs = 48000;
    PartitaCoefs c; c.design(fs);
    PartitaCore<float> e1, e2; e1.reset(); e2.reset();
    float g1[NUM_BANDS], g0[NUM_BANDS];
    for (int b = 0; b < NUM_BANDS; b++) { g1[b] = 0.3f + 0.07f * b; g0[b] = 0.f; }
    float o1[NUM_BANDS], o2[NUM_BANDS], s1, d1, v1, s2, d2, v2;
    unsigned x = 12345; double maxS2 = 0, maxDiff = 0, maxBand = 0;
    for (int i = 0; i < 48000; i++) {
        x = x * 1664525u + 1013904223u;
        float in = 5.f * (float(x >> 8) / float(1 << 24) * 2.f - 1.f);   // Rauschen +-5 V
        e1.process(c, in, g1, o1, s1, d1, v1);
        e2.process(c, in, g0, o2, s2, d2, v2);
        maxDiff = std::fmax(maxDiff, std::fabs(double(s1) - (double(d1) + double(v1))));
        maxS2 = std::fmax(maxS2, std::fabs(double(s2)));
        for (int b = 0; b < NUM_BANDS; b++)
            maxBand = std::fmax(maxBand, std::fabs(double(o1[b]) - double(o2[b])));
        PRUEFE(std::isfinite(s1), "NaN/Inf im Ausgang");
        if (!std::isfinite(s1)) return;
    }
    PRUEFE(maxDiff < 1e-5, "ODD + EVEN != SUM (%.2e)", maxDiff);
    PRUEFE(maxS2 == 0.0, "Regler 0: SUM nicht still (%.2e)", maxS2);
    PRUEFE(maxBand == 0.0, "Einzelausgaenge haengen vom Regler ab (%.2e)", maxBand);
    std::printf("  ODD + EVEN = SUM, Regler 0 = Stille, Einzelausgaenge vor dem Regler\n");
}

static void testKennlinie() {
    PRUEFE(cvToGain(-1.f) == 0.f && cvToGain(0.f) == 0.f, "CV <= 0 V muss 0 ergeben");
    PRUEFE(cvToGain(10.f) == 1.f && cvToGain(12.f) == 1.f, "CV >= 10 V muss 1 ergeben");
    double d9 = 20 * std::log10(cvToGain(9.f)), d5 = 20 * std::log10(cvToGain(5.f));
    PRUEFE(std::fabs(d9 + 6.02) < 0.02, "9 V: %.3f dB statt -6,02 dB", d9);
    PRUEFE(std::fabs(d5 + 30.37) < 0.05, "5 V: %.3f dB statt -30,37 dB", d5);   // reine 6 dB/V: -30,1
    float last = 0.f;
    for (float v = 0.f; v <= 10.f; v += 0.01f) {
        PRUEFE(cvToGain(v) >= last, "Kennlinie nicht monoton bei %.2f V", v);
        last = cvToGain(v);
    }
    std::printf("  CV-Kennlinie: 9 V = %.2f dB, 5 V = %.2f dB, 1 V = %.1f dB\n",
                d9, d5, 20 * std::log10(cvToGain(1.f)));
}

static void testImpuls(double fs) {
    PartitaCoefs c; c.design(fs);
    PartitaCore<float> e; e.reset();
    float g[NUM_BANDS]; for (int b = 0; b < NUM_BANDS; b++) g[b] = 1.f;
    float o[NUM_BANDS], s, d, v;
    double spaet = 0;
    for (int i = 0; i < int(fs * 3); i++) {
        e.process(c, i == 0 ? 10.f : 0.f, g, o, s, d, v);
        if (i > int(fs * 2.5)) spaet = std::fmax(spaet, std::fabs(double(s)));
    }
    PRUEFE(std::isfinite(s) && spaet < 1e-4, "fs=%g: Impuls klingt nicht ab (%.2e)", fs, spaet);
}


// Huellkurvenfolger: Pegel, Kennlinie, Stille, Abfallzeit
static double folgerMittel(const PartitaCoefs& c, const FollowerCoefs& fc, int band,
                           double f, double amp, double fs, double dauer = 1.0) {
    PartitaCore<float> e; e.reset();
    PartitaFollower<float> fo; fo.reset();
    float g[NUM_BANDS], o[NUM_BANDS], cv[NUM_BANDS], s, d, v;
    for (int b = 0; b < NUM_BANDS; b++) g[b] = 1.f;
    const int n = int(fs * dauer); double acc = 0; int k = 0;
    for (int i = 0; i < n; i++) {
        e.process(c, float(amp * std::sin(2.0 * M_PI_D() * f * i / fs)), g, o, s, d, v);
        fo.process(fc, o, cv);
        if (i > n / 2) { acc += cv[band]; k++; }
    }
    return acc / k;
}

static void testFolger() {
    const double fs = 48000;
    PartitaCoefs c; c.design(fs);
    FollowerCoefs fc; fc.design(c, fs, 0.005, 0.1);       // Vorschlag: 5 ms / 100 ms
    for (int b = 0; b < NUM_BANDS; b++) {
        double fRef = (b == BAND_A) ? 60.0 : (b == BAND_J) ? 10000.0 : NOMINAL_HZ[b];
        double v0 = folgerMittel(c, fc, b, fRef, 5.0, fs);
        double v6 = folgerMittel(c, fc, b, fRef, 2.5, fs);        // -6 dB
        PRUEFE(v0 > 9.3 && v0 < 10.0, "Folger %s: Vollaussteuerung %.2f V statt knapp 10 V", PFAD[b], v0);
        PRUEFE(std::fabs((v0 - v6) - 1.0) < 0.05, "Folger %s: -6 dB ergibt %.2f V Differenz statt 1 V",
               PFAD[b], v0 - v6);
        if (b == BAND_B || b == BAND_F)
            std::printf("  Band %s: 10 Vss -> %.2f V, 5 Vss -> %.2f V\n", PFAD[b], v0, v6);
    }
    // weiter unten: -30 dB -> ca. 5 V
    double v30 = folgerMittel(c, fc, BAND_F, 1000.0, 5.0 * std::pow(10.0, -30.0 / 20.0), fs);
    double vFull = folgerMittel(c, fc, BAND_F, 1000.0, 5.0, fs);
    PRUEFE(std::fabs((vFull - v30) - 30.0 / 6.0206) < 0.1, "Folger: -30 dB ergibt %.2f V Differenz", vFull - v30);
    // Stille -> 0 V
    PRUEFE(folgerMittel(c, fc, BAND_D, 500.0, 0.0, fs) == 0.0, "Folger: Stille ergibt nicht 0 V");
    // Abfall: nach Abschalten faellt die Huellkurve mit 100 ms Zeitkonstante
    {
        PartitaCore<float> e; e.reset(); PartitaFollower<float> fo; fo.reset();
        float g[NUM_BANDS], o[NUM_BANDS], cv[NUM_BANDS], s, d, v;
        for (int b = 0; b < NUM_BANDS; b++) g[b] = 1.f;
        const int an = int(fs * 0.5), ab = int(fs * 0.1);
        float vAn = 0, vAb = 0;
        for (int i = 0; i < an + ab; i++) {
            float x = i < an ? float(5.0 * std::sin(2.0 * M_PI_D() * 1000.0 * i / fs)) : 0.f;
            e.process(c, x, g, o, s, d, v); fo.process(fc, o, cv);
            if (i == an - 1) vAn = cv[BAND_F];
            if (i == an + ab - 1) vAb = cv[BAND_F];
        }
        // 100 ms = eine Zeitkonstante -> Faktor 1/e = -8,7 dB -> ca. 1,44 V weniger
        PRUEFE(std::fabs((vAn - vAb) - 1.44) < 0.25, "Folger Abfall nach 100 ms: %.2f V statt ~1,44 V", vAn - vAb);
        std::printf("  Abfall nach 100 ms: %.2f V (erwartet ~1,44 V)\n", vAn - vAb);
    }
}

// ----------------------------------------------------------------------------
// 8. Bandbreite (SVF): Gleichheit bei Originalguete, Pegel, Breite, Grenzen,
//    Stabilitaet bei schneller Modulation
// ----------------------------------------------------------------------------
static double spitze(const PartitaCoefs& c, int b, double oct, double pe, double* fPeak = nullptr) {
    double best = 0, bestF = 0, f0 = NOMINAL_HZ[b];
    for (double f = f0 * 0.5; f < f0 * 2.0; f *= 1.0005) {
        double a = std::abs(c.bandResponse(b, f, oct, pe));
        if (a > best) { best = a; bestF = f; }
    }
    if (fPeak) *fPeak = bestF;
    return 20.0 * std::log10(best);
}

// -3-dB-Breite um die Spitze (Verhaeltnis oben/unten in Oktaven)
static double breiteOkt(const PartitaCoefs& c, int b, double oct) {
    double fP; double pk = spitze(c, b, oct, 0.5, &fP);
    double lo = fP, hi = fP;
    while (20.0 * std::log10(std::abs(c.bandResponse(b, lo, oct, 0.5))) > pk - 3.0103 && lo > 5) lo /= 1.0005;
    while (20.0 * std::log10(std::abs(c.bandResponse(b, hi, oct, 0.5))) > pk - 3.0103 && hi < 20000) hi *= 1.0005;
    return std::log2(hi / lo);
}

static void testBandbreite() {
    const double tabQ[8] = {4.52, 5.39, 5.94, 5.42, 5.99, 5.22, 6.95, 3.72};   // Tab. II
    for (double fs : {44100.0, 48000.0, 96000.0, 192000.0}) {
        PartitaCoefs c; c.design(fs);
        // a) SVF bei Faktor 1 = alter Biquad (Frequenzgang)
        double maxAbw = 0;
        for (int b = BAND_B; b <= BAND_I; b++)
            for (double f = 20; f < 0.45 * fs; f *= 1.01) {
                std::complex<double> h1 = c.bandResponse(b, f), h0 = c.bandResponse(b, f, 0, 0.5, true);
                maxAbw = std::fmax(maxAbw, std::abs(h1 - h0) / std::fmax(std::abs(h0), 1e-9));
            }
        // Rest = Rundung der float-Biquad-Koeffizienten (bei 192 kHz ca. 0,03 dB)
        PRUEFE(maxAbw < 5e-3, "fs=%g: SVF weicht vom Biquad ab (rel. %.2e)", fs, maxAbw);
        if (fs == 48000.0) std::printf("  Faktor 1: SVF = Biquad (rel. Abweichung %.1e)\n", maxAbw);
    }
    const double fs = 48000;
    PartitaCoefs c; c.design(fs);
    // b) Zeitbereich: SVF (fest und variabel mit k0) gegen Biquad, Rauschen
    {
        // relativ je Band; Rest = float-Rundung (ca. -75 dB). Der Biquad-Anteil
        // allein hat einen grossen
        // Vorfaktor, den der Teil 1. Ordnung wieder ausgleicht)
        double maxD = 0, maxV = 0;
        for (int b = BAND_B; b <= BAND_I; b++) {
            double bD = 0, bV = 0, maxY = 0;
            Biquad<float> bq; SvfBandpass<float> s1, s2;
            unsigned x = 777;
            for (int i = 0; i < 48000; i++) {
                x = x * 1664525u + 1013904223u;
                float in = 5.f * (float(x >> 8) / float(1 << 24) * 2.f - 1.f);
                float y0 = bq.process(c.band2[b], in);
                float y1 = s1.processFixed(c.svfA1[b], c.svfA2[b], c.svfA3[b], in) * c.svfGain[b];
                float y2 = s2.process(c.svfG[b], c.svfK0[b], in) * c.svfGain[b];
                bD = std::fmax(bD, std::fabs(double(y1) - y0));
                bV = std::fmax(bV, std::fabs(double(y2) - y1));
                maxY = std::fmax(maxY, std::fabs(double(y0)));
            }
            maxD = std::fmax(maxD, bD / maxY);
            maxV = std::fmax(maxV, bV / maxY);
        }
        PRUEFE(maxD < 5e-4, "Zeitbereich SVF != Biquad (rel. %.2e)", maxD);
        PRUEFE(maxV < 5e-5, "SVF fest != SVF variabel mit k0 (rel. %.2e)", maxV);
        std::printf("  Zeitbereich (Rauschen): SVF - Biquad rel. %.1e, fest/variabel rel. %.1e\n", maxD, maxV);
    }
    // c) Guete-Anzeige gegen Tab. II
    for (int i = 0; i < 8; i++)
        PRUEFE(std::fabs(bandpassQ(i) / tabQ[i] - 1.0) < 0.03, "Band %s: Q %.2f statt %.2f",
               PFAD[i + 1], bandpassQ(i), tabQ[i]);
    std::printf("  Q (Biquad-Anteil): B %.2f, F %.2f, H %.2f, I %.2f\n",
                bandpassQ(0), bandpassQ(4), bandpassQ(6), bandpassQ(7));
    // d) Spitzenpegel je Modus bei doppelter Guete, Spitzenlage, Breite
    double maxShift = 0;
    for (int b = BAND_B; b <= BAND_I; b++) {
        const double p0 = spitze(c, b, 0, 0.5);
        const double pc = spitze(c, b, 1, 0.0) - p0, pm = spitze(c, b, 1, 0.5) - p0, pp = spitze(c, b, 1, 1.0) - p0;
        PRUEFE(std::fabs(pc) < 0.3 && std::fabs(pm - 3.01) < 0.3 && std::fabs(pp - 6.02) < 0.3,
               "Band %s: Spitze bei 2x: konstant %+.2f, Mitte %+.2f, prop. %+.2f dB", PFAD[b], pc, pm, pp);
        for (double oct : {-2.0, -1.0, 1.0, 3.0, 4.0}) {
            double fP; spitze(c, b, oct, 0.5, &fP);
            maxShift = std::fmax(maxShift, std::fabs(fP / NOMINAL_HZ[b] - 1.0));
            if (oct >= -1.0)
                PRUEFE(std::fabs(fP / NOMINAL_HZ[b] - 1.0) < 0.05, "Band %s Faktor 2^%g: Spitze bei %.0f Hz",
                       PFAD[b], oct, fP);
        }
        if (b == BAND_F) {
            const double w0 = breiteOkt(c, b, 0), w1 = breiteOkt(c, b, 1), w3 = breiteOkt(c, b, 3), wm = breiteOkt(c, b, -2);
            std::printf("  Band F: Spitze bei 2x konstant %+.2f / Mitte %+.2f / prop. %+.2f dB\n", pc, pm, pp);
            std::printf("  Band F: -3-dB-Breite 1/4x %.3f, 1x %.3f, 2x %.3f, 8x %.3f Oktaven\n", wm, w0, w1, w3);
            PRUEFE(std::fabs(w1 / w0 - 0.5) < 0.03, "Band F: doppelte Guete -> Breite %.3f statt halb", w1 / w0);
            PRUEFE(std::fabs(w3 / w0 - 0.125) < 0.01, "Band F: 8x -> Breite %.3f statt 1/8", w3 / w0);
        }
    }
    std::printf("  Spitzenlage 1/4x..16x: max. %.1f %% neben der Nennfrequenz\n", 100.0 * maxShift);
    // e) Grenzen
    {
        float k1, s1, k2, s2;
        c.bandwidth(BAND_F, 9.f, 0.5f, k1, s1); c.bandwidth(BAND_F, BW_OCT_MAX, 0.5f, k2, s2);
        PRUEFE(k1 == k2 && s1 == s2, "Obergrenze 16x greift nicht");
        c.bandwidth(BAND_F, -9.f, 0.5f, k1, s1); c.bandwidth(BAND_F, BW_OCT_MIN, 0.5f, k2, s2);
        PRUEFE(k1 == k2 && s1 == s2, "Untergrenze 1/8x greift nicht");
        c.bandwidth(BAND_F, 0.f, 0.5f, k1, s1);
        PRUEFE(k1 == c.svfK0[BAND_F] && s1 == 1.f, "Faktor 1 != Originalguete");
    }
    // f) Stabilitaet: Guete springt jedes Sample zufaellig zwischen 1/8x und 16x
    for (double fsx : {44100.0, 192000.0}) {
        PartitaCoefs cx; cx.design(fsx);
        PartitaCore<float> e; e.reset();
        float g[NUM_BANDS], o[NUM_BANDS], kk[NUM_BANDS], sc[NUM_BANDS], s, d, v;
        for (int b = 0; b < NUM_BANDS; b++) { g[b] = 1.f; kk[b] = 1.f; sc[b] = 1.f; }
        unsigned x = 4242; double maxOut = 0, spaet = 0;
        const int n = int(fsx * 2);
        for (int i = 0; i < n; i++) {
            x = x * 1664525u + 1013904223u;
            float in = i < n / 2 ? 5.f * (float(x >> 8) / float(1 << 24) * 2.f - 1.f) : 0.f;
            for (int b = BAND_B; b <= BAND_I; b++) {
                x = x * 1664525u + 1013904223u;
                float oct = BW_OCT_MIN + (BW_OCT_MAX - BW_OCT_MIN) * float(x >> 8) / float(1 << 24);
                cx.bandwidth(b, oct, 1.f, kk[b], sc[b]);           // proportional = lautester Fall
            }
            e.process(cx, in, g, o, s, d, v, kk, sc);
            if (!std::isfinite(s)) break;
            maxOut = std::fmax(maxOut, std::fabs(double(s)));
            if (i > n - int(fsx * 0.2)) spaet = std::fmax(spaet, std::fabs(double(s)));
        }
        PRUEFE(std::isfinite(s) && maxOut < 500.0, "fs=%g: Modulation instabil (max %.1f V)", fsx, maxOut);
        PRUEFE(spaet < 1e-3, "fs=%g: klingt nach Modulation nicht ab (%.2e)", fsx, spaet);
        std::printf("  fs=%6.0f: Zufallsmodulation 1/8x..16x stabil, Spitze %.1f V, klingt ab\n", fsx, maxOut);
    }
    // g) Nachklingen bei 16x: Band B (200 Hz) ist nach 0,5 s still
    {
        PartitaCore<float> e; e.reset();
        float g[NUM_BANDS], o[NUM_BANDS], kk[NUM_BANDS], sc[NUM_BANDS], s, d, v;
        for (int b = 0; b < NUM_BANDS; b++) { g[b] = 1.f; c.bandwidth(b < BAND_B || b > BAND_I ? BAND_B : b, 4.f, 0.5f, kk[b], sc[b]); }
        double spaet = 0;
        for (int i = 0; i < int(fs * 1.5); i++) {
            e.process(c, i == 0 ? 10.f : 0.f, g, o, s, d, v, kk, sc);
            if (i > int(fs * 1.0)) spaet = std::fmax(spaet, std::fabs(double(o[BAND_B])));
        }
        PRUEFE(spaet < 1e-4, "16x: Band B klingt nach 1 s noch (%.2e)", spaet);
    }
}

int main() {
    std::printf("Partita-Engine – Test\n");
    std::printf("1. Frequenzgang gegen analogen Sollwert\n");
    for (double fs : {44100.0, 48000.0, 96000.0, 192000.0}) testFrequenzgang(fs);
    std::printf("2. Bandspitzen (Nennfrequenz, +2,97 dB am SUM)\n");
    for (double fs : {44100.0, 48000.0, 96000.0, 192000.0}) testSpitzen(fs);
    std::printf("3. Zeitbereich\n");   testZeitbereich();
    std::printf("4. Summen und Regler\n"); testSummenUndRegler();
    std::printf("5. CV-Kennlinie\n");  testKennlinie();
    std::printf("6. Huellkurvenfolger\n"); testFolger();
    std::printf("7. Stabilitaet\n");
    for (double fs : {44100.0, 48000.0, 96000.0, 192000.0}) testImpuls(fs);
    std::printf("8. Bandbreite\n"); testBandbreite();
    std::printf(fehler ? "\n%d FEHLER\n" : "\nAlle Tests bestanden.\n", fehler);
    return fehler ? 1 : 0;
}
