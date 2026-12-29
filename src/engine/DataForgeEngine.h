#ifndef DATAFORGE_ENGINE_H
#define DATAFORGE_ENGINE_H

// =============================================================================
// DataForge Core Analytics Engine
// Unifies ALL 12 DSA Lab modules and ALL 7 Mandatory Core Features in Pure C++
// =============================================================================

#include <iostream>
#include <fstream>
#include <sstream>
#include <iomanip>
#include <cmath>
#include <string>

#include "../ds/DynamicArray.h"
#include "../ds/DataModels.h"
#include "../ds/BasicSorts.h"
#include "../ds/AdvancedSorts.h"
#include "../ds/SinglyLinkedList.h"
#include "../ds/DoublyLinkedList.h"
#include "../ds/CircularLinkedList.h"
#include "../ds/Stack.h"
#include "../ds/ExpressionEngine.h"
#include "../ds/CircularQueue.h"
#include "../ds/PriorityQueue.h"
#include "../ds/BinaryTree.h"
#include "../ds/AVLTree.h"
#include "../ds/BinaryHeap.h"
#include "../ds/HashTable.h"
#include "../ds/Graph.h"
#include "XRayProfiler.h"
#include "CSVParser.h"

namespace dataforge {

struct GroupAggregate {
    std::string groupKey;
    size_t count;
    double sum;
    double minVal;
    double maxVal;

    GroupAggregate()
        : groupKey(""), count(0), sum(0.0), minVal(0.0), maxVal(0.0) {}

    double average() const {
        return (count > 0) ? (sum / static_cast<double>(count)) : 0.0;
    }
};

struct RankedItem {
    std::string label;
    std::string category;
    double value;
    int rowIndex;

    RankedItem() : label(""), category(""), value(0.0), rowIndex(-1) {}
    RankedItem(const std::string& lbl, const std::string& cat, double val, int idx)
        : label(lbl), category(cat), value(val), rowIndex(idx) {}

    bool operator<(const RankedItem& other) const {
        return value < other.value;
    }
};

struct AutoFixStep {
    std::string code;
    std::string description;
    bool operator==(const AutoFixStep& other) const { return code == other.code; }
};

struct HashBenchmarkSummary {
    size_t chainingCollisions;
    size_t linearProbingCollisions;
    double chainingUs;
    double linearProbingUs;

    HashBenchmarkSummary()
        : chainingCollisions(0), linearProbingCollisions(0),
          chainingUs(0.0), linearProbingUs(0.0) {}
};

class DataForgeEngine {
private:
    Dataset current_;
    bool loaded_;
    DoublyLinkedListHistory<Dataset> history_;        // Lab 6: Undo/Redo
    ChainingHashTable<Dataset> snapshots_;            // Named Snapshots
    SinglyLinkedList<AutoFixStep> etlPipeline_;       // Lab 5: ETL Pipeline
    SignalClassifierTree classifier_;                 // Lab 10: Binary Tree Classifier
    XRayProfiler profiler_;

    // Cached analytics for report.json export
    HealthReport lastHealth_;
    DynamicArray<SortRaceResult> lastRace_;
    AVLRotationStats lastAvlStats_;
    HashBenchmarkSummary lastHashBench_;
    DynamicArray<AnomalyAlert> lastAlerts_;

    static std::string formatDouble(double val, int precision = 2) {
        std::ostringstream oss;
        oss << std::fixed << std::setprecision(precision) << val;
        return oss.str();
    }

    static std::string jsonEscape(const std::string& s) {
        std::string out;
        for (size_t i = 0; i < s.size(); ++i) {
            char c = s[i];
            if (c == '"') out += "\\\"";
            else if (c == '\\') out += "\\\\";
            else if (c == '\n') out += "\\n";
            else if (c == '\r') out += "\\r";
            else if (c == '\t') out += "\\t";
            else out.push_back(c);
        }
        return out;
    }

    static std::string maskSensitiveValue(const std::string& val) {
        std::string t = trimString(val);
        if (t.empty()) return "";
        size_t atPos = t.find('@');
        if (atPos != std::string::npos && atPos > 2) {
            return t.substr(0, 2) + "***" + t.substr(atPos);
        }
        if (t.size() <= 4) return "****";
        return t.substr(0, 2) + "****" + t.substr(t.size() - 2);
    }

    void initDefaultPipeline() {
        etlPipeline_.clear();
        etlPipeline_.pushBack({"DEDUP", "Remove exact duplicate rows (Hash Table O(1))"});
        etlPipeline_.pushBack({"IMPUTE", "Impute missing numeric values with column median (Lab 4)"});
        etlPipeline_.pushBack({"CLIP", "Clip extreme IQR outliers to statistical fences (Lab 4)"});
        etlPipeline_.pushBack({"MASK", "Mask sensitive PII columns (Email/CNIC/BrokerID)"});
    }

    void rebuildClassifierForDomain() {
        classifier_.clear();
        if (current_.domain == DomainType::STOCKS) {
            classifier_.insertRule(25.0, "MODERATE_RISK", "Balanced volatility; standard monitoring");
            classifier_.insertRule(10.0, "LOW_RISK", "Stable momentum & controlled volatility");
            classifier_.insertRule(50.0, "ELEVATED_RISK", "High volatility; review stop-loss thresholds");
            classifier_.insertRule(75.0, "CRITICAL_RISK", "Extreme volatility/spike; high-risk alert");
        } else if (current_.domain == DomainType::WEATHER_AQI) {
            classifier_.insertRule(200.0, "VERY_UNHEALTHY", "Limit outdoor exertion; wear N95 mask");
            classifier_.insertRule(100.0, "MODERATE_AQI", "Acceptable air quality; sensitive groups caution");
            classifier_.insertRule(300.0, "HAZARDOUS_SMOG", "Health emergency: avoid outdoor exposure");
            classifier_.insertRule(400.0, "SEVERE_EMERGENCY", "Critical Lahore smog alert; indoor air filtration");
        } else {
            classifier_.insertRule(50.0, "NORMAL_TIER", "Metric within normal operational range");
            classifier_.insertRule(0.0, "LOW_TIER", "Below baseline operational threshold");
            classifier_.insertRule(85.0, "HIGH_PERFORMER", "Strong metric above target benchmark");
            classifier_.insertRule(150.0, "ANOMALY_TIER", "Unusually high value; verify audit trail");
        }
    }

