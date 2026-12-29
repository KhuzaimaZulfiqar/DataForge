#ifndef DATAFORGE_XRAY_PROFILER_H
#define DATAFORGE_XRAY_PROFILER_H

// =============================================================================
// X-Ray Complexity & Performance Profiler (<chrono>)
// Displays theoretical Big-O complexity alongside exact execution time
// (microseconds/milliseconds) for every DSA operation in DataForge.
// =============================================================================

#include <chrono>
#include <string>
#include <iostream>
#include <iomanip>
#include "../ds/DynamicArray.h"

namespace dataforge {

struct XRayRecord {
    std::string operation;
    std::string labModule;
    std::string structureUsed;
    std::string bigO;
    double microseconds;
    std::string details;

    XRayRecord()
        : operation(""), labModule(""), structureUsed(""),
          bigO(""), microseconds(0.0), details("") {}

    XRayRecord(const std::string& op, const std::string& lab,
               const std::string& ds, const std::string& complexity,
               double us, const std::string& det = "")
        : operation(op), labModule(lab), structureUsed(ds),
          bigO(complexity), microseconds(us), details(det) {}
};

class XRayProfiler {
private:
    bool enabled_;
    DynamicArray<XRayRecord> log_;

public:
    explicit XRayProfiler(bool enabled = true) : enabled_(enabled) {}

    bool isEnabled() const { return enabled_; }
    void setEnabled(bool enabled) { enabled_ = enabled; }
    void toggle() { enabled_ = !enabled_; }

    static std::chrono::high_resolution_clock::time_point now() {
        return std::chrono::high_resolution_clock::now();
    }

    static double elapsedMicroseconds(
        const std::chrono::high_resolution_clock::time_point& start) {
        auto end = std::chrono::high_resolution_clock::now();
        return std::chrono::duration<double, std::micro>(end - start).count();
    }

    void record(const std::string& op, const std::string& lab,
                const std::string& ds, const std::string& bigO,
                double microseconds, const std::string& details = "",
                bool printLive = true) {
        XRayRecord rec(op, lab, ds, bigO, microseconds, details);
        log_.pushBack(rec);

        if (enabled_ && printLive) {
            std::cout << "\n  [X-RAY | " << lab << "] " << op << "\n"
                      << "    Structure : " << ds << "\n"
                      << "    Big-O     : " << bigO << "\n"
                      << "    Runtime   : " << std::fixed << std::setprecision(2)
                      << microseconds << " us (" << (microseconds / 1000.0) << " ms)\n";
            if (!details.empty()) {
                std::cout << "    Telemetry : " << details << "\n";
            }
        }
    }

    const DynamicArray<XRayRecord>& history() const { return log_; }
    void clear() { log_.clear(); }
};

} // namespace dataforge

#endif // DATAFORGE_XRAY_PROFILER_H

