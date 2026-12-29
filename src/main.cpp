// =============================================================================
// DataForge - Multi-Domain Data Science & Analytics Engine (Pure C++ Zero-STL)
// Department of Computer Science - NASTP Institute of Information Technology
// Subject: DSA Lab (Semester III) | Submitted To: Sir Daniyal Qadri
// Team: Khuzaima Zulfiqar (f2025cs038), Zia Ul Mustafa (f2025cs047),
//       Zaman Madni (f2025cs037), Somaan Khan (f2025cs049)
// =============================================================================

#include <iostream>
#include <iomanip>
#include <string>
#include <sstream>
#include "engine/DataForgeEngine.h"

using namespace dataforge;

static void printBanner() {
    std::cout << "\n====================================================================\n";
    std::cout << "   DATAFORGE - Multi-Domain Data Science & Analytics Engine (C++)\n";
    std::cout << "   Pure Zero-STL Implementation | All 12 DSA Lab Modules Integrated\n";
    std::cout << "====================================================================\n";
}

static void printPreview(const Dataset& ds, size_t maxRows = 10) {
    std::cout << "\n--- Dataset Preview: " << ds.name << " (" << domainToString(ds.domain)
              << ") | " << ds.rowCount() << " rows x " << ds.colCount() << " cols ---\n";
    for (size_t c = 0; c < ds.colCount(); ++c) {
        std::cout << std::left << std::setw(15) << ds.columns[c].name.substr(0, 14);
    }
    std::cout << "\n" << std::string(ds.colCount() * 15, '-') << "\n";

    size_t limit = (ds.rowCount() < maxRows) ? ds.rowCount() : maxRows;
    for (size_t r = 0; r < limit; ++r) {
        for (size_t c = 0; c < ds.colCount(); ++c) {
            std::string val = ds.rows[r].getCell(c);
            if (val.empty()) val = "<NULL>";
            std::cout << std::left << std::setw(15) << val.substr(0, 14);
        }
        std::cout << "\n";
    }
    if (ds.rowCount() > limit) {
        std::cout << "... (" << (ds.rowCount() - limit) << " more rows)\n";
    }
}

static void printSummaryStats(const DataForgeEngine& engine) {
    const Dataset& ds = engine.dataset();
    std::cout << "\n--- Column Summary Statistics (Lab 2 DynamicArray + Lab 4 Median) ---\n";
    std::cout << std::left << std::setw(16) << "Column"
              << std::setw(10) << "Type"
              << std::setw(8) << "Nulls"
              << std::setw(12) << "Min"
              << std::setw(12) << "Median"
              << std::setw(12) << "Mean"
              << std::setw(12) << "Max" << "\n";
    std::cout << std::string(82, '-') << "\n";

    for (size_t c = 0; c < ds.colCount(); ++c) {
        std::cout << std::left << std::setw(16) << ds.columns[c].name.substr(0, 15)
                  << std::setw(10) << (ds.columns[c].isNumeric ? "Numeric" : (ds.columns[c].isSensitive ? "PII/Text" : "Text"))
                  << std::setw(8) << ds.columns[c].missingCount;
        if (ds.columns[c].isNumeric) {
            DynamicArray<double> vals = ds.extractNumericColumn(c);
            NumericStats st = computeNumericStats(vals);
            QuartileBounds qb = computeQuartileBounds(vals);
            std::cout << std::fixed << std::setprecision(2)
                      << std::setw(12) << st.minVal
                      << std::setw(12) << qb.median
                      << std::setw(12) << st.mean
                      << std::setw(12) << st.maxVal;
        } else {
            std::cout << "-";
        }
        std::cout << "\n";
    }

    if (ds.domain == DomainType::STOCKS) {
        std::cout << "\n--- Educational Stock Power/Momentum Scores (Top 5 Preview) ---\n";
        int symCol = ds.findColumnIndex("Symbol");
        int secCol = ds.findColumnIndex("Sector");
        size_t limit = ds.rowCount() < 5 ? ds.rowCount() : 5;
        for (size_t r = 0; r < limit; ++r) {
            double score = engine.computeStockPowerScore(ds.rows[r]);
            std::cout << "  " << std::left << std::setw(10) << ds.rows[r].getCell(symCol)
                      << " | Sector: " << std::setw(12) << ds.rows[r].getCell(secCol)
                      << " | PowerScore: " << std::fixed << std::setprecision(1) << score << "/100\n";
        }
        std::cout << "  * Disclaimer: Stock scores are strictly for educational/DSA demonstration.\n";
    }
}