    int primaryMetricColumn() const {
        if (current_.domain == DomainType::STOCKS) {
            int idx = current_.findColumnIndex("Price");
            if (idx != -1) return idx;
        } else if (current_.domain == DomainType::WEATHER_AQI) {
            int idx = current_.findColumnIndex("AQI");
            if (idx != -1) return idx;
        }
        for (size_t c = 0; c < current_.columns.size(); ++c) {
            if (current_.columns[c].isNumeric) return static_cast<int>(c);
        }
        return -1;
    }

    int primaryCategoryColumn() const {
        if (current_.domain == DomainType::STOCKS) {
            int idx = current_.findColumnIndex("Sector");
            if (idx != -1) return idx;
        } else if (current_.domain == DomainType::WEATHER_AQI) {
            int idx = current_.findColumnIndex("Zone");
            if (idx != -1) return idx;
        }
        for (size_t c = 0; c < current_.columns.size(); ++c) {
            if (!current_.columns[c].isNumeric && !current_.columns[c].isSensitive) {
                return static_cast<int>(c);
            }
        }
        return 0;
    }

    int primaryLabelColumn() const {
        if (current_.domain == DomainType::STOCKS) {
            int idx = current_.findColumnIndex("Symbol");
            if (idx != -1) return idx;
        } else if (current_.domain == DomainType::WEATHER_AQI) {
            int idx = current_.findColumnIndex("Station");
            if (idx != -1) return idx;
        }
        return 0;
    }

public:
    DataForgeEngine() : loaded_(false), history_(25), snapshots_(31), profiler_(true) {
        initDefaultPipeline();
    }

    bool isLoaded() const { return loaded_; }
    const Dataset& dataset() const { return current_; }
    XRayProfiler& profiler() { return profiler_; }
    const SinglyLinkedList<AutoFixStep>& pipeline() const { return etlPipeline_; }
    const SignalClassifierTree& classifier() const { return classifier_; }

    // -------------------------------------------------------------------------
    // Feature 1: Multi-Domain CSV Loading & Summary Statistics (Labs 1 & 2)
    // -------------------------------------------------------------------------
    bool loadDataset(const std::string& path, std::string& outError, bool printXRay = true) {
        auto start = XRayProfiler::now();
        Dataset ds;
        if (!CSVParser::loadCSV(path, ds, outError)) {
            return false;
        }
        current_ = ds;
        loaded_ = true;
        history_.clear();
        history_.pushState("Loaded: " + ds.name, current_);
        rebuildClassifierForDomain();
        lastHealth_ = runDataDoctor(false);

        double us = XRayProfiler::elapsedMicroseconds(start);
        profiler_.record(
            "Load CSV & Infer Schema",
            "Lab 1 & Lab 2",
            "OOP Dataset + DynamicArray<DataRow>",
            "O(R * C)",
            us,
            "Rows=" + std::to_string(current_.rowCount()) +
                ", Cols=" + std::to_string(current_.colCount()) +
                ", Domain=" + domainToString(current_.domain),
            printXRay);
        return true;
    }

    // Domain-specific stock power/momentum score (educational metric)
    double computeStockPowerScore(const DataRow& row) const {
        int chgIdx = current_.findColumnIndex("ChangePct");
        int volIdx = current_.findColumnIndex("Volatility");
        int peIdx = current_.findColumnIndex("PE_Ratio");
        double chg = (chgIdx != -1) ? row.getNumeric(chgIdx, 0.0) : 0.0;
        double vol = (volIdx != -1) ? row.getNumeric(volIdx, 20.0) : 20.0;
        double pe = (peIdx != -1) ? row.getNumeric(peIdx, 12.0) : 12.0;

        // Educational momentum-to-risk composite score (0-100 scale)
        double raw = 50.0 + (chg * 6.5) - (vol * 0.65) - (pe * 0.35);
        if (raw < 0.0) raw = 0.0;
        if (raw > 100.0) raw = 100.0;
        return raw;
    }

    // -------------------------------------------------------------------------
    // Feature 2: Data Doctor & AutoFix ETL Pipeline (Labs 4, 5, 12)
    // -------------------------------------------------------------------------
    HealthReport runDataDoctor(bool printXRay = true) {
        auto start = XRayProfiler::now();
        HealthReport rep;
        if (!loaded_) return rep;

        rep.totalRows = current_.rowCount();
        rep.totalCells = current_.rowCount() * current_.colCount();

        // 1. Missing values & sensitive columns
        for (size_t c = 0; c < current_.colCount(); ++c) {
            if (current_.columns[c].isSensitive) ++rep.sensitiveColumns;
            for (size_t r = 0; r < current_.rowCount(); ++r) {
                if (current_.rows[r].isCellMissing(c)) {
                    ++rep.missingCells;
                }
            }
        }

        // 2. Duplicate rows via Lab 12 ChainingHashTable - O(R)
        ChainingHashTable<int> seen(current_.rowCount() * 2 + 7);
        for (size_t r = 0; r < current_.rowCount(); ++r) {
            std::string fp = current_.rows[r].fingerprint();
            if (seen.contains(fp)) {
                ++rep.duplicateRows;
            } else {
                seen.put(fp, 1);
            }
        }

        // 3. Extreme statistical spikes via Lab 4 MergeSort + IQR Fences
        for (size_t c = 0; c < current_.colCount(); ++c) {
            if (!current_.columns[c].isNumeric) continue;
            DynamicArray<double> vals = current_.extractNumericColumn(c);
            if (vals.size() < 4) continue;
            QuartileBounds qb = computeQuartileBounds(vals, 2.5);
            for (size_t i = 0; i < vals.size(); ++i) {
                if (vals[i] < qb.lowerFence || vals[i] > qb.upperFence) {
                    ++rep.extremeSpikes;
                }
            }
        }

        // Compute weighted Health Score (0 - 100)
        double penalty = 0.0;
        if (rep.totalCells > 0) {
            penalty += (static_cast<double>(rep.missingCells) / rep.totalCells) * 180.0;
        }
        if (rep.totalRows > 0) {
            penalty += (static_cast<double>(rep.duplicateRows) / rep.totalRows) * 120.0;
            penalty += (static_cast<double>(rep.extremeSpikes) / rep.totalRows) * 45.0;
        }
        rep.healthScore = 100.0 - penalty;
        if (rep.healthScore < 0.0) rep.healthScore = 0.0;
        if (rep.healthScore > 100.0) rep.healthScore = 100.0;

        lastHealth_ = rep;
        double us = XRayProfiler::elapsedMicroseconds(start);
        profiler_.record(
            "Data Doctor Diagnostics",
            "Lab 4 & Lab 12",
            "MergeSort IQR Fences + ChainingHashTable",
            "O(C * R log R)",
            us,
            "Health=" + formatDouble(rep.healthScore, 1) + "/100, Nulls=" +
                std::to_string(rep.missingCells) + ", Dups=" +
                std::to_string(rep.duplicateRows) + ", Spikes=" +
                std::to_string(rep.extremeSpikes),
            printXRay);
        return rep;
    }

