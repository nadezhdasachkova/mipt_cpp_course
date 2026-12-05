#include <stdexcept>
#include <string>
#include <print>
#include <utility>

#include "alert_sink.h"
#include "dedup_sink.h"
#include "detection.h"

namespace nano_edr {

// --- ConsoleSink -----------------------------------------------------------

void ConsoleSink::operator()(const Detection& detection) const {
    std::print("{}\n", ToString(detection));
}

// --- FileSink --------------------------------------------------------------

FileSink::FileSink(const std::string& path) : out_(path) {
    if (!out_) {
        throw std::runtime_error("не удалось открыть файл: " + path);
    }
}

void FileSink::operator()(const Detection& detection) {
    out_ << ToString(detection) << '\n';
}

// --- CountingSink ----------------------------------------------------------

void CountingSink::operator()(const Detection& detection) const {
    if(counter_) {
        ++counter_->total;
        SeenAlert alert;
        alert.rule = detection.rule;
        alert.severity = detection.severity;
        alert.ts = detection.ts;
        alert.pid = detection.pid;
        alert.actions = detection.actions;
        counter_->seen.push_back(std::move(alert));
    }
}

// --- FanOutSink ------------------------------------------------------------

void FanOutSink::Add(AlertSink sink) {
    sinks_.push_back(std::move(sink));
}

void FanOutSink::operator()(const Detection& detection) const {
    for (auto& sink : sinks_) {
        sink(detection);
    }
}

// --- DedupSink -------------------------------------------------------------

DedupSink::DedupSink(AlertSink inner, uint64_t period_ms, std::size_t* suppressed)
    : inner_(std::move(inner)), period_ms_(period_ms), suppressed_(suppressed) {}

void DedupSink::operator()(const Detection& detection) {
    if (period_ms_ == 0) {
        if (inner_) {
            inner_(detection);
        }
        return;
    }
    const DedupKey key{detection.rule, detection.pid};
    const uint64_t now = detection.ts.ms;
    auto it = first_seen_.find(key);
    if (it != first_seen_.end()) {
        if (now >= it->second && now - it->second <= period_ms_) {
            if (suppressed_) {
                ++(*suppressed_);
            }
            return;
        }
    }
    first_seen_[key] = now;
    if (inner_) {
        inner_(detection);
    }
}

}  // namespace nano_edr