static void printHealthReport(const HealthReport& h) {
    std::cout << "\n--- Data Doctor Health Diagnostics ---\n";
    std::cout << "  Dataset Health Score : " << std::fixed << std::setprecision(1) << h.healthScore << " / 100.0\n";
    std::cout << "  Total Rows           : " << h.totalRows << "\n";
    std::cout << "  Missing/Null Cells   : " << h.missingCells << "\n";
    std::cout << "  Duplicate Rows       : " << h.duplicateRows << "\n";
    std::cout << "  Extreme IQR Spikes   : " << h.extremeSpikes << "\n";
    std::cout << "  Sensitive Columns    : " << h.sensitiveColumns << "\n";
}

static void printSortingRace(const DynamicArray<SortRaceResult>& race) {
    std::cout << "\n--- Live 5-Algorithm Sorting Race (Lab 3 vs Lab 4) ---\n";
    std::cout << std::left << std::setw(26) << "Algorithm"
              << std::setw(12) << "Big-O"
              << std::setw(14) << "Time (us)"
              << std::setw(14) << "Comparisons"
              << std::setw(12) << "Swaps"
              << "Status\n";
    std::cout << std::string(86, '-') << "\n";
    for (size_t i = 0; i < race.size(); ++i) {
        std::cout << std::left << std::setw(26) << race[i].algorithmName
                  << std::setw(12) << race[i].bigO
                  << std::fixed << std::setprecision(2)
                  << std::setw(14) << race[i].microseconds
                  << std::setw(14) << race[i].comparisons
                  << std::setw(12) << race[i].swaps
                  << (race[i].verifiedSorted ? "VERIFIED" : "FAILED") << "\n";
    }
}