    // Execute Lab 5 Singly Linked List ETL Pipeline
    size_t runAutoFixPipeline(bool printXRay = true) {
        if (!loaded_) return 0;
        auto start = XRayProfiler::now();

        size_t totalFixes = 0;
        etlPipeline_.traverse([&](size_t /*idx*/, const AutoFixStep& step) {
            if (step.code == "DEDUP") {
                ChainingHashTable<int> seen(current_.rowCount() * 2 + 7);
                DynamicArray<DataRow> uniqueRows;
                for (size_t r = 0; r < current_.rowCount(); ++r) {
                    std::string fp = current_.rows[r].fingerprint();
                    if (!seen.contains(fp)) {
                        seen.put(fp, 1);
                        uniqueRows.pushBack(current_.rows[r]);
                    } else {
                        ++totalFixes;
                    }
                }
                current_.rows = uniqueRows;
            } else if (step.code == "IMPUTE") {
                for (size_t c = 0; c < current_.colCount(); ++c) {
                    if (!current_.columns[c].isNumeric) continue;
                    DynamicArray<double> vals = current_.extractNumericColumn(c);
                    if (vals.empty()) continue;
                    QuartileBounds qb = computeQuartileBounds(vals);
                    std::string medStr = formatDouble(qb.median, 2);
                    for (size_t r = 0; r < current_.rowCount(); ++r) {
                        if (current_.rows[r].isCellMissing(c)) {
                            current_.rows[r].setCell(c, medStr);
                            ++totalFixes;
                        }
                    }
                }
            } else if (step.code == "CLIP") {
                for (size_t c = 0; c < current_.colCount(); ++c) {
                    if (!current_.columns[c].isNumeric) continue;
                    DynamicArray<double> vals = current_.extractNumericColumn(c);
                    if (vals.size() < 4) continue;
                    QuartileBounds qb = computeQuartileBounds(vals, 2.5);
                    for (size_t r = 0; r < current_.rowCount(); ++r) {
                        double v = 0.0;
                        if (tryParseDouble(current_.rows[r].getCell(c), v)) {
                            if (v > qb.upperFence) {
                                current_.rows[r].setCell(c, formatDouble(qb.upperFence, 2));
                                ++totalFixes;
                            } else if (v < qb.lowerFence) {
                                current_.rows[r].setCell(c, formatDouble(qb.lowerFence, 2));
                                ++totalFixes;
                            }
                        }
                    }
                }
            } else if (step.code == "MASK") {
                for (size_t c = 0; c < current_.colCount(); ++c) {
                    if (!current_.columns[c].isSensitive) continue;
                    for (size_t r = 0; r < current_.rowCount(); ++r) {
                        std::string raw = current_.rows[r].getCell(c);
                        if (raw.find("***") == std::string::npos && !raw.empty()) {
                            current_.rows[r].setCell(c, maskSensitiveValue(raw));
                            ++totalFixes;
                        }
                    }
                }
            }
        });

        current_.inferSchema();
        history_.pushState("AutoFix Pipeline (" + std::to_string(totalFixes) + " fixes)", current_);
        lastHealth_ = runDataDoctor(false);

        double us = XRayProfiler::elapsedMicroseconds(start);
        profiler_.record(
            "AutoFix ETL Pipeline",
            "Lab 5",
            "SinglyLinkedList<AutoFixStep>",
            "O(S * R * C)",
            us,
            "Stages=" + std::to_string(etlPipeline_.size()) +
                ", TotalFixes=" + std::to_string(totalFixes) +
                ", NewHealth=" + formatDouble(lastHealth_.healthScore, 1) + "/100",
            printXRay);
        return totalFixes;
    }

    // -------------------------------------------------------------------------
    // Feature 3: Undo / Redo (Lab 6) & Named Snapshots
    // -------------------------------------------------------------------------
    bool undo(std::string& outLabel, bool printXRay = true) {
        auto start = XRayProfiler::now();
        bool ok = history_.undo(current_, outLabel);
        if (ok) lastHealth_ = runDataDoctor(false);
        double us = XRayProfiler::elapsedMicroseconds(start);
        profiler_.record("Undo Dataset State", "Lab 6",
                         "DoublyLinkedListHistory<Dataset>", "O(1) pointer move",
                         us, ok ? ("Restored: " + outLabel) : "At earliest state", printXRay);
        return ok;
    }

    bool redo(std::string& outLabel, bool printXRay = true) {
        auto start = XRayProfiler::now();
        bool ok = history_.redo(current_, outLabel);
        if (ok) lastHealth_ = runDataDoctor(false);
        double us = XRayProfiler::elapsedMicroseconds(start);
        profiler_.record("Redo Dataset State", "Lab 6",
                         "DoublyLinkedListHistory<Dataset>", "O(1) pointer move",
                         us, ok ? ("Restored: " + outLabel) : "At latest state", printXRay);
        return ok;
    }

    void saveSnapshot(const std::string& snapName) {
        if (!loaded_) return;
        snapshots_.put(snapName, current_);
    }

    bool restoreSnapshot(const std::string& snapName) {
        Dataset* found = snapshots_.get(snapName);
        if (found == nullptr) return false;
        current_ = *found;
        history_.pushState("Restored Snapshot: " + snapName, current_);
        lastHealth_ = runDataDoctor(false);
        return true;
    }

    const DoublyLinkedListHistory<Dataset>& history() const { return history_; }

    // -------------------------------------------------------------------------
    // Feature 4: Formula & What-If Engine (Lab 8: ArrayStack & LinkedStack)
    // -------------------------------------------------------------------------
    struct FormulaEvalSummary {
        std::string infix;
        std::string postfix;
        std::string prefix;
        NumericStats stats;
        DynamicArray<double> rowValues;
    };

