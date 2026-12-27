// consolez_engine.h - Consolez: 9-voice classic rock, prog, shimmer & vintage keys organ engine.
//
// SPDX-License-Identifier: MIT
//
// Signal flow:
//   in L/R --+--------------------------------------------------> DRY VOL ----------------------------------+
//            +-> mono -> ConsoleBank (9 polyphonic drawbars + onset perc/chime + shimmer octave bus)        |
//                     -> Voice Voicing (Compact nasal formant, Tape Flute rolloff, Deep Swell LPF sweep,    |
//                        Space Reed solo reed formant + ring mod, Heavy Rock dual-bank overdrive)          |
//                     -> Voice Mod (Chorus / Rotary / Tremolo / 4-Stage Phaser / Tape Vibrato)              |
//                     -> Shimmer & Ambient 4-Line FDN Space (fed by octave-up shimmer bus on Shimmer voice) |
//                     -> Tone tilt -> ADAA Tube Drive -> BENT (Sag, Ghost, Flutter, Clock, Ring, Burn, Cap) |
//                     -> Wet-level governor -> ORGAN VOL -> Equal-power blend -> Level -> ceiling -> out
#pragma once

#include "consolez_bank.h"
#include "consolez_params.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>

namespace cns {

constexpr int kChunk = 16;

inline float clampf(float x, float lo, float hi) { return x < lo ? lo : (x > hi ? hi : x); }
inline float clean(float x) { return x > -8.0f && x < 8.0f ? x : (x >= 8.0f && x < 1.0e30f ? 8.0f : x <= -8.0f && x > -1.0e30f ? -8.0f : 0.0f); }
inline float fastSin(float x)
{
    x = x - 6.2831853f * std::floor(x * 0.15915494f + 0.5f);
    const float y = 1.2732395f * x - 0.4052847f * x * std::fabs(x);
    return 0.225f * (y * std::fabs(y) - y) + y;
}

struct Svf {
    float s1 = 0, s2 = 0, a1 = 1, a2 = 0, a3 = 0, k = 1;
    void set(float hz, float q, float fs)
    {
        const float g = std::tan(kPi * clampf(hz, 20.0f, 0.44f * fs) / fs);
        k = 1.0f / std::max(0.35f, q);
        a1 = 1.0f / (1.0f + g * (g + k)); a2 = g * a1; a3 = g * a2;
    }
    inline void tick(float x, float& lp, float& bp, float& hp)
    {
        const float v3 = x - s2, v1 = a1 * s1 + a2 * v3, v2 = s2 + a2 * s1 + a3 * v3;
        s1 = 2.0f * v1 - s1; s2 = 2.0f * v2 - s2;
        lp = v2; bp = v1; hp = x - k * v1 - v2;
    }
    inline float lp(float x) { float l, b, h; tick(x, l, b, h); return l; }
    inline float bp(float x) { float l, b, h; tick(x, l, b, h); return b; }
    void clear() { s1 = s2 = 0.0f; }
};

struct AdaaDrive {
    float x1 = 0.0f, f1 = 1.0f;
    void clear() { x1 = 0.0f; f1 = 1.0f; }
    inline float tick(float x)
    {
        const float f = std::sqrt(1.0f + x * x), d = x - x1;
        float y;
        if (std::fabs(d) > 1.0e-3f) y = (f - f1) / d;
        else { const float m = 0.5f * (x + x1); y = m / std::sqrt(1.0f + m * m); }
        x1 = x; f1 = f;
        return y;
    }
};

struct Phaser4 {
    float z[4] = {}, fb = 0.0f;
    void clear() { for (float& v : z) v = 0.0f; fb = 0.0f; }
    inline float tick(float x, float a, float res)
    {
        float y = x + fb * res;
        for (int i = 0; i < 4; ++i) { const float v = y - a * z[i]; y = a * v + z[i]; z[i] = v; }
        fb = clampf(y, -2.0f, 2.0f);
        return 0.58f * x + 0.58f * y;
    }
};

struct ShimmerHall {
    static constexpr int kMax = 4096;
    float d[4][kMax] = {};
    int len[4] = { 1237, 1621, 2053, 2591 };
    int p[4] = {};
    float lp[4] = {}, dcX[4] = {}, dcY[4] = {};
    float lfoPh = 0.0f;
    void prepare(float fs)
    {
        const float sc = fs / 44100.0f;
        static const int kBase[4] = { 1237, 1621, 2053, 2591 };
        for (int i = 0; i < 4; ++i) len[i] = std::min(kMax - 16, std::max(64, (int)(kBase[i] * sc)));
        clear();
    }
    void clear()
    {
        std::memset(d, 0, sizeof d);
        for (int i = 0; i < 4; ++i) { p[i] = 0; lp[i] = dcX[i] = dcY[i] = 0.0f; }
        lfoPh = 0.0f;
    }
    void tick(float xL, float xR, float fb, float damp, float fs, float& oL, float& oR)
    {
        lfoPh += 2.0f * kPi * 0.37f / fs; if (lfoPh > 2.0f * kPi) lfoPh -= 2.0f * kPi;
        const float mod = 4.5f * fastSin(lfoPh);
        float y[4];
        for (int i = 0; i < 4; ++i)
        {
            const float dl = (float)len[i] - 10.0f + (i & 1 ? mod : -mod);
            const float rp = (float)p[i] - dl + (float)kMax * 2.0f;
            const int ri = (int)rp; const float fr = rp - (float)ri;
            const float v = d[i][ri & (kMax - 1)] + fr * (d[i][(ri + 1) & (kMax - 1)] - d[i][ri & (kMax - 1)]);
            const float dc = v - dcX[i] + 0.996f * dcY[i]; dcX[i] = v; dcY[i] = dc;
            lp[i] += damp * (dc - lp[i]);
            y[i] = lp[i];
        }
        const float s0 = 0.5f * (y[0] + y[1] + y[2] + y[3]);
        const float s1 = 0.5f * (y[0] - y[1] + y[2] - y[3]);
        const float s2 = 0.5f * (y[0] + y[1] - y[2] - y[3]);
        const float s3 = 0.5f * (y[0] - y[1] - y[2] + y[3]);
        const float in[4] = { xL, xR, xL, xR }, m[4] = { s0, s1, s2, s3 };
        for (int i = 0; i < 4; ++i) { d[i][p[i]] = clampf(in[i] * 0.55f + m[i] * fb, -2.5f, 2.5f); p[i] = (p[i] + 1) & (kMax - 1); }
        oL = 0.55f * (y[0] + y[2]); oR = 0.55f * (y[1] + y[3]);
    }
};

struct Settings { float v[cnsp::kNumParams] = {}; };

class Engine {
public:
    Engine()
    {
        common_[0].build(44100.0);
        common_[1].build(48000.0);
        t_ = &common_[0];
        prepare(44100.0);
    }

