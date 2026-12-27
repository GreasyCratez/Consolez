// Consolez.cpp - Consolez: vintage console organ, prog rock & shimmer keyboard effect for standalone MPCs.
//
// SPDX-License-Identifier: MIT
//
// Nine polyphonic organ and classic keyboard voices (Tone Wheel, Prog, Compact, Shimmer, Heavy Rock,
// Tape Flutes, Deep Swell, Soul Perc, Space Reed) with voice-adaptive Mod and Click controls, Dry and
// Organ mix, master Tone, ADAA tube Drive, ambient Space, Attack, Sustain, Spread and a BENT page.

#include "mpc_plugin.h"
#include "gc_preset_report.h"
#include "consolez_engine.h"
#include "consolez_params.h"

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <memory>
#include <string>
#include <vector>

using namespace cnsp;

class Consolez : public mpc::Plugin
{
public:
    Consolez() : mpc::Plugin(makeInfo())
    {
        using namespace mpc;
        auto knob = [&](const char* id, const char* name, float def) { addParam(floatParam(id, name, 0.0f, 100.0f, def, "", 0)); };
        addParam(floatParam("level", "Level", -24.0f, 12.0f, 0.0f, "", 1));
        knob("dry", "Dry", 50);
        knob("organ", "Organ", 75);
        knob("mod", "Mod", 45);
        knob("click", "Click", 48);
        addParam(choiceParam("voice", "Voice", { "Tone Wheel", "Prog", "Compact", "Shimmer", "Heavy Rock",
                                                 "Tape Flutes", "Deep Swell", "Soul Perc", "Space Reed" }, 0));
        addParam(boolParam("engage", "Engage", true));
        knob("tone", "Tone", 50);
        knob("drive", "Drive", 28);
        knob("space", "Space", 32);
        knob("attack", "Attack", 10);
        knob("sustain", "Sustain", 32);
        knob("spread", "Spread", 62);
        // BENT (GC-147)
        knob("b_sag", "Sag", 0);
        knob("b_ghost", "Ghost", 0);
        knob("b_flutter", "Flutter", 0);
        knob("b_clock", "Clock", 0);
        knob("b_ring", "Ring", 0);
        knob("b_burn", "Burn", 0);
        addParam(choiceParam("b_cap", "Cap", { "Stock", "Dark", "Glass" }, 0));
        addParam(boolParam("b_bend", "Bend", false));

        if (numParams() != kNumParams) mpc::log("Consolez: parameter count mismatch");
        engine_.reset(new cns::Engine());
        addPrograms();
    }

    void prepare(double sampleRate, int /*maxBlockSize*/) override
    {
        pendingFs_.store(sampleRate > 1000.0 ? sampleRate : 44100.0, std::memory_order_release);
        resetPending_.store(true, std::memory_order_release);
    }

    void reset() override { resetPending_.store(true, std::memory_order_release); }

    void process(mpc::ProcessContext& ctx) override
    {
        const double newFs = pendingFs_.exchange(0.0, std::memory_order_acq_rel);
        if (newFs > 0.0) { engine_->prepare(newFs); resetPending_.store(false, std::memory_order_release); }
        else if (resetPending_.exchange(false, std::memory_order_acq_rel)) engine_->reset();

        cns::Settings s;
        for (int i = 0; i < kNumParams; ++i) s.v[i] = get(i);
        engine_->set(s);

        const int n = ctx.numFrames;
        const float* inL = ctx.inputs[0];
        const float* inR = ctx.numInputs > 1 ? ctx.inputs[1] : ctx.inputs[0];
        float* outL = ctx.outputs[0];
        float* outR = ctx.numOutputs > 1 ? ctx.outputs[1] : ctx.outputs[0];
        engine_->process(inL, inR, outL, outR, n);
    }

    bool formatValue(int index, float v, std::string& out) override
    {
        char buf[40];
        const int iv = (int)std::lround(v);
        auto pct = [&](float x) { std::snprintf(buf, sizeof buf, "%d %%", (int)std::lround(x)); return std::string(buf); };
        switch (index)
        {
            case kLevel: std::snprintf(buf, sizeof buf, "%+.1f dB", (double)v); out = buf; return true;
            case kDry: case kOrgan: case kMod: case kClick: case kDrive: case kSpace: case kSustain: case kSpread:
                out = iv <= 0 ? "Off" : pct(v); return true;
            case kAttack:
            {
                const double ms = (0.003 + 0.55 * (v * 0.01) * (v * 0.01)) * 1000.0;
                std::snprintf(buf, sizeof buf, "%.0f ms", ms); out = buf; return true;
            }
            case kTone:
                if (std::fabs(v - 50.0f) < 1.5f) { out = "Flat"; return true; }
                std::snprintf(buf, sizeof buf, "%s %d", v < 50.0f ? "Dark" : "Bright", (int)std::lround(std::fabs(v - 50.0f) * 2.0f));
                out = buf; return true;
            case kBSag: case kBGhost: case kBFlutter: case kBClock: case kBRing: case kBBurn:
                out = iv <= 0 ? "Off" : pct(v); return true;
            default: break;
        }
        return false;
    }

private:
    static mpc::PluginInfo makeInfo()
    {
        mpc::PluginInfo i;
        i.name = "Consolez";
        i.vendor = "GreasyCratez";
        i.uniqueId = MPC_FOURCC('C', 'n', 's', 'l');
        i.version = 1000;
        i.isInstrument = false;
        i.numInputs = 2;
        i.numOutputs = 2;
        i.sendsMidi = false;
        i.wantsMidi = false;
        i.tailSamples = 0;
        return i;
    }

