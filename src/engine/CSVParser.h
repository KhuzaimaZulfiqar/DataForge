#ifndef DATAFORGE_CSV_PARSER_H
#define DATAFORGE_CSV_PARSER_H

// =============================================================================
// Pure C++ (Zero-STL) CSV Reader & Writer
// Handles quoted fields, escaped quotes, CRLF/LF line endings, and empty cells.
// =============================================================================

#include <fstream>
#include <string>
#include "../ds/DynamicArray.h"
#include "../ds/DataModels.h"

namespace dataforge {

class CSVParser {
public:
    static DynamicArray<std::string> parseLine(const std::string& line) {
        DynamicArray<std::string> fields;
        std::string current;
        bool inQuotes = false;

        for (size_t i = 0; i < line.size(); ++i) {
            char c = line[i];
            if (c == '\r') continue;

            if (inQuotes) {
                if (c == '"') {
                    if (i + 1 < line.size() && line[i + 1] == '"') {
                        current.push_back('"');
                        ++i;
                    } else {
                        inQuotes = false;
                    }
                } else {
                    current.push_back(c);
                }
            } else {
                if (c == '"') {
                    inQuotes = true;
                } else if (c == ',') {
                    fields.pushBack(trimString(current));
                    current.clear();
                } else {
                    current.push_back(c);
                }
            }
        }
        fields.pushBack(trimString(current));
        return fields;
    }

    static std::string escapeField(const std::string& field) {
        bool needsQuotes = false;
        for (size_t i = 0; i < field.size(); ++i) {
            char c = field[i];
            if (c == ',' || c == '"' || c == '\n' || c == '\r') {
                needsQuotes = true;
                break;
            }
        }
        if (!needsQuotes) return field;

        std::string out = "\"";
        for (size_t i = 0; i < field.size(); ++i) {
            if (field[i] == '"') out += "\"\"";
            else out.push_back(field[i]);
        }
        out += "\"";
        return out;
    }

    static bool loadCSV(const std::string& filepath, Dataset& outDataset, std::string& outError) {
        std::ifstream file(filepath.c_str());
        if (!file.is_open()) {
            outError = "Unable to open CSV file: " + filepath;
            return false;
        }

        Dataset ds;
        ds.sourcePath = filepath;

        // Extract basename as dataset name
        size_t slashPos = filepath.find_last_of("/\\");
        ds.name = (slashPos == std::string::npos) ? filepath : filepath.substr(slashPos + 1);

        std::string line;
        bool headerRead = false;
        int rowId = 1;

        while (std::getline(file, line)) {
            if (trimString(line).empty()) continue;

            DynamicArray<std::string> fields = parseLine(line);
            if (!headerRead) {
                for (size_t i = 0; i < fields.size(); ++i) {
                    ds.columns.pushBack(Column(fields[i]));
                }
                headerRead = true;
            } else {
                DataRow row(rowId++);
                for (size_t i = 0; i < ds.columns.size(); ++i) {
                    if (i < fields.size()) {
                        row.cells.pushBack(fields[i]);
                    } else {
                        row.cells.pushBack("");
                    }
                }
                ds.rows.pushBack(row);
            }
        }

        if (!headerRead || ds.columns.empty()) {
            outError = "CSV file has no header row: " + filepath;
            return false;
        }

        ds.inferSchema();
        outDataset = ds;
        return true;
    }

    static bool saveCSV(const std::string& filepath, const Dataset& ds, std::string& outError) {
        std::ofstream file(filepath.c_str());
        if (!file.is_open()) {
            outError = "Unable to open output CSV for writing: " + filepath;
            return false;
        }

        for (size_t c = 0; c < ds.columns.size(); ++c) {
            if (c > 0) file << ",";
            file << escapeField(ds.columns[c].name);
        }
        file << "\n";

        for (size_t r = 0; r < ds.rows.size(); ++r) {
            for (size_t c = 0; c < ds.columns.size(); ++c) {
                if (c > 0) file << ",";
                file << escapeField(ds.rows[r].getCell(c));
            }
            file << "\n";
        }
        return true;
    }
};

} // namespace dataforge

#endif // DATAFORGE_CSV_PARSER_H