    FormulaEvalSummary evaluateFormula(const std::string& expr,
                                       const std::string& shockCol = "",
                                       double shockPct = 0.0,
                                       bool printXRay = true) {
        auto start = XRayProfiler::now();
        FormulaEvalSummary res;
        res.infix = expr;

        DynamicArray<Token> tokens = ExpressionEngine::tokenize(expr);
        DynamicArray<Token> postfix = ExpressionEngine::infixToPostfix(tokens);
        DynamicArray<Token> prefix = ExpressionEngine::infixToPrefix(tokens);

        res.postfix = ExpressionEngine::tokensToString(postfix);
        res.prefix = ExpressionEngine::tokensToString(prefix);

        std::string lowerShock = toLowerString(trimString(shockCol));
        double factor = 1.0 + (shockPct / 100.0);

        for (size_t r = 0; r < current_.rowCount(); ++r) {
            DynamicArray<VariableBinding> vars;
            for (size_t c = 0; c < current_.colCount(); ++c) {
                if (current_.columns[c].isNumeric) {
                    double v = current_.rows[r].getNumeric(c, 0.0);
                    if (!lowerShock.empty() &&
                        toLowerString(current_.columns[c].name) == lowerShock) {
                        v *= factor;
                    }
                    vars.pushBack(VariableBinding(current_.columns[c].name, v));
                }
            }
            double val = ExpressionEngine::evaluatePostfix(postfix, vars);
            res.rowValues.pushBack(val);
        }

        res.stats = computeNumericStats(res.rowValues);
        double us = XRayProfiler::elapsedMicroseconds(start);
        profiler_.record(
            shockCol.empty() ? "Evaluate Formula (Infix->Postfix/Prefix)" : "What-If Shock Simulation",
            "Lab 8",
            "ArrayStack (Convert) + LinkedStack (Eval)",
            "O(R * L)",
            us,
            "Postfix=[" + res.postfix + "] Mean=" + formatDouble(res.stats.mean, 2),
            printXRay);
        return res;
    }

    // -------------------------------------------------------------------------
    // Feature 5A: Top-K Ranking via Min/Max Heap (Lab 11 Part B)
    // -------------------------------------------------------------------------
    DynamicArray<RankedItem> topK(const std::string& colName, size_t k,
                                  bool highestFirst = true, bool printXRay = true) {
        auto start = XRayProfiler::now();
        DynamicArray<RankedItem> result;
        int colIdx = current_.findColumnIndex(colName);
        if (colIdx == -1 || !loaded_) return result;

        int lblCol = primaryLabelColumn();
        int catCol = primaryCategoryColumn();

        if (highestFirst) {
            MaxHeap<RankedItem> maxHeap;
            for (size_t r = 0; r < current_.rowCount(); ++r) {
                double v = 0.0;
                if (tryParseDouble(current_.rows[r].getCell(colIdx), v)) {
                    maxHeap.push(RankedItem(current_.rows[r].getCell(lblCol),
                                            current_.rows[r].getCell(catCol),
                                            v, static_cast<int>(r)));
                }
            }
            RankedItem item;
            while (result.size() < k && maxHeap.pop(item)) {
                result.pushBack(item);
            }
        } else {
            MinHeap<RankedItem> minHeap;
            for (size_t r = 0; r < current_.rowCount(); ++r) {
                double v = 0.0;
                if (tryParseDouble(current_.rows[r].getCell(colIdx), v)) {
                    minHeap.push(RankedItem(current_.rows[r].getCell(lblCol),
                                            current_.rows[r].getCell(catCol),
                                            v, static_cast<int>(r)));
                }
            }
            RankedItem item;
            while (result.size() < k && minHeap.pop(item)) {
                result.pushBack(item);
            }
        }

        double us = XRayProfiler::elapsedMicroseconds(start);
        profiler_.record(
            std::string("Top-") + std::to_string(k) + (highestFirst ? " Highest" : " Lowest") + " (" + colName + ")",
            "Lab 11",
            highestFirst ? "MaxHeap<RankedItem>" : "MinHeap<RankedItem>",
            "O(n log n + k log n)",
            us,
            "Returned=" + std::to_string(result.size()) + " items",
            printXRay);
        return result;
    }

    // -------------------------------------------------------------------------
    // Feature 5B: AVL Tree Range Query with Rotation Telemetry (Lab 11 Part A)
    // -------------------------------------------------------------------------
    DynamicArray<RankedItem> avlRangeQuery(const std::string& colName,
                                           double low, double high,
                                           bool printXRay = true) {
        auto start = XRayProfiler::now();
        DynamicArray<RankedItem> matches;
        int colIdx = current_.findColumnIndex(colName);
        if (colIdx == -1 || !loaded_) return matches;

        AVLTree<double, int> index;
        for (size_t r = 0; r < current_.rowCount(); ++r) {
            double v = 0.0;
            if (tryParseDouble(current_.rows[r].getCell(colIdx), v)) {
                index.insert(v, static_cast<int>(r));
            }
        }

        DynamicArray<KeyValueEntry<double, int>> raw = index.rangeQuery(low, high);
        int lblCol = primaryLabelColumn();
        int catCol = primaryCategoryColumn();
        for (size_t i = 0; i < raw.size(); ++i) {
            int rIdx = raw[i].value;
            matches.pushBack(RankedItem(current_.rows[rIdx].getCell(lblCol),
                                        current_.rows[rIdx].getCell(catCol),
                                        raw[i].key, rIdx));
        }

        lastAvlStats_ = index.getRotationStats();
        double us = XRayProfiler::elapsedMicroseconds(start);
        profiler_.record(
            "AVL Range Query [" + formatDouble(low, 1) + ", " + formatDouble(high, 1) + "]",
            "Lab 11",
            "AVLTree<double, int> (Self-Balancing)",
            "Build O(n log n) | Query O(log n + k)",
            us,
            "Matches=" + std::to_string(matches.size()) +
                ", Height=" + std::to_string(index.height()) +
                ", Rotations(LL=" + std::to_string(lastAvlStats_.llRotations) +
                " RR=" + std::to_string(lastAvlStats_.rrRotations) +
                " LR=" + std::to_string(lastAvlStats_.lrRotations) +
                " RL=" + std::to_string(lastAvlStats_.rlRotations) + ")",
            printXRay);
        return matches;
    }

