#ifndef DATAFORGE_DATA_MODELS_H
#define DATAFORGE_DATA_MODELS_H

// =============================================================================
// Lab 1: OOP Classes & Structs
// Role in DataForge: Encapsulates DataRow, Column, Dataset, Token, AnomalyAlert,
//                    HealthReport, and X-Ray benchmark structures with clean
//                    member functions and Zero-STL storage.
// =============================================================================

#include <string>
#include <sstream>
#include <cmath>
#include <cctype>
#include "DynamicArray.h"

namespace dataforge {

// Trim whitespace helper (Zero-STL)
inline std::string trimString(const std::string& s) {
    size_t start = 0;
    while (start < s.size() && std::isspace(static_cast<unsigned char>(s[start]))) {
        ++start;
    }
    size_t end = s.size();
    while (end > start && std::isspace(static_cast<unsigned char>(s[end - 1]))) {
        --end;
    }
    return s.substr(start, end - start);
}

inline std::string toLowerString(const std::string& s) {
    std::string out = s;
    for (size_t i = 0; i < out.size(); ++i) {
        out[i] = static_cast<char>(std::tolower(static_cast<unsigned char>(out[i])));
    }
    return out;
}

inline bool isMissingToken(const std::string& raw) {
    std::string t = toLowerString(trimString(raw));
    return t.empty() || t == "null" || t == "nan" || t == "n/a" || t == "na" || t == "-";
}

inline bool tryParseDouble(const std::string& raw, double& outVal) {
    std::string t = trimString(raw);
    if (isMissingToken(t)) return false;
    std::istringstream iss(t);
    double val = 0.0;
    iss >> val;
    if (iss.fail()) return false;
    char leftover = '\0';
    if (iss >> leftover) return false;
    if (std::isnan(val) || std::isinf(val)) return false;
    outVal = val;
    return true;
}

enum class DomainType {
    STOCKS,
    WEATHER_AQI,
    GENERAL_REPORT
};

inline std::string domainToString(DomainType d) {
    switch (d) {
        case DomainType::STOCKS: return "Stock Market Analytics";
        case DomainType::WEATHER_AQI: return "Weather / Air Quality (Lahore AQI)";
        default: return "General Tabular / Cleaned Report";
    }
}

// Encapsulates a single tabular record
class DataRow {
public:
    int id;
    DynamicArray<std::string> cells;

    DataRow() : id(0) {}
    explicit DataRow(int rowId) : id(rowId) {}

    size_t columnCount() const { return cells.size(); }

    std::string getCell(size_t colIdx) const {
        if (colIdx >= cells.size()) return "";
        return cells[colIdx];
    }

    void setCell(size_t colIdx, const std::string& val) {
        if (colIdx >= cells.size()) {
            cells.resize(colIdx + 1, "");
        }
        cells[colIdx] = val;
    }

    double getNumeric(size_t colIdx, double fallback = 0.0) const {
        double v = fallback;
        if (colIdx < cells.size() && tryParseDouble(cells[colIdx], v)) {
            return v;
        }
        return fallback;
    }

    bool isCellMissing(size_t colIdx) const {
        if (colIdx >= cells.size()) return true;
        return isMissingToken(cells[colIdx]);
    }

    // Build canonical signature for exact duplicate detection
    std::string fingerprint() const {
        std::string fp;
        for (size_t i = 0; i < cells.size(); ++i) {
            if (i > 0) fp += "|";
            fp += trimString(cells[i]);
        }
        return fp;
    }
};

// Encapsulates schema metadata for one column
struct Column {
    std::string name;
    bool isNumeric;
    bool isSensitive;
    size_t missingCount;

    Column() : name(""), isNumeric(false), isSensitive(false), missingCount(0) {}
    explicit Column(const std::string& colName)
        : name(colName), isNumeric(false), isSensitive(false), missingCount(0) {}
};

// Encapsulates an entire in-memory CSV table
class Dataset {
public:
    std::string name;
    std::string sourcePath;
    DomainType domain;
    DynamicArray<Column> columns;
    DynamicArray<DataRow> rows;

    Dataset() : name("Untitled"), sourcePath(""), domain(DomainType::GENERAL_REPORT) {}

    size_t rowCount() const { return rows.size(); }
    size_t colCount() const { return columns.size(); }
    bool empty() const { return rows.empty() || columns.empty(); }