static int runAutomatedDemo(const std::string& csvPath) {
    printBanner();
    std::cout << "[DEMO MODE] Running full 12-Lab DataForge walkthrough on: " << csvPath << "\n";

    DataForgeEngine engine;
    std::string err;
    if (!engine.loadDataset(csvPath, err)) {
        std::cerr << "[ERROR] " << err << "\n";
        return 1;
    }

    printPreview(engine.dataset(), 8);
    printSummaryStats(engine);

    // Lab 4 & 12: Data Doctor before cleaning
    HealthReport before = engine.runDataDoctor();
    printHealthReport(before);

    // Lab 5: AutoFix ETL Pipeline
    engine.saveSnapshot("raw_initial");
    size_t fixes = engine.runAutoFixPipeline();
    std::cout << "\n[AUTOFIX] Applied " << fixes << " cleaning fixes via Singly Linked List ETL pipeline.\n";
    HealthReport after = engine.runDataDoctor(false);
    printHealthReport(after);

    // Lab 6: Undo & Redo demonstration
    std::string stateLabel;
    if (engine.undo(stateLabel)) {
        std::cout << "  Undo succeeded -> " << stateLabel << " (Rows=" << engine.dataset().rowCount() << ")\n";
    }
    if (engine.redo(stateLabel)) {
        std::cout << "  Redo succeeded -> " << stateLabel << " (Rows=" << engine.dataset().rowCount() << ")\n";
    }

    // Lab 8: Custom Formula & What-If Shock Simulation
    std::string formula = (engine.dataset().domain == DomainType::STOCKS)
                              ? "(Price * (100 + ChangePct)) / 100"
                              : "PM25 * 0.65 + NO2 * 0.35";
    std::string shockCol = (engine.dataset().domain == DomainType::STOCKS) ? "Price" : "PM25";
    double shockPct = (engine.dataset().domain == DomainType::STOCKS) ? -15.0 : -20.0;

    auto baseEval = engine.evaluateFormula(formula);
    auto shockEval = engine.evaluateFormula(formula, shockCol, shockPct);
    std::cout << "\n--- Formula & What-If Simulation (Lab 8 Stacks) ---\n";
    std::cout << "  Infix   : " << baseEval.infix << "\n";
    std::cout << "  Postfix : " << baseEval.postfix << "\n";
    std::cout << "  Prefix  : " << baseEval.prefix << "\n";
    std::cout << "  Baseline Mean : " << std::fixed << std::setprecision(2) << baseEval.stats.mean << "\n";
    std::cout << "  What-If (" << shockPct << "% " << shockCol << ") Mean: " << shockEval.stats.mean << "\n";

    // Lab 7: Circular Linked List Rolling Window Moving Average
    std::string metricCol = (engine.dataset().domain == DomainType::STOCKS) ? "Price" : "AQI";
    auto rolling = engine.computeRollingAverage(metricCol, 5);
    std::cout << "\n--- Sliding Window Moving Average (Lab 7 Circular Linked List, k=5) ---\n";
    size_t rLimit = rolling.size() < 6 ? rolling.size() : 6;
    for (size_t i = 0; i < rLimit; ++i) {
        std::cout << "  " << std::left << std::setw(14) << rolling[i].label
                  << " | Val=" << std::setw(10) << rolling[i].value
                  << " | MA(5)=" << rolling[i].movingAvg << "\n";
    }

    // Lab 11: Top-K via MaxHeap & Range Query via AVLTree
    auto topItems = engine.topK(metricCol, 5, true);
    std::cout << "\n--- Top-5 Highest " << metricCol << " (Lab 11 MaxHeap) ---\n";
    for (size_t i = 0; i < topItems.size(); ++i) {
        std::cout << "  #" << (i + 1) << " " << std::left << std::setw(14) << topItems[i].label
                  << " (" << std::setw(12) << topItems[i].category << ") = " << topItems[i].value << "\n";
    }

    auto rangeHits = engine.avlRangeQuery(metricCol, 100.0, 350.0);
    std::cout << "  AVL Range [100, 350] matched " << rangeHits.size() << " records.\n";

    // Lab 12: GROUPBY Hash Table comparison
    std::string catCol = (engine.dataset().domain == DomainType::STOCKS) ? "Sector" : "Zone";
    auto groups = engine.groupBy(catCol, metricCol);
    std::cout << "\n--- GROUPBY " << catCol << " (Lab 12 Hash Table) ---\n";
    for (size_t i = 0; i < groups.size(); ++i) {
        std::cout << "  " << std::left << std::setw(14) << groups[i].groupKey
                  << " | Count=" << std::setw(4) << groups[i].count
                  << " | Avg=" << std::setw(10) << groups[i].average()
                  << " | Max=" << groups[i].maxVal << "\n";
    }

    // Lab 9 & 10: Streaming CircularQueue + PriorityQueue + BinaryTree Classifier
    auto alerts = engine.streamAndDispatchAlerts(5);
    std::cout << "\n--- Critical Alerts (Lab 9 Circular/Priority Queues + Lab 10 Binary Tree) ---\n";
    for (size_t i = 0; i < alerts.size(); ++i) {
        std::cout << "  [ALERT #" << (i + 1) << "] " << std::left << std::setw(12) << alerts[i].label
                  << " | Sev=" << std::setw(7) << alerts[i].severityScore
                  << " | " << alerts[i].reason << "\n";
    }

    // Lab 12: Correlation Graph BFS/DFS
    auto graph = engine.buildCorrelationGraph();
    auto clusters = graph.findConnectedClusters();
    std::cout << "\n--- Correlation Clusters (Lab 12 Graph BFS/DFS): " << clusters.size() << " clusters ---\n";
    for (size_t c = 0; c < clusters.size() && c < 5; ++c) {
        std::cout << "  Cluster " << (c + 1) << " (" << clusters[c].size() << " nodes): ";
        for (size_t j = 0; j < clusters[c].size(); ++j) {
            if (j > 0) std::cout << ", ";
            std::cout << graph.vertex(clusters[c][j]).label;
        }
        std::cout << "\n";
    }

    // Lab 3 vs Lab 4: Sorting Race
    auto race = engine.runSortingRace(2500);
    printSortingRace(race);

    // Export cleaned CSV, report.json, summary.txt
    if (engine.exportCleanedCSV("exports/cleaned_dataset.csv", err) &&
        engine.exportReports("exports/report.json", "exports/summary.txt", err)) {
        std::cout << "\n[EXPORT] Generated exports/cleaned_dataset.csv, exports/report.json, exports/summary.txt\n";
    } else {
        std::cerr << "[WARN] Export issue: " << err << "\n";
    }

    return 0;
}