    // -------------------------------------------------------------------------
    // Feature 5C: GROUPBY via Chaining vs Linear Probing Hash Table (Lab 12)
    // -------------------------------------------------------------------------
    DynamicArray<GroupAggregate> groupBy(const std::string& groupCol,
                                         const std::string& metricCol,
                                         bool printXRay = true) {
        DynamicArray<GroupAggregate> results;
        int gIdx = current_.findColumnIndex(groupCol);
        int mIdx = current_.findColumnIndex(metricCol);
        if (gIdx == -1 || mIdx == -1 || !loaded_) return results;

        // 1. Run Separate Chaining Hash Table
        auto t1 = XRayProfiler::now();
        ChainingHashTable<GroupAggregate> chainTable(17); // Deliberately compact to show real collisions
        for (size_t r = 0; r < current_.rowCount(); ++r) {
            std::string key = current_.rows[r].getCell(gIdx);
            if (key.empty()) key = "UNKNOWN";
            double val = 0.0;
            if (!tryParseDouble(current_.rows[r].getCell(mIdx), val)) continue;

            GroupAggregate* existing = chainTable.get(key);
            if (existing == nullptr) {
                GroupAggregate agg;
                agg.groupKey = key;
                agg.count = 1;
                agg.sum = agg.minVal = agg.maxVal = val;
                chainTable.put(key, agg);
            } else {
                existing->count += 1;
                existing->sum += val;
                if (val < existing->minVal) existing->minVal = val;
                if (val > existing->maxVal) existing->maxVal = val;
            }
        }
        double chainUs = XRayProfiler::elapsedMicroseconds(t1);

        // 2. Benchmark Linear Probing Hash Table on the exact same keys
        auto t2 = XRayProfiler::now();
        LinearProbingHashTable<GroupAggregate> probeTable(17);
        for (size_t r = 0; r < current_.rowCount(); ++r) {
            std::string key = current_.rows[r].getCell(gIdx);
            if (key.empty()) key = "UNKNOWN";
            double val = 0.0;
            if (!tryParseDouble(current_.rows[r].getCell(mIdx), val)) continue;

            GroupAggregate* existing = probeTable.get(key);
            if (existing == nullptr) {
                GroupAggregate agg;
                agg.groupKey = key;
                agg.count = 1;
                agg.sum = agg.minVal = agg.maxVal = val;
                probeTable.put(key, agg);
            } else {
                existing->count += 1;
                existing->sum += val;
                if (val < existing->minVal) existing->minVal = val;
                if (val > existing->maxVal) existing->maxVal = val;
            }
        }
        double probeUs = XRayProfiler::elapsedMicroseconds(t2);

        chainTable.forEach([&](const std::string& /*k*/, const GroupAggregate& agg) {
            results.pushBack(agg);
        });

        lastHashBench_.chainingCollisions = chainTable.collisionCount();
        lastHashBench_.linearProbingCollisions = probeTable.collisionCount();
        lastHashBench_.chainingUs = chainUs;
        lastHashBench_.linearProbingUs = probeUs;

        profiler_.record(
            "GROUPBY " + groupCol + " -> " + metricCol,
            "Lab 12",
            "ChainingHashTable vs LinearProbingHashTable",
            "O(n) avg (O(1) per lookup)",
            chainUs,
            "Groups=" + std::to_string(results.size()) +
                " | Chaining: " + std::to_string(chainTable.collisionCount()) + " collisions (" +
                formatDouble(chainUs, 1) + " us) | LinearProbing: " +
                std::to_string(probeTable.collisionCount()) + " collisions (" +
                formatDouble(probeUs, 1) + " us)",
            printXRay);
        return results;
    }

    // -------------------------------------------------------------------------
    // Feature 5D: Sliding Window Moving Average (Lab 7 Circular Linked List)
    // -------------------------------------------------------------------------
    struct RollingPoint {
        std::string label;
        double value;
        double movingAvg;
    };

    DynamicArray<RollingPoint> computeRollingAverage(const std::string& colName,
                                                     size_t windowSize = 5,
                                                     bool printXRay = true) {
        auto start = XRayProfiler::now();
        DynamicArray<RollingPoint> series;
        int colIdx = current_.findColumnIndex(colName);
        if (colIdx == -1 || !loaded_) return series;

        int lblCol = primaryLabelColumn();
        CircularWindowList window(windowSize);

        for (size_t r = 0; r < current_.rowCount(); ++r) {
            double v = 0.0;
            if (!tryParseDouble(current_.rows[r].getCell(colIdx), v)) continue;
            std::string lbl = current_.rows[r].getCell(lblCol);
            window.push(lbl, v);
            RollingPoint pt;
            pt.label = lbl;
            pt.value = v;
            pt.movingAvg = window.movingAverage();
            series.pushBack(pt);
        }

        double us = XRayProfiler::elapsedMicroseconds(start);
        profiler_.record(
            "Sliding Window Moving Average (k=" + std::to_string(windowSize) + ")",
            "Lab 7",
            "CircularWindowList (Circular Linked List)",
            "O(n * k)",
            us,
            "Points=" + std::to_string(series.size()) +
                (series.empty() ? "" : (", FinalMA=" + formatDouble(series[series.size() - 1].movingAvg, 2))),
            printXRay);
        return series;
    }

