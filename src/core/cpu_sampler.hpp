#pragma once

#include <vector>

class CpuSampler {
public:
    explicit CpuSampler(double sampleIntervalSeconds = 0.1);

    // Returns smoothed per-core usage in [0,1].
    const std::vector<float>& update(double nowSeconds, double dtSeconds);

private:
    struct Sample {
        unsigned long long total = 0;
        unsigned long long idle = 0;
    };

    std::vector<Sample> readProcCpu() const;
    static std::vector<float> computeUsage(const std::vector<Sample>& prev, const std::vector<Sample>& cur);

    double sampleIntervalSeconds_;
    double lastSampleTime_;
    float smoothing_;

    std::vector<Sample> prev_;
    std::vector<float> targetUsage_;
    std::vector<float> smoothUsage_;
};