    void prepare(double fs)
    {
        fs_ = (float)(fs > 8000.0 ? fs : 48000.0);
        if (std::fabs(fs - 44100.0) < 1.0) t_ = &common_[0];
        else if (std::fabs(fs - 48000.0) < 1.0) t_ = &common_[1];
        else { if (other_.fs != fs) other_.build(fs); t_ = &other_; }
        hall_.prepare(fs_);
        xover_.set(800.0f, 0.707f, fs_);
        compactBp_.set(1480.0f, 2.4f, fs_);
        reedBp_.set(1850.0f, 3.0f, fs_);
        fluteLp_.set(3400.0f, 0.75f, fs_);
        bassShelf_.set(160.0f, 0.75f, fs_);
        reset();
    }

    void reset()
    {
        bank_.clear();
        hall_.clear();
        phaserL_.clear(); phaserR_.clear();
        driveL_.clear(); driveR_.clear();
        xover_.clear(); compactBp_.clear(); reedBp_.clear(); fluteLp_.clear(); bassShelf_.clear(); sweepLp_.clear();
        std::memset(modBuf_, 0, sizeof modBuf_); std::memset(rotBuf_, 0, sizeof rotBuf_);
        modW_ = 0; modPh_ = hornPh_ = drumPh_ = ringPh_ = flutPh_ = 0.0f;
        toneLpL_ = toneLpR_ = 0.0f;
        inPow_ = wetPow_ = 0.0f; gov_ = 1.0f;
        engMix_ = set_.v[cnsp::kEngage] >= 0.5f ? 1.0f : 0.0f;
        first_ = true;
        holdClock_ = holdL_ = holdR_ = 0.0f;
        dcXL_ = dcYL_ = dcXR_ = dcYR_ = 0.0f;
    }