    // -------------------------------------------------------------------------
    // Feature 5E: Stream Ingestion (Lab 9 CircularQueue) + Critical Alert
    //             Dispatch (Lab 9 PriorityQueue) + Signal Classifier (Lab 10)
    // -------------------------------------------------------------------------
    DynamicArray<AnomalyAlert> streamAndDispatchAlerts(size_t maxAlerts = 10,
                                                       bool printXRay = true) {
        auto start = XRayProfiler::now();
        DynamicArray<AnomalyAlert> dispatched;
        if (!loaded_) return dispatched;

        int metricCol = primaryMetricColumn();
        int lblCol = primaryLabelColumn();
        int catCol = primaryCategoryColumn();
        if (metricCol == -1) return dispatched;

        // Lab 9 Part A: Stream rows through fixed-size CircularQueue
        CircularQueue<DataRow> streamBuffer(16);
        // Lab 9 Part B: Priority Queue for highest-severity alerts
        PriorityQueue<AnomalyAlert> alertQueue;

        DynamicArray<double> allVals = current_.extractNumericColumn(metricCol);
        NumericStats stats = computeNumericStats(allVals);

        for (size_t r = 0; r < current_.rowCount(); ++r) {
            streamBuffer.enqueueOverwrite(current_.rows[r]);
            DataRow packet;
            if (streamBuffer.dequeue(packet)) {
                double val = 0.0;
                if (!tryParseDouble(packet.getCell(metricCol), val)) continue;

                double severity = 0.0;
                std::string reason;
                if (current_.domain == DomainType::STOCKS) {
                    int volIdx = current_.findColumnIndex("Volatility");
                    int chgIdx = current_.findColumnIndex("ChangePct");
                    double vol = (volIdx != -1) ? packet.getNumeric(volIdx, 15.0) : 15.0;
                    double chg = (chgIdx != -1) ? std::fabs(packet.getNumeric(chgIdx, 0.0)) : 0.0;
                    severity = vol * 1.4 + chg * 3.5;
                    SignalRule rule = classifier_.classify(severity);
                    reason = rule.signalLabel + " (Vol=" + formatDouble(vol, 1) + "%, |Chg|=" + formatDouble(chg, 1) + "%)";
                } else if (current_.domain == DomainType::WEATHER_AQI) {
                    severity = val;
                    SignalRule rule = classifier_.classify(val);
                    reason = rule.signalLabel + " (AQI=" + formatDouble(val, 0) + ")";
                } else {
                    double z = (stats.stdDev > 1e-6) ? std::fabs(val - stats.mean) / stats.stdDev : 0.0;
                    severity = z * 35.0;
                    SignalRule rule = classifier_.classify(severity);
                    reason = rule.signalLabel + " (Z-Score=" + formatDouble(z, 2) + ")";
                }

                alertQueue.enqueue(AnomalyAlert(
                    static_cast<int>(r),
                    packet.getCell(lblCol),
                    packet.getCell(catCol),
                    reason,
                    severity,
                    val));
            }
        }

        AnomalyAlert topAlert;
        while (dispatched.size() < maxAlerts && alertQueue.dequeue(topAlert)) {
            dispatched.pushBack(topAlert);
        }

        lastAlerts_ = dispatched;
        double us = XRayProfiler::elapsedMicroseconds(start);
        profiler_.record(
            "Stream & Dispatch Critical Alerts",
            "Lab 9 & Lab 10",
            "CircularQueue + PriorityQueue + SignalClassifierTree",
            "O(n log n)",
            us,
            "Streamed=" + std::to_string(current_.rowCount()) +
                ", DispatchedTop=" + std::to_string(dispatched.size()),
            printXRay);
        return dispatched;
    }

    // -------------------------------------------------------------------------
    // Feature 5F: Correlation Clusters Graph (Lab 12 BFS & DFS)
    // -------------------------------------------------------------------------
    CorrelationGraph buildCorrelationGraph(bool printXRay = true) {
        auto start = XRayProfiler::now();
        CorrelationGraph graph;
        if (!loaded_) return graph;

        int lblCol = primaryLabelColumn();
        int catCol = primaryCategoryColumn();
        int metricCol = primaryMetricColumn();

        // Limit vertices to distinct labels (up to 30 for clean visualization)
        DynamicArray<int> rowIndices;
        ChainingHashTable<int> seenLabels(61);
        for (size_t r = 0; r < current_.rowCount() && rowIndices.size() < 30; ++r) {
            std::string lbl = current_.rows[r].getCell(lblCol);
            if (lbl.empty() || seenLabels.contains(lbl)) continue;
            seenLabels.put(lbl, 1);
            graph.addVertex(lbl, current_.rows[r].getCell(catCol));
            rowIndices.pushBack(static_cast<int>(r));
        }

        // Connect vertices that share category/zone OR have closely aligned metric profiles
        DynamicArray<double> vals = (metricCol != -1) ? current_.extractNumericColumn(metricCol) : DynamicArray<double>();
        NumericStats stats = computeNumericStats(vals);
        double tol = (stats.stdDev > 1e-6) ? (stats.stdDev * 0.35) : 10.0;

        for (size_t i = 0; i < rowIndices.size(); ++i) {
            for (size_t j = i + 1; j < rowIndices.size(); ++j) {
                const DataRow& r1 = current_.rows[rowIndices[i]];
                const DataRow& r2 = current_.rows[rowIndices[j]];
                bool sameCat = (r1.getCell(catCol) == r2.getCell(catCol));
                double v1 = (metricCol != -1) ? r1.getNumeric(metricCol, 0.0) : 0.0;
                double v2 = (metricCol != -1) ? r2.getNumeric(metricCol, 0.0) : 0.0;
                double diff = std::fabs(v1 - v2);

                if (sameCat) {
                    double sim = 0.85 + 0.14 / (1.0 + diff / (tol + 1.0));
                    graph.addUndirectedEdge(static_cast<int>(i), static_cast<int>(j), sim);
                } else if (diff < tol * 0.25) {
                    graph.addUndirectedEdge(static_cast<int>(i), static_cast<int>(j), 0.72);
                }
            }
        }

        DynamicArray<DynamicArray<int>> clusters = graph.findConnectedClusters();
        double us = XRayProfiler::elapsedMicroseconds(start);
        profiler_.record(
            "Discover Correlation Clusters (BFS/DFS)",
            "Lab 12",
            "CorrelationGraph (Adjacency List + BFS/DFS)",
            "O(V^2 + V + E)",
            us,
            "Vertices=" + std::to_string(graph.vertexCount()) +
                ", Edges=" + std::to_string(graph.edgeCount()) +
                ", Clusters=" + std::to_string(clusters.size()),
            printXRay);
        return graph;
    }