    void addPrograms()
    {
        std::vector<float> def((size_t)numParams());
        for (int i = 0; i < numParams(); ++i) def[(size_t)i] = param(i).def;
        struct KV { int p; float v; };
        auto prog = [&](const char* name, std::initializer_list<KV> kv) {
            std::vector<float> v = def;
            for (const KV& x : kv) v[(size_t)x.p] = x.v;
            addProgram(name, v);
        };
        prog("Init", {});
        prog("Vintage Console", { { kVoice, 0 }, { kDry, 30 }, { kOrgan, 84 }, { kMod, 44 }, { kClick, 55 }, { kDrive, 22 } });
        prog("Prog Arena Spin", { { kVoice, 1 }, { kDry, 25 }, { kOrgan, 88 }, { kMod, 68 }, { kClick, 74 }, { kDrive, 42 }, { kSpread, 85 } });
        prog("Sunset Combo", { { kVoice, 2 }, { kDry, 28 }, { kOrgan, 84 }, { kMod, 52 }, { kClick, 58 }, { kDrive, 30 } });
        prog("Ambient Shimmer", { { kVoice, 3 }, { kDry, 25 }, { kOrgan, 88 }, { kMod, 48 }, { kClick, 76 }, { kSpace, 68 }, { kSpread, 90 } });
        prog("Overdriven Rock", { { kVoice, 4 }, { kDry, 25 }, { kOrgan, 86 }, { kMod, 40 }, { kClick, 78 }, { kDrive, 68 } });
        prog("Vintage Flutes", { { kVoice, 5 }, { kDry, 22 }, { kOrgan, 88 }, { kMod, 36 }, { kClick, 42 }, { kDrive, 8 }, { kSpace, 48 } });
        prog("Heavy Swell Filter", { { kVoice, 6 }, { kDry, 30 }, { kOrgan, 85 }, { kMod, 42 }, { kClick, 65 }, { kDrive, 34 } });
        prog("Soul Gospel Perc", { { kVoice, 7 }, { kDry, 30 }, { kOrgan, 84 }, { kMod, 55 }, { kClick, 82 }, { kDrive, 26 } });
        prog("Space Age Chime", { { kVoice, 8 }, { kDry, 25 }, { kOrgan, 85 }, { kMod, 38 }, { kClick, 70 }, { kSpace, 50 } });
        prog("Dusty Sample Organ", { { kVoice, 0 }, { kDry, 45 }, { kOrgan, 70 }, { kMod, 32 }, { kClick, 38 }, { kTone, 36 }, { kDrive, 36 } });
        prog("Slow Shimmer Pad", { { kVoice, 3 }, { kDry, 20 }, { kOrgan, 90 }, { kMod, 74 }, { kClick, 82 }, { kAttack, 58 }, { kSpace, 78 } });
        prog("Bent: Rail Sag", { { kVoice, 1 }, { kDry, 20 }, { kOrgan, 88 }, { kBend, 1 }, { kBSag, 60 }, { kBFlutter, 65 }, { kBCap, 1 } });
        prog("Bent: Ghost Halo", { { kVoice, 5 }, { kDry, 25 }, { kOrgan, 86 }, { kBend, 1 }, { kBGhost, 85 }, { kBClock, 45 }, { kBCap, 2 } });
        prog("Bent: Transformer Burn", { { kVoice, 4 }, { kDry, 25 }, { kOrgan, 85 }, { kBend, 1 }, { kBBurn, 78 }, { kBRing, 35 } });
        prog("Bent: Alien Console", { { kVoice, 8 }, { kDry, 20 }, { kOrgan, 88 }, { kBend, 1 }, { kBRing, 70 }, { kBClock, 58 }, { kBGhost, 50 } });
        prog("Tent Revival", { { kVoice, 7 }, { kDry, 20 }, { kOrgan, 90 }, { kMod, 72 }, { kClick, 60 }, { kDrive, 38 }, { kSpace, 30 } });
        prog("Submarine Pedals", { { kVoice, 1 }, { kDry, 25 }, { kOrgan, 85 }, { kMod, 20 }, { kClick, 25 }, { kTone, 28 }, { kSustain, 55 } });
        prog("Glass Balcony", { { kVoice, 3 }, { kDry, 40 }, { kOrgan, 75 }, { kMod, 34 }, { kClick, 50 }, { kTone, 64 }, { kSpace, 55 }, { kSpread, 75 } });
        prog("Cracked Valve", { { kVoice, 4 }, { kDry, 15 }, { kOrgan, 85 }, { kMod, 56 }, { kClick, 60 }, { kDrive, 90 }, { kTone, 42 } });
        prog("Morning Swell", { { kVoice, 5 }, { kDry, 30 }, { kOrgan, 82 }, { kMod, 30 }, { kClick, 30 }, { kAttack, 72 }, { kSustain, 65 }, { kSpace, 60 } });
    }

    std::unique_ptr<cns::Engine> engine_;
    std::atomic<double> pendingFs_{ 0.0 };
    std::atomic<bool> resetPending_{ true };
};

GC_PLUGIN_ENTRY(Consolez)
