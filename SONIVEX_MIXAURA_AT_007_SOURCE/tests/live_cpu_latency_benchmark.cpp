#include "TuneEngine.h"
#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <limits>
#include <vector>

using Clock = std::chrono::steady_clock;

static bool benchmarkMode(mixaura::QualityMode mode, const char* label) {
    constexpr double sr = 48000.0;
    constexpr int blocksPerSize = 25000;
    const std::array<int, 4> sizes{{64, 128, 256, 512}};
    bool ok = true;

    for (int blockSize : sizes) {
        mixaura::TuneEngine engine;
        engine.prepare(sr, mode);
        mixaura::EngineParams params;
        params.mode = mixaura::CorrectionMode::Natural;
        params.amount = 0.85f;
        params.autoKey = mixaura::AutoKeyMode::Off;
        engine.setParams(params);

        std::vector<float> left((size_t) blockSize), right((size_t) blockSize);
        std::vector<double> elapsed;
        elapsed.reserve(blocksPerSize);
        float* channels[2] = { left.data(), right.data() };
        uint64_t sampleIndex = 0;
        double totalSeconds = 0.0;
        double peak = 0.0;

        for (int b = 0; b < blocksPerSize; ++b) {
            for (int i = 0; i < blockSize; ++i, ++sampleIndex) {
                const double t = (double) sampleIndex / sr;
                const double f0 = 180.0 + 22.0 * std::sin(2.0 * 3.141592653589793 * 0.7 * t);
                const double phase = 2.0 * 3.141592653589793 * f0 * t;
                const float x = (float) (0.12 * (std::sin(phase) + 0.22 * std::sin(2.0 * phase) + 0.08 * std::sin(3.0 * phase)));
                left[(size_t)i] = x;
                right[(size_t)i] = x;
            }

            const auto start = Clock::now();
            engine.process(channels, 2, blockSize);
            const auto stop = Clock::now();
            const double us = std::chrono::duration<double, std::micro>(stop - start).count();
            elapsed.push_back(us);
            totalSeconds += us * 1.0e-6;

            for (int i = 0; i < blockSize; ++i) {
                if (!std::isfinite(left[(size_t)i]) || !std::isfinite(right[(size_t)i])) ok = false;
                peak = std::max(peak, (double) std::max(std::abs(left[(size_t)i]), std::abs(right[(size_t)i])));
            }
        }

        std::sort(elapsed.begin(), elapsed.end());
        const double budgetUs = 1.0e6 * (double) blockSize / sr;
        const double avgUs = totalSeconds * 1.0e6 / blocksPerSize;
        const double p99Us = elapsed[(size_t) (0.99 * (blocksPerSize - 1))];
        const double maxUs = elapsed.back();
        const double avgCorePercent = 100.0 * avgUs / budgetUs;
        std::printf("%s sr=48000 block=%d runs=%d latency=%d samples=%.3fms avg=%.2fus p99=%.2fus max=%.2fus avg-core=%.2f%% peak=%.5f\\n",
                    label, blockSize, blocksPerSize, engine.getLatencySamples(),
                    1000.0 * engine.getLatencySamples() / sr, avgUs, p99Us, maxUs, avgCorePercent, peak);
    }
    return ok;
}

int main() {
    bool ok = true;
    for (double sr : {44100.0, 48000.0, 96000.0}) {
        for (auto mode : {mixaura::QualityMode::LowLatency, mixaura::QualityMode::HighQuality}) {
            mixaura::TuneEngine engine;
            engine.prepare(sr, mode);
            const double ms = 1000.0 * engine.getLatencySamples() / sr;
            std::printf("LATENCY sr=%.0f mode=%s samples=%d ms=%.3f\\n", sr,
                        mode == mixaura::QualityMode::LowLatency ? "LIVE" : "STUDIO",
                        engine.getLatencySamples(), ms);
            if (engine.getLatencySamples() <= 0 || !std::isfinite(ms)) ok = false;
        }
    }

    // 100,000 processBlock calls per mode; 200,000 timed blocks total.
    ok = benchmarkMode(mixaura::QualityMode::LowLatency, "LIVE") && ok;
    ok = benchmarkMode(mixaura::QualityMode::HighQuality, "STUDIO") && ok;
    std::printf("RESULT=%s total_timed_blocks=200000 samples_checked=both_channels\\n", ok ? "PASS" : "FAIL");
    return ok ? 0 : 1;
}