    // -------------------------------------------------------------------------
    // Feature 6: Live 5-Algorithm Sorting Race (Lab 3 vs Lab 4)
    // -------------------------------------------------------------------------
    DynamicArray<SortRaceResult> runSortingRace(size_t syntheticSize = 2500,
                                                bool printXRay = true) {
        DynamicArray<double> base;
        if (loaded_) {
            int mCol = primaryMetricColumn();
            if (mCol != -1) {
                base = current_.extractNumericColumn(mCol);
            }
        }

        // Expand deterministically to syntheticSize so O(n^2) vs O(n log n) gap is clearly visible
        if (base.size() < syntheticSize) {
            size_t origSize = base.size();
            unsigned int seed = 133742U;
            while (base.size() < syntheticSize) {
                seed = seed * 1664525U + 1013904223U;
                double jitter = static_cast<double>(seed % 10000) / 100.0;
                if (origSize > 0) {
                    base.pushBack(base[base.size() % origSize] + jitter * 0.05);
                } else {
                    base.pushBack(jitter);
                }
            }
        }

        DynamicArray<SortRaceResult> results;

        // 1. Bubble Sort (Lab 3)
        {
            DynamicArray<double> copy = base;
            auto t0 = XRayProfiler::now();
            SortTelemetry st = bubbleSort(copy);
            double us = XRayProfiler::elapsedMicroseconds(t0);
            SortRaceResult r;
            r.algorithmName = "Bubble Sort (Lab 3)";
            r.bigO = "O(n^2)";
            r.microseconds = us;
            r.comparisons = st.comparisons;
            r.swaps = st.swaps;
            r.verifiedSorted = isSortedAscending(copy);
            results.pushBack(r);
        }

        // 2. Insertion Sort (Lab 3)
        {
            DynamicArray<double> copy = base;
            auto t0 = XRayProfiler::now();
            SortTelemetry st = insertionSort(copy);
            double us = XRayProfiler::elapsedMicroseconds(t0);
            SortRaceResult r;
            r.algorithmName = "Insertion Sort (Lab 3)";
            r.bigO = "O(n^2)";
            r.microseconds = us;
            r.comparisons = st.comparisons;
            r.swaps = st.swaps;
            r.verifiedSorted = isSortedAscending(copy);
            results.pushBack(r);
        }

        // 3. Selection Sort (Lab 3)
        {
            DynamicArray<double> copy = base;
            auto t0 = XRayProfiler::now();
            SortTelemetry st = selectionSort(copy);
            double us = XRayProfiler::elapsedMicroseconds(t0);
            SortRaceResult r;
            r.algorithmName = "Selection Sort (Lab 3)";
            r.bigO = "O(n^2)";
            r.microseconds = us;
            r.comparisons = st.comparisons;
            r.swaps = st.swaps;
            r.verifiedSorted = isSortedAscending(copy);
            results.pushBack(r);
        }

        // 4. Merge Sort (Lab 4)
        {
            DynamicArray<double> copy = base;
            auto t0 = XRayProfiler::now();
            SortTelemetry st = mergeSort(copy);
            double us = XRayProfiler::elapsedMicroseconds(t0);
            SortRaceResult r;
            r.algorithmName = "Merge Sort (Lab 4)";
            r.bigO = "O(n log n)";
            r.microseconds = us;
            r.comparisons = st.comparisons;
            r.swaps = st.swaps;
            r.verifiedSorted = isSortedAscending(copy);
            results.pushBack(r);
        }

        // 5. Quick Sort (Lab 4)
        {
            DynamicArray<double> copy = base;
            auto t0 = XRayProfiler::now();
            SortTelemetry st = quickSort(copy);
            double us = XRayProfiler::elapsedMicroseconds(t0);
            SortRaceResult r;
            r.algorithmName = "Quick Sort (Lab 4)";
            r.bigO = "O(n log n)";
            r.microseconds = us;
            r.comparisons = st.comparisons;
            r.swaps = st.swaps;
            r.verifiedSorted = isSortedAscending(copy);
            results.pushBack(r);
        }

        lastRace_ = results;
        profiler_.record(
            "5-Algorithm Sorting Race (N=" + std::to_string(base.size()) + ")",
            "Lab 3 vs Lab 4",
            "Bubble/Insertion/Selection vs Merge/Quick",
            "O(n^2) vs O(n log n)",
            results[4].microseconds,
            "QuickSort=" + formatDouble(results[4].microseconds, 1) +
                " us vs BubbleSort=" + formatDouble(results[0].microseconds, 1) + " us",
            printXRay);
        return results;
    }

    // -------------------------------------------------------------------------
    // Feature 7: Export Cleaned CSV, Text Summary & report.json for Dashboard
    // -------------------------------------------------------------------------
    bool exportCleanedCSV(const std::string& path, std::string& outError) const {
        if (!loaded_) {
            outError = "No dataset loaded.";
            return false;
        }
        return CSVParser::saveCSV(path, current_, outError);
    }