static std::string readLinePrompt(const std::string& prompt) {
    std::cout << prompt;
    std::string line;
    std::getline(std::cin, line);
    return trimString(line);
}

int main(int argc, char* argv[]) {
    // Support automated demo mode: DataForge --demo [csv_path]
    if (argc >= 2 && std::string(argv[1]) == "--demo") {
        std::string path = (argc >= 3) ? argv[2] : "data/stocks_market.csv";
        return runAutomatedDemo(path);
    }

    DataForgeEngine engine;
    printBanner();
    std::cout << "Tip: Run with `--demo` for a one-shot showcase + dashboard JSON export.\n";

    while (true) {
        std::cout << "\n======================== MAIN MENU ========================\n";
        std::cout << "  Active Dataset : " << (engine.isLoaded() ? engine.dataset().name : "None")
                  << " | X-Ray Mode: " << (engine.profiler().isEnabled() ? "ON" : "OFF") << "\n";
        std::cout << "-----------------------------------------------------------\n";
        std::cout << "  1. Load CSV Dataset (Stocks / Lahore AQI / Report / Custom)\n";
        std::cout << "  2. Preview Data & Summary Stats (Labs 1, 2, 4)\n";
        std::cout << "  3. Data Doctor Health Check & AutoFix ETL (Labs 4, 5, 12)\n";
        std::cout << "  4. Undo / Redo & Snapshots (Lab 6 Doubly Linked List)\n";
        std::cout << "  5. Formula Evaluator & What-If Simulator (Lab 8 Stacks)\n";
        std::cout << "  6. Smart Queries: Top-K, AVL Range, GROUPBY, Rolling MA (Labs 7, 11, 12)\n";
        std::cout << "  7. Critical Alerts, Signal Tree & Correlation Graph (Labs 9, 10, 12)\n";
        std::cout << "  8. Live 5-Algorithm Sorting Race (Lab 3 vs Lab 4)\n";
        std::cout << "  9. Export Cleaned CSV, report.json & summary.txt\n";
        std::cout << " 10. Toggle X-Ray Complexity Mode\n";
        std::cout << "  0. Exit\n";
        std::cout << "===========================================================\n";

        std::string choice = readLinePrompt("Select option: ");

        if (choice == "0") {
            std::cout << "Exiting DataForge. Goodbye!\n";
            break;
        } else if (choice == "1") {
            std::cout << "  Presets:\n"
                      << "    [a] data/stocks_market.csv (Stock Market Analytics)\n"
                      << "    [b] data/lahore_aqi.csv    (Lahore Weather & AQI Telemetry)\n"
                      << "    [c] data/scanned_report.csv (OCR Scanned Financial Report)\n";
            std::string p = readLinePrompt("Enter preset (a/b/c) or custom CSV path: ");
            if (p == "a" || p == "A") p = "data/stocks_market.csv";
            else if (p == "b" || p == "B") p = "data/lahore_aqi.csv";
            else if (p == "c" || p == "C") p = "data/scanned_report.csv";

            std::string err;
            if (engine.loadDataset(p, err)) {
                std::cout << "[OK] Loaded " << engine.dataset().name << " successfully.\n";
            } else {
                std::cout << "[ERROR] " << err << "\n";
            }
        } else if (choice == "10") {
            engine.profiler().toggle();
            std::cout << "[OK] X-Ray Mode is now " << (engine.profiler().isEnabled() ? "ON" : "OFF") << ".\n";
        } else if (!engine.isLoaded() && choice != "8") {
            std::cout << "[INFO] Please load a dataset first (Option 1).\n";
        } else if (choice == "2") {
            printPreview(engine.dataset(), 12);
            printSummaryStats(engine);
        } else if (choice == "3") {
            HealthReport h = engine.runDataDoctor();
            printHealthReport(h);
            std::cout << "\n  ETL Pipeline Stages (Lab 5 Singly Linked List):\n";
            engine.pipeline().traverse([](size_t idx, const AutoFixStep& s) {
                std::cout << "    " << (idx + 1) << ". [" << s.code << "] " << s.description << "\n";
            });
            std::string yn = readLinePrompt("Run AutoFix ETL Pipeline now? (y/n): ");
            if (yn == "y" || yn == "Y") {
                size_t fixes = engine.runAutoFixPipeline();
                std::cout << "[OK] Applied " << fixes << " automated fixes.\n";
                printHealthReport(engine.runDataDoctor(false));
            }
        } else if (choice == "4") {
            std::cout << "  Timeline (Lab 6 Doubly Linked List):\n";
            engine.history().traverseTimeline([](size_t idx, const std::string& lbl, bool isCur) {
                std::cout << "    " << (isCur ? "-> " : "   ") << idx << ": " << lbl << "\n";
            });
            std::string sub = readLinePrompt("Action [u=Undo, r=Redo, s=Save Snapshot, l=Load Snapshot]: ");
            std::string lbl;
            if (sub == "u" || sub == "U") {
                if (!engine.undo(lbl)) std::cout << "[INFO] Already at oldest state.\n";
            } else if (sub == "r" || sub == "R") {
                if (!engine.redo(lbl)) std::cout << "[INFO] Already at latest state.\n";
            } else if (sub == "s" || sub == "S") {
                std::string name = readLinePrompt("Snapshot name: ");
                engine.saveSnapshot(name);
                std::cout << "[OK] Snapshot '" << name << "' saved.\n";
            } else if (sub == "l" || sub == "L") {
                std::string name = readLinePrompt("Snapshot name to restore: ");
                if (engine.restoreSnapshot(name)) std::cout << "[OK] Restored '" << name << "'.\n";
                else std::cout << "[ERROR] Snapshot not found.\n";
            }
        } else if (choice == "5") {
            std::string expr = readLinePrompt("Enter Infix formula (e.g. (Price * ChangePct) / (Volatility + 1)): ");
            std::string shockCol = readLinePrompt("Optional What-If column to shock (leave blank for none): ");
            double shockPct = 0.0;
            if (!shockCol.empty()) {
                std::string pctStr = readLinePrompt("Shock percentage (e.g. -15 for -15%): ");
                tryParseDouble(pctStr, shockPct);
            }
            try {
                auto base = engine.evaluateFormula(expr);
                std::cout << "  Postfix : " << base.postfix << "\n";
                std::cout << "  Prefix  : " << base.prefix << "\n";
                std::cout << "  Baseline -> Min=" << base.stats.minVal
                          << " Mean=" << base.stats.mean << " Max=" << base.stats.maxVal << "\n";
                if (!shockCol.empty()) {
                    auto shocked = engine.evaluateFormula(expr, shockCol, shockPct);
                    std::cout << "  What-If (" << shockPct << "% " << shockCol << ") -> Min="
                              << shocked.stats.minVal << " Mean=" << shocked.stats.mean
                              << " Max=" << shocked.stats.maxVal << "\n";
                }
            } catch (const std::exception& ex) {
                std::cout << "[ERROR] Formula error: " << ex.what() << "\n";
            }
        } else if (choice == "6") {
            std::string col = readLinePrompt("Numeric column name (e.g. Price, AQI, Revenue_PKR_M): ");
            auto top = engine.topK(col, 5, true);
            std::cout << "\n  Top-5 Highest " << col << ":\n";
            for (size_t i = 0; i < top.size(); ++i) {
                std::cout << "    #" << (i + 1) << " " << top[i].label << " = " << top[i].value << "\n";
            }
            std::string loStr = readLinePrompt("AVL Range Query lower bound: ");
            std::string hiStr = readLinePrompt("AVL Range Query upper bound: ");
            double lo = 0.0, hi = 1000.0;
            tryParseDouble(loStr, lo);
            tryParseDouble(hiStr, hi);
            auto hits = engine.avlRangeQuery(col, lo, hi);
            std::cout << "  AVL Range [" << lo << ", " << hi << "] found " << hits.size() << " rows.\n";

            std::string catCol = readLinePrompt("GROUPBY category column (e.g. Sector, Zone, Department): ");
            auto groups = engine.groupBy(catCol, col);
            for (size_t i = 0; i < groups.size(); ++i) {
                std::cout << "    " << std::left << std::setw(14) << groups[i].groupKey
                          << " | Count=" << groups[i].count
                          << " | Avg=" << groups[i].average() << "\n";
            }
            auto ma = engine.computeRollingAverage(col, 5);
            if (!ma.empty()) {
                std::cout << "  Final 5-Point Rolling Moving Average: " << ma[ma.size() - 1].movingAvg << "\n";
            }
        } else if (choice == "7") {
            auto alerts = engine.streamAndDispatchAlerts(6);
            std::cout << "\n  Dispatched Priority Alerts:\n";
            for (size_t i = 0; i < alerts.size(); ++i) {
                std::cout << "    #" << (i + 1) << " " << alerts[i].label
                          << " | Severity=" << alerts[i].severityScore
                          << " | " << alerts[i].reason << "\n";
            }
            std::cout << "\n  Signal Classifier Tree In-Order Rules (Lab 10):\n";
            auto rules = engine.classifier().inOrder();
            for (size_t i = 0; i < rules.size(); ++i) {
                std::cout << "    [>= " << rules[i].threshold << "] " << rules[i].signalLabel
                          << " -> " << rules[i].recommendation << "\n";
            }
            auto graph = engine.buildCorrelationGraph();
            auto clusters = graph.findConnectedClusters();
            std::cout << "\n  Discovered " << clusters.size() << " Correlation Clusters (BFS/DFS).\n";
        } else if (choice == "8") {
            auto race = engine.runSortingRace(2500);
            printSortingRace(race);
        } else if (choice == "9") {
            std::string err;
            if (engine.exportCleanedCSV("exports/cleaned_dataset.csv", err) &&
                engine.exportReports("exports/report.json", "exports/summary.txt", err)) {
                std::cout << "[OK] Exported:\n"
                          << "  - exports/cleaned_dataset.csv\n"
                          << "  - exports/report.json (load this in dashboard/index.html!)\n"
                          << "  - exports/summary.txt\n";
            } else {
                std::cout << "[ERROR] " << err << "\n";
            }
        } else {
            std::cout << "[INFO] Invalid option.\n";
        }
    }
    return 0;
}