    void set(const Settings& s) { set_ = s; }

    void process(const float* inL, const float* inR, float* outL, float* outR, int n)
    {
        const bool eng = set_.v[cnsp::kEngage] >= 0.5f;
        if (first_) { engMix_ = eng ? 1.0f : 0.0f; first_ = false; }
        if (!eng && engMix_ <= 0.0f)
        {
            if (outL != inL) std::memmove(outL, inL, (size_t)n * sizeof(float));
            if (outR != inR) std::memmove(outR, inR, (size_t)n * sizeof(float));
            return;
        }
        for (int i = 0; i < n; i += kChunk)
        {
            const int m = std::min(kChunk, n - i);
            processChunk(inL + i, inR + i, outL + i, outR + i, m);
        }
    }

private:
    inline float readBuf(const float* b, float d) const
    {
        const float p = (float)modW_ - d + (float)kModLen * 2.0f;
        const int i = (int)p; const float f = p - (float)i;
        return b[i & (kModLen - 1)] + f * (b[(i + 1) & (kModLen - 1)] - b[i & (kModLen - 1)]);
    }

    void processChunk(const float* inL, const float* inR, float* outL, float* outR, int n)
    {
        const int voice = std::clamp((int)std::lround(set_.v[cnsp::kVoice]), 0, 8);
        const float dry = clampf(set_.v[cnsp::kDry] * 0.01f, 0.0f, 1.0f);
        const float orgLvl = clampf(set_.v[cnsp::kOrgan] * 0.01f, 0.0f, 1.0f);
        const float modP = clampf(set_.v[cnsp::kMod] * 0.01f, 0.0f, 1.0f);
        const float clickP = clampf(set_.v[cnsp::kClick] * 0.01f, 0.0f, 1.0f);
        const float tone = clampf(set_.v[cnsp::kTone] * 0.01f, 0.0f, 1.0f);
        const float drvP = clampf(set_.v[cnsp::kDrive] * 0.01f, 0.0f, 1.0f);
        const float spcP = clampf(set_.v[cnsp::kSpace] * 0.01f, 0.0f, 1.0f);
        const float attP = clampf(set_.v[cnsp::kAttack] * 0.01f, 0.0f, 1.0f);
        const float susP = clampf(set_.v[cnsp::kSustain] * 0.01f, 0.0f, 1.0f);
        const float spr = clampf(set_.v[cnsp::kSpread] * 0.01f, 0.0f, 1.0f);
        const float lvl = std::pow(10.0f, clampf(set_.v[cnsp::kLevel], -24.0f, 12.0f) * 0.05f);
        const bool bend = set_.v[cnsp::kBend] >= 0.5f;
        const float bSag = bend ? clampf(set_.v[cnsp::kBSag] * 0.01f, 0.0f, 1.0f) : 0.0f;
        const float bGhost = bend ? clampf(set_.v[cnsp::kBGhost] * 0.01f, 0.0f, 1.0f) : 0.0f;
        const float bFlut = bend ? clampf(set_.v[cnsp::kBFlutter] * 0.01f, 0.0f, 1.0f) : 0.0f;
        const float bClock = bend ? clampf(set_.v[cnsp::kBClock] * 0.01f, 0.0f, 1.0f) : 0.0f;
        const float bRing = bend ? clampf(set_.v[cnsp::kBRing] * 0.01f, 0.0f, 1.0f) : 0.0f;
        const float bBurn = bend ? clampf(set_.v[cnsp::kBBurn] * 0.01f, 0.0f, 1.0f) : 0.0f;
        const int bCap = bend ? std::clamp((int)std::lround(set_.v[cnsp::kBCap]), 0, 2) : 0;

        // 9 distinct console/keyboard registrations
        static const float kRegs[9][kNumDrawbars] = {
            { 0.72f, 0.45f, 0.85f, 0.56f, 0.34f, 0.25f, 0.18f, 0.14f, 0.12f }, // 1 TONE WHEEL
            { 0.78f, 0.65f, 0.80f, 0.62f, 0.48f, 0.42f, 0.30f, 0.28f, 0.25f }, // 2 PROG (huge 5th + rotary)
            { 0.18f, 0.12f, 0.80f, 0.68f, 0.54f, 0.50f, 0.42f, 0.35f, 0.32f }, // 3 COMPACT (combo reed)
            { 0.42f, 0.22f, 0.78f, 0.58f, 0.24f, 0.36f, 0.12f, 0.16f, 0.22f }, // 4 SHIMMER (ambient)
            { 0.76f, 0.60f, 0.86f, 0.42f, 0.20f, 0.12f, 0.08f, 0.08f, 0.06f }, // 5 HEAVY ROCK (upper bars via Click!)
            { 0.00f, 0.00f, 0.96f, 0.16f, 0.24f, 0.04f, 0.06f, 0.00f, 0.00f }, // 6 TAPE FLUTES (hollow flute)
            { 0.90f, 0.55f, 0.80f, 0.48f, 0.30f, 0.18f, 0.10f, 0.06f, 0.04f }, // 7 DEEP SWELL (thick bass organ)
            { 0.45f, 0.25f, 0.84f, 0.74f, 0.52f, 0.46f, 0.34f, 0.28f, 0.30f }, // 8 SOUL PERC (bright snappy)
            { 0.00f, 0.10f, 0.82f, 0.58f, 0.52f, 0.38f, 0.42f, 0.30f, 0.24f }, // 9 SPACE REED (solo reed chime)
        };
        static const float kTrim[9] = { 0.84f, 0.78f, 0.72f, 0.92f, 0.84f, 1.18f, 0.74f, 0.74f, 0.52f };

        BankCtl bc;
        for (int d = 0; d < kNumDrawbars; ++d) bc.bar[d] = kRegs[voice][d];
        bc.attack = 0.003f + 0.55f * attP * attP;
        bc.sag = bSag;
        bc.shimSend = (voice == 3 ? (0.45f + 0.85f * clickP) : 0.0f) + bGhost * 0.95f;

        float extraDrive = 0.0f;
        float hallMix = 0.14f + 0.44f * spcP;
        float hallFb = 0.24f + 0.56f * std::max(spcP, susP * 0.8f);
        float hallDamp = 0.42f;

        if (voice == 0) { bc.percAmt = 0.72f * clickP; bc.percDecay = 0.065f; }
        else if (voice == 1) // Prog: Click boosts 5th harmony + upper brightness
        {
            bc.bar[d53] = 0.35f + 0.65f * clickP;
            bc.bar[d2] = 0.20f + 0.55f * clickP;
            bc.bar[d1] = 0.10f + 0.45f * clickP;
            extraDrive = 0.24f;
        }
        else if (voice == 2) { bc.percAmt = 0.82f; bc.percDecay = 0.025f + 0.22f * clickP; }
        else if (voice == 3) // Shimmer: Mod = swell attack, Click = sustain & shimmer intensity
        {
            bc.attack = 0.015f + 0.65f * std::max(modP, attP);
            hallMix = 0.45f + 0.38f * clickP;
            hallFb = 0.52f + 0.34f * clickP;
            hallDamp = 0.56f;
        }
        else if (voice == 4) // Heavy Rock: Click brings in second upper drawbar set + rock grit
        {
            bc.bar[d4] += 0.48f * clickP;
            bc.bar[d223] += 0.52f * clickP;
            bc.bar[d2] += 0.45f * clickP;
            bc.bar[d135] += 0.35f * clickP;
            extraDrive = 0.42f + 0.42f * clickP;
        }
        else if (voice == 5) // Tape Flutes: Click = attack & sustain envelope
        {
            bc.attack = 0.012f + 0.48f * clickP * clickP;
            hallMix = 0.22f + 0.38f * std::max(clickP, spcP);
            hallFb = 0.30f + 0.50f * std::max(clickP, susP);
            hallDamp = 0.30f;
        }
        else if (voice == 6) // Deep Swell: Mod = slow filter sweep, Click = low-end emphasis
        {
            bc.bar[d16] = 0.60f + 0.40f * clickP;
            hallMix = 0.24f + 0.36f * spcP;
        }
        else if (voice == 7) // Soul Perc: bright sharp percussive attack + fast tremolo
        {
            bc.percAmt = 1.15f * clickP;
            bc.percDecay = 0.045f;
        }
        else // Space Reed: clavioline + ring mod (Mod) + chime decay (Click)
        {
            bc.chimeMode = true;
            bc.percAmt = 0.82f * (0.25f + 0.75f * clickP);
            bc.percDecay = 0.05f + 0.28f * clickP;
        }

        float mono[kChunk], L[kChunk], R[kChunk];
        const float kInRms = 1.0f - std::exp(-1.0f / (0.085f * fs_));
        for (int i = 0; i < n; ++i)
        {
            L[i] = clean(inL[i]); R[i] = clean(inR[i]);
            mono[i] = 0.5f * (L[i] + R[i]);
            const float p2 = 0.5f * (L[i] * L[i] + R[i] * R[i]);
            inPow_ += kInRms * (p2 - inPow_);
        }

        BankOut bo[kChunk];
        bank_.process(*t_, bc, mono, bo, n);

        // Per-chunk filter & phaser updates
        float phaserA = 0.5f;
        if (voice == 4 && modP > 0.01f)
        {
            modPh_ += 2.0f * kPi * (0.35f + 3.2f * modP) * (float)n / fs_;
            if (modPh_ > 2.0f * kPi) modPh_ -= 2.0f * kPi;
            const float fPh = 220.0f * std::pow(10.0f, 0.5f + 0.5f * fastSin(modPh_));
            const float w = std::tan(kPi * clampf(fPh, 80.0f, 4500.0f) / fs_);
            phaserA = (1.0f - w) / (1.0f + w);
        }
        if (voice == 6)
        {
            const float swHz = modP > 0.01f ? (0.18f + 2.2f * modP * modP) : 0.0f;
            modPh_ += 2.0f * kPi * swHz * (float)n / fs_;
            if (modPh_ > 2.0f * kPi) modPh_ -= 2.0f * kPi;
            const float cut = modP > 0.01f ? (420.0f + 2600.0f * (0.5f + 0.5f * fastSin(modPh_))) : 2800.0f;
            sweepLp_.set(cut, 1.4f + 1.8f * clickP, fs_);
        }

        const float totalDrive = clampf(drvP + extraDrive + bBurn * 0.85f, 0.0f, 1.65f);
        const float drvGain = 1.0f + 8.0f * totalDrive * totalDrive;
        const float drvTrim = 1.0f / std::pow(drvGain, 0.78f);

        const bool toneOn = std::fabs(tone - 0.5f) > 0.01f;
        const float lpA = tone < 0.5f ? (1.0f - std::exp(-2.0f * kPi * (680.0f * std::pow(18.0f, tone * 2.0f)) / fs_))
                                      : (1.0f - std::exp(-2.0f * kPi * 2400.0f / fs_));
        const float shelf = tone > 0.5f ? (tone - 0.5f) * 2.0f * 1.45f : 0.0f;

        const float clkStep = bClock > 0.0f ? std::pow(2.0f, -4.6f * bClock) * 0.72f : 0.0f;
        const float norm = 1.0f / std::max(1.0f, std::sqrt(dry * dry + orgLvl * orgLvl));
        const float dryG = dry * norm, effG = orgLvl * norm;
        const float engStep = 1.0f / (0.020f * fs_);
        const float engGoal = set_.v[cnsp::kEngage] >= 0.5f ? 1.0f : 0.0f;
        const float kWetPow = 1.0f - std::exp(-1.0f / (0.085f * fs_));
        const float kGovAtk = 1.0f - std::exp(-1.0f / (0.015f * fs_));
        const float kGovRel = 1.0f - std::exp(-1.0f / (0.160f * fs_));
        const float ms = fs_ * 0.001f;

        for (int i = 0; i < n; ++i)
        {
            float sig = bo[i].organ + bo[i].perc;
            if (voice == 2) sig = 0.68f * sig + 0.50f * compactBp_.bp(sig);
            else if (voice == 5) sig = fluteLp_.lp(sig);
            else if (voice == 6) sig = sweepLp_.lp(sig + 0.42f * clickP * bassShelf_.lp(sig));
            else if (voice == 8) sig = 0.62f * sig + 0.55f * reedBp_.bp(sig);

            modW_ = (modW_ + 1) & (kModLen - 1);
            modBuf_[modW_] = sig;

            float wL = sig + bo[i].side * spr * 0.36f;
            float wR = sig - bo[i].side * spr * 0.36f;

            // Voice-specific modulation (Mod 0 = Off!)
            if (voice == 0 && modP > 0.01f) // Tone Wheel chorus
            {
                modPh_ += 2.0f * kPi * (0.5f + 6.2f * modP * modP) / fs_; if (modPh_ > 2.0f * kPi) modPh_ -= 2.0f * kPi;
                wL = 0.60f * wL + 0.54f * readBuf(modBuf_, clampf((4.8f + 2.2f * fastSin(modPh_)) * ms, 2.0f, (float)kModLen - 4.0f));
                wR = 0.60f * wR + 0.54f * readBuf(modBuf_, clampf((5.2f + 2.2f * fastSin(modPh_ + 1.57f)) * ms, 2.0f, (float)kModLen - 4.0f));
            }
            else if (voice == 1 && modP > 0.01f) // Prog stereo rotary speaker
            {
                const float hHz = 0.85f + 6.0f * modP;
                const float dHz = 0.70f + 4.8f * modP;
                hornPh_ += 2.0f * kPi * hHz / fs_; if (hornPh_ > 2.0f * kPi) hornPh_ -= 2.0f * kPi;
                drumPh_ -= 2.0f * kPi * dHz / fs_; if (drumPh_ < 0.0f) drumPh_ += 2.0f * kPi;
                float lp, bp, hp; xover_.tick(sig, lp, bp, hp);
                rotBuf_[modW_] = hp;
                const float dL = clampf((2.6f + 1.25f * fastSin(hornPh_)) * ms, 2.0f, (float)kModLen - 4.0f);
                const float dR = clampf((2.6f + 1.25f * fastSin(hornPh_ + 1.9f * spr)) * ms, 2.0f, (float)kModLen - 4.0f);
                wL = lp * (0.80f + 0.22f * fastSin(drumPh_)) + readBuf(rotBuf_, dL) * (0.72f + 0.32f * fastSin(hornPh_ + 1.1f));
                wR = lp * (0.80f + 0.22f * fastSin(drumPh_ + 1.4f * spr)) + readBuf(rotBuf_, dR) * (0.72f + 0.32f * fastSin(hornPh_ + 1.1f + 1.9f * spr));
            }
            else if ((voice == 2 || voice == 7) && modP > 0.01f) // Compact / Soul Perc tremolo
            {
                const float tHz = voice == 7 ? (2.5f + 9.0f * modP) : (1.2f + 6.8f * modP);
                modPh_ += 2.0f * kPi * tHz / fs_; if (modPh_ > 2.0f * kPi) modPh_ -= 2.0f * kPi;
                const float s = fastSin(modPh_), c = fastSin(modPh_ + 1.57f);
                wL *= 1.0f - 0.45f * (0.5f + 0.5f * s);
                wR *= 1.0f - 0.45f * (0.5f + 0.5f * (s * (1.0f - spr) + c * spr));
            }
            else if (voice == 4 && modP > 0.01f) // Heavy Rock phaser
            {
                const float pL = phaserL_.tick(wL, phaserA, 0.55f);
                const float pR = phaserR_.tick(wR, phaserA, 0.55f);
                wL = wL * (1.0f - 0.85f * modP) + pL * (0.85f * modP);
                wR = wR * (1.0f - 0.85f * modP) + pR * (0.85f * modP);
            }
            else if (voice == 5 && modP > 0.01f) // Tape Flutes gentle tape vibrato
            {
                modPh_ += 2.0f * kPi * (2.2f + 4.8f * modP) / fs_; if (modPh_ > 2.0f * kPi) modPh_ -= 2.0f * kPi;
                const float d = clampf((4.5f + 1.6f * fastSin(modPh_)) * ms, 2.0f, (float)kModLen - 4.0f);
                const float v = readBuf(modBuf_, d);
                wL = v + bo[i].side * spr * 0.25f; wR = v - bo[i].side * spr * 0.25f;
            }
            else if (voice == 8 && modP > 0.01f) // Space Reed ring modulator
            {
                const float rHz = 28.0f + 420.0f * modP * modP;
                ringPh_ += 2.0f * kPi * rHz / fs_; if (ringPh_ > 2.0f * kPi) ringPh_ -= 2.0f * kPi;
                const float car = fastSin(ringPh_);
                const float rm = 0.55f * modP;
                wL = wL * (1.0f - rm) + wL * car * rm * 1.4f;
                wR = wR * (1.0f - rm) + wR * car * rm * 1.4f;
            }

            // Shimmer & Ambient Hall (fed by organ + octave-up shimmer bus on Shimmer voice or BENT Ghost!)
            const float shimIn = bo[i].shim;
            float hL, hR;
            hall_.tick(wL + shimIn * 0.75f, wR + shimIn * 0.75f, clampf(hallFb, 0.15f, 0.86f), hallDamp, fs_, hL, hR);
            wL = wL * (1.0f - 0.34f * hallMix) + hL * hallMix;
            wR = wR * (1.0f - 0.34f * hallMix) + hR * hallMix;

            // Tube Drive (ADAA)
            if (totalDrive > 0.01f)
            {
                wL = driveL_.tick(wL * drvGain) * drvTrim;
                wR = driveR_.tick(wR * drvGain) * drvTrim;
            }

            // Master Tone tilt
            if (toneOn)
            {
                toneLpL_ += lpA * (wL - toneLpL_); toneLpR_ += lpA * (wR - toneLpR_);
                if (tone < 0.5f) { wL = toneLpL_; wR = toneLpR_; }
                else { wL += shelf * (wL - toneLpL_); wR += shelf * (wR - toneLpR_); }
            }

            // BENT mods (strictly gated on bend -> bit-identical when Off!)
            if (bend)
            {
                if (bCap == 1) { toneLpL_ += 0.16f * (wL - toneLpL_); toneLpR_ += 0.16f * (wR - toneLpR_); wL = toneLpL_; wR = toneLpR_; }
                else if (bCap == 2)
                {
                    toneLpL_ += 0.14f * (wL - toneLpL_); toneLpR_ += 0.14f * (wR - toneLpR_);
                    wL = 0.78f * (wL + 1.55f * (wL - toneLpL_)); wR = 0.78f * (wR + 1.55f * (wR - toneLpR_));
                }
                if (bFlut > 0.0f)
                {
                    flutPh_ += 2.0f * kPi * (5.5f + 7.5f * bFlut) / fs_; if (flutPh_ > 2.0f * kPi) flutPh_ -= 2.0f * kPi;
                    const float am = 1.0f - 0.35f * bFlut * (0.5f + 0.5f * fastSin(flutPh_));
                    wL *= am; wR *= am;
                }
                if (bRing > 0.0f)
                {
                    ringPh_ += 2.0f * kPi * (90.0f + 560.0f * bRing * bRing) / fs_; if (ringPh_ > 2.0f * kPi) ringPh_ -= 2.0f * kPi;
                    const float car = fastSin(ringPh_);
                    wL = wL * (1.0f - 0.65f * bRing) + wL * car * 0.95f * bRing;
                    wR = wR * (1.0f - 0.65f * bRing) + wR * car * 0.95f * bRing;
                }
                if (clkStep > 0.0f)
                {
                    holdClock_ += clkStep;
                    if (holdClock_ >= 1.0f) { holdClock_ -= (float)(int)holdClock_; holdL_ = wL; holdR_ = wR; }
                    wL = holdL_; wR = holdR_;
                }
            }

            const float dL = wL - dcXL_ + 0.997f * dcYL_; dcXL_ = wL; dcYL_ = dL;
            const float dR = wR - dcXR_ + 0.997f * dcYR_; dcXR_ = wR; dcYR_ = dR;
            wL = dL * kTrim[voice]; wR = dR * kTrim[voice];

            const float wp2 = 0.5f * (wL * wL + wR * wR);
            wetPow_ += kWetPow * (wp2 - wetPow_);
            const float targetGov = (wetPow_ > inPow_ * 0.92f && wetPow_ > 1.0e-10f)
                                    ? std::sqrt(std::max(inPow_ * 0.92f, 1.0e-11f) / wetPow_) : 1.0f;
            gov_ += (targetGov < gov_ ? kGovAtk : kGovRel) * (std::min(1.0f, targetGov) - gov_);
            wL *= gov_; wR *= gov_;

            float el = (L[i] * dryG + wL * effG) * lvl;
            float er = (R[i] * dryG + wR * effG) * lvl;
            auto ceilSoft = [](float x) {
                const float ax = std::fabs(x);
                if (ax <= 0.78f) return x;
                const float s = x > 0.0f ? 1.0f : -1.0f;
                return s * (0.78f + 0.11f * std::tanh((ax - 0.78f) / 0.11f));
            };
            el = ceilSoft(el); er = ceilSoft(er);

            engMix_ = clampf(engMix_ + (engGoal > engMix_ ? engStep : -engStep), 0.0f, 1.0f);
            if (engMix_ >= 1.0f) { outL[i] = el; outR[i] = er; }
            else { outL[i] = L[i] + (el - L[i]) * engMix_; outR[i] = R[i] + (er - R[i]) * engMix_; }
        }
    }

    static constexpr int kModLen = 2048;
    Tables common_[2], other_;
    const Tables* t_ = nullptr;
    ConsoleBank bank_;
    ShimmerHall hall_;
    Phaser4 phaserL_, phaserR_;
    AdaaDrive driveL_, driveR_;
    Svf xover_, compactBp_, reedBp_, fluteLp_, bassShelf_, sweepLp_;
    Settings set_;
    float fs_ = 44100.0f;
    float modBuf_[kModLen] = {}, rotBuf_[kModLen] = {};
    int modW_ = 0;
    float modPh_ = 0, hornPh_ = 0, drumPh_ = 0, ringPh_ = 0, flutPh_ = 0;
    float toneLpL_ = 0, toneLpR_ = 0, inPow_ = 0, wetPow_ = 0, gov_ = 1.0f, engMix_ = 1.0f;
    float holdClock_ = 0, holdL_ = 0, holdR_ = 0;
    float dcXL_ = 0, dcYL_ = 0, dcXR_ = 0, dcYR_ = 0;
    bool first_ = true;
};

}  // namespace cns