    bool exportReports(const std::string& jsonPath, const std::string& txtPath,
                       std::string& outError) {
        if (!loaded_) {
            outError = "No dataset loaded.";
            return false;
        }

        // Ensure fresh analytics are populated
        HealthReport health = runDataDoctor(false);
        if (lastRace_.empty()) runSortingRace(2500, false);
        int mCol = primaryMetricColumn();
        int cCol = primaryCategoryColumn();
        std::string metricName = (mCol != -1) ? current_.columns[mCol].name : "";
        std::string catName = current_.columns[cCol].name;

        DynamicArray<GroupAggregate> groups = (mCol != -1) ? groupBy(catName, metricName, false) : DynamicArray<GroupAggregate>();
        DynamicArray<AnomalyAlert> alerts = streamAndDispatchAlerts(8, false);
        CorrelationGraph graph = buildCorrelationGraph(false);
        if (mCol != -1) {
            DynamicArray<double> vals = current_.extractNumericColumn(mCol);
            NumericStats st = computeNumericStats(vals);
            avlRangeQuery(metricName, st.mean - st.stdDev, st.mean + st.stdDev, false);
        }

        // 1. Write report.json for the Dark-Mode Web Dashboard
        std::ofstream jf(jsonPath.c_str());
        if (!jf.is_open()) {
            outError = "Unable to write JSON report: " + jsonPath;
            return false;
        }

        jf << "{\n";
        jf << "  \"dataset\": {\n";
        jf << "    \"name\": \"" << jsonEscape(current_.name) << "\",\n";
        jf << "    \"domain\": \"" << jsonEscape(domainToString(current_.domain)) << "\",\n";
        jf << "    \"rows\": " << current_.rowCount() << ",\n";
        jf << "    \"columns\": " << current_.colCount() << ",\n";
        jf << "    \"primaryMetric\": \"" << jsonEscape(metricName) << "\",\n";
        jf << "    \"primaryCategory\": \"" << jsonEscape(catName) << "\"\n";
        jf << "  },\n";

        jf << "  \"disclaimer\": \"All stock-related power, momentum, and risk scores are strictly for educational and algorithmic demonstration purposes — not financial advice.\",\n";

        jf << "  \"health\": {\n";
        jf << "    \"score\": " << formatDouble(health.healthScore, 1) << ",\n";
        jf << "    \"missingCells\": " << health.missingCells << ",\n";
        jf << "    \"duplicateRows\": " << health.duplicateRows << ",\n";
        jf << "    \"extremeSpikes\": " << health.extremeSpikes << ",\n";
        jf << "    \"sensitiveColumns\": " << health.sensitiveColumns << "\n";
        jf << "  },\n";

        jf << "  \"xray\": {\n";
        jf << "    \"avlRotations\": { \"LL\": " << lastAvlStats_.llRotations
           << ", \"RR\": " << lastAvlStats_.rrRotations
           << ", \"LR\": " << lastAvlStats_.lrRotations
           << ", \"RL\": " << lastAvlStats_.rlRotations << " },\n";
        jf << "    \"hashing\": { \"chainingCollisions\": " << lastHashBench_.chainingCollisions
           << ", \"linearProbingCollisions\": " << lastHashBench_.linearProbingCollisions
           << ", \"chainingUs\": " << formatDouble(lastHashBench_.chainingUs, 2)
           << ", \"linearProbingUs\": " << formatDouble(lastHashBench_.linearProbingUs, 2) << " }\n";
        jf << "  },\n";

        jf << "  \"sortingRace\": [\n";
        for (size_t i = 0; i < lastRace_.size(); ++i) {
            jf << "    { \"algorithm\": \"" << jsonEscape(lastRace_[i].algorithmName)
               << "\", \"bigO\": \"" << jsonEscape(lastRace_[i].bigO)
               << "\", \"microseconds\": " << formatDouble(lastRace_[i].microseconds, 2)
               << ", \"comparisons\": " << lastRace_[i].comparisons
               << ", \"swaps\": " << lastRace_[i].swaps << " }"
               << (i + 1 < lastRace_.size() ? "," : "") << "\n";
        }
        jf << "  ],\n";

        jf << "  \"groups\": [\n";
        for (size_t i = 0; i < groups.size(); ++i) {
            jf << "    { \"group\": \"" << jsonEscape(groups[i].groupKey)
               << "\", \"count\": " << groups[i].count
               << ", \"avg\": " << formatDouble(groups[i].average(), 2)
               << ", \"min\": " << formatDouble(groups[i].minVal, 2)
               << ", \"max\": " << formatDouble(groups[i].maxVal, 2) << " }"
               << (i + 1 < groups.size() ? "," : "") << "\n";
        }
        jf << "  ],\n";

        jf << "  \"alerts\": [\n";
        for (size_t i = 0; i < alerts.size(); ++i) {
            jf << "    { \"label\": \"" << jsonEscape(alerts[i].label)
               << "\", \"category\": \"" << jsonEscape(alerts[i].category)
               << "\", \"severity\": " << formatDouble(alerts[i].severityScore, 2)
               << ", \"metricValue\": " << formatDouble(alerts[i].metricValue, 2)
               << ", \"reason\": \"" << jsonEscape(alerts[i].reason) << "\" }"
               << (i + 1 < alerts.size() ? "," : "") << "\n";
        }
        jf << "  ],\n";

        jf << "  \"graph\": {\n";
        jf << "    \"nodes\": [\n";
        for (size_t i = 0; i < graph.vertexCount(); ++i) {
            jf << "      { \"id\": " << i
               << ", \"label\": \"" << jsonEscape(graph.vertex(i).label)
               << "\", \"group\": \"" << jsonEscape(graph.vertex(i).group) << "\" }"
               << (i + 1 < graph.vertexCount() ? "," : "") << "\n";
        }
        jf << "    ],\n";
        jf << "    \"edges\": [\n";
        bool firstEdge = true;
        for (size_t i = 0; i < graph.vertexCount(); ++i) {
            const DynamicArray<GraphEdge>& nbrs = graph.vertex(i).neighbors;
            for (size_t j = 0; j < nbrs.size(); ++j) {
                if (static_cast<size_t>(nbrs[j].target) > i) {
                    if (!firstEdge) jf << ",\n";
                    jf << "      { \"source\": " << i
                       << ", \"target\": " << nbrs[j].target
                       << ", \"weight\": " << formatDouble(nbrs[j].weight, 2) << " }";
                    firstEdge = false;
                }
            }
        }
        jf << "\n    ]\n";
        jf << "  }\n";
        jf << "}\n";
        jf.close();

        // 2. Write Human-Readable Text Summary
        std::ofstream tf(txtPath.c_str());
        if (!tf.is_open()) {
            outError = "Unable to write text summary: " + txtPath;
            return false;
        }
        tf << "=================================================================\n";
        tf << "  DATAFORGE ANALYTICS REPORT (Pure C++ Zero-STL DSA Engine)\n";
        tf << "=================================================================\n";
        tf << "Dataset   : " << current_.name << "\n";
        tf << "Domain    : " << domainToString(current_.domain) << "\n";
        tf << "Shape     : " << current_.rowCount() << " rows x " << current_.colCount() << " columns\n";
        tf << "Health    : " << formatDouble(health.healthScore, 1) << " / 100\n";
        tf << "  - Missing Cells    : " << health.missingCells << "\n";
        tf << "  - Duplicate Rows   : " << health.duplicateRows << "\n";
        tf << "  - Extreme Spikes   : " << health.extremeSpikes << "\n";
        tf << "  - Sensitive Cols   : " << health.sensitiveColumns << "\n\n";
        tf << "X-Ray Sorting Race Benchmarks:\n";
        for (size_t i = 0; i < lastRace_.size(); ++i) {
            tf << "  - " << std::left << std::setw(24) << lastRace_[i].algorithmName
               << " | " << std::setw(10) << lastRace_[i].bigO
               << " | " << formatDouble(lastRace_[i].microseconds, 2) << " us"
               << " | cmp=" << lastRace_[i].comparisons
               << " | swp=" << lastRace_[i].swaps << "\n";
        }
        tf << "\nDISCLAIMER: All stock-related scores and risk metrics are strictly\n"
           << "for educational and algorithmic demonstration purposes.\n";
        tf.close();
        return true;
    }
};

} // namespace dataforge

#endif // DATAFORGE_ENGINE_H