    int findColumnIndex(const std::string& colName) const {
        std::string target = toLowerString(trimString(colName));
        for (size_t i = 0; i < columns.size(); ++i) {
            if (toLowerString(trimString(columns[i].name)) == target) {
                return static_cast<int>(i);
            }
        }
        return -1;
    }

    void inferSchema() {
        for (size_t c = 0; c < columns.size(); ++c) {
            size_t numericHits = 0;
            size_t nonMissing = 0;
            size_t missing = 0;
            for (size_t r = 0; r < rows.size(); ++r) {
                if (rows[r].isCellMissing(c)) {
                    ++missing;
                } else {
                    ++nonMissing;
                    double tmp = 0.0;
                    if (tryParseDouble(rows[r].getCell(c), tmp)) {
                        ++numericHits;
                    }
                }
            }
            columns[c].missingCount = missing;
            columns[c].isNumeric = (nonMissing > 0 && numericHits * 10 >= nonMissing * 8);

            std::string lower = toLowerString(columns[c].name);
            columns[c].isSensitive =
                (lower.find("email") != std::string::npos) ||
                (lower.find("cnic") != std::string::npos) ||
                (lower.find("account") != std::string::npos) ||
                (lower.find("broker") != std::string::npos) ||
                (lower.find("phone") != std::string::npos) ||
                (lower.find("ssn") != std::string::npos);
        }

        // Auto-detect domain from column names
        if (findColumnIndex("Symbol") != -1 && findColumnIndex("Price") != -1) {
            domain = DomainType::STOCKS;
        } else if (findColumnIndex("AQI") != -1 || findColumnIndex("PM25") != -1) {
            domain = DomainType::WEATHER_AQI;
        } else {
            domain = DomainType::GENERAL_REPORT;
        }
    }

    DynamicArray<double> extractNumericColumn(size_t colIdx) const {
        DynamicArray<double> values;
        for (size_t r = 0; r < rows.size(); ++r) {
            double v = 0.0;
            if (tryParseDouble(rows[r].getCell(colIdx), v)) {
                values.pushBack(v);
            }
        }
        return values;
    }
};

// Lab 8 Expression Token
enum class TokenType {
    NUMBER,
    VARIABLE,
    OPERATOR,
    LEFT_PAREN,
    RIGHT_PAREN
};

struct Token {
    TokenType type;
    std::string text;
    double numericValue;

    Token() : type(TokenType::NUMBER), text(""), numericValue(0.0) {}
    Token(TokenType t, const std::string& txt, double val = 0.0)
        : type(t), text(txt), numericValue(val) {}
};

// Lab 9 & 11 Anomaly / Risk Alert
struct AnomalyAlert {
    int rowIndex;
    std::string label;
    std::string category;
    std::string reason;
    double severityScore; // Higher = more critical
    double metricValue;

    AnomalyAlert()
        : rowIndex(-1), label(""), category(""), reason(""),
          severityScore(0.0), metricValue(0.0) {}

    AnomalyAlert(int idx, const std::string& lbl, const std::string& cat,
                 const std::string& rsn, double sev, double val)
        : rowIndex(idx), label(lbl), category(cat), reason(rsn),
          severityScore(sev), metricValue(val) {}

    bool operator<(const AnomalyAlert& other) const {
        return severityScore < other.severityScore;
    }
    bool operator>(const AnomalyAlert& other) const {
        return severityScore > other.severityScore;
    }
};

// Data Doctor Health Diagnostic Result
struct HealthReport {
    double healthScore; // 0 - 100
    size_t totalRows;
    size_t totalCells;
    size_t missingCells;
    size_t duplicateRows;
    size_t extremeSpikes;
    size_t sensitiveColumns;

    HealthReport()
        : healthScore(100.0), totalRows(0), totalCells(0), missingCells(0),
          duplicateRows(0), extremeSpikes(0), sensitiveColumns(0) {}
};

// Sorting Race benchmark result
struct SortRaceResult {
    std::string algorithmName;
    std::string bigO;
    double microseconds;
    size_t comparisons;
    size_t swaps;
    bool verifiedSorted;

    SortRaceResult()
        : algorithmName(""), bigO(""), microseconds(0.0),
          comparisons(0), swaps(0), verifiedSorted(false) {}
};

} // namespace dataforge

#endif // DATAFORGE_DATA_MODELS_H

