#include "cpu_sampler.hpp"

#include <algorithm>
#include <cmath>
#include <fstream>
#include <sstream>
#include <string>

CpuSampler::CpuSampler(double sampleIntervalSeconds)
    : sampleIntervalSeconds_(sampleIntervalSeconds),
      lastSampleTime_(0.0),
      smoothing_(4.0f),
      prev_(readProcCpu()) {
    targetUsage_.assign(prev_.size(), 0.0f);
    smoothUsage_.assign(prev_.size(), 0.0f);
}

std::vector<CpuSampler::Sample> CpuSampler::readProcCpu() const {
    std::vector<Sample> out;
    std::ifstream f("/proc/stat");
    if (!f) {
        return out;
    }

    std::string line;
    while (std::getline(f, line)) {
        if (line.rfind("cpu", 0) != 0) {
            break;
        }

        std::istringstream ss(line);
        std::string label;
        ss >> label;
        if (label == "cpu") {
            continue;
        }

        unsigned long long user = 0, nice = 0, system = 0, idle = 0;
        unsigned long long iowait = 0, irq = 0, softirq = 0, steal = 0, guest = 0, guestNice = 0;
        ss >> user >> nice >> system >> idle >> iowait >> irq >> softirq >> steal >> guest >> guestNice;

        Sample s{};
        s.idle = idle + iowait;
        s.total = user + nice + system + idle + iowait + irq + softirq + steal + guest + guestNice;
        out.push_back(s);
    }

    return out;
}

std::vector<float> CpuSampler::computeUsage(const std::vector<Sample>& prev, const std::vector<Sample>& cur) {
    size_t n = std::min(prev.size(), cur.size());
    std::vector<float> out(n, 0.0f);

    for (size_t i = 0; i < n; ++i) {
        unsigned long long totald = cur[i].total - prev[i].total;
        unsigned long long idled = cur[i].idle - prev[i].idle;
        if (totald == 0) {
            out[i] = 0.0f;
        } else {
            float u = 1.0f - static_cast<float>(idled) / static_cast<float>(totald);
            out[i] = std::clamp(u, 0.0f, 1.0f);
        }
    }

    return out;
}

const std::vector<float>& CpuSampler::update(double nowSeconds, double dtSeconds) {
    if ((nowSeconds - lastSampleTime_) >= sampleIntervalSeconds_) {
        auto cur = readProcCpu();
        if (!cur.empty() && !prev_.empty()) {
            targetUsage_ = computeUsage(prev_, cur);
            if (smoothUsage_.size() != targetUsage_.size()) {
                smoothUsage_.assign(targetUsage_.size(), 0.0f);
            }
        }
        prev_ = cur;
        lastSampleTime_ = nowSeconds;
    }

    float lerpFactor = 1.0f - std::exp(-smoothing_ * static_cast<float>(dtSeconds));
    size_t n = std::min(smoothUsage_.size(), targetUsage_.size());
    for (size_t i = 0; i < n; ++i) {
        smoothUsage_[i] += (targetUsage_[i] - smoothUsage_[i]) * lerpFactor;
    }

    return smoothUsage_;
}
