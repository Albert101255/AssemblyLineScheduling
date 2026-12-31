#include "CSVHandler.h"
#include <algorithm>
#include <fstream>
#include <iomanip>
#include <sstream>

namespace assembly {

namespace {

std::string trim(const std::string& s) {
    std::size_t start = s.find_first_not_of(" \t\r\n");
    if (start == std::string::npos) return "";
    std::size_t end = s.find_last_not_of(" \t\r\n");
    return s.substr(start, end - start + 1);
}

// RFC-4180-style CSV line splitter:
// - Decodes escaped quotes ("") inside quoted fields into a single literal quote (").
// - Rejects malformed unmatched quotes or unexpected characters after a closing quote.
bool splitCSVLine(const std::string& line, std::vector<std::string>& outFields,
                  std::string& outError) {
    outFields.clear();
    std::string field;
    bool inQuotes = false;
    bool fieldWasQuoted = false;
    bool expectingSeparator = false;

    for (std::size_t i = 0; i < line.size(); ++i) {
        char c = line[i];

        if (inQuotes) {
            if (c == '"') {
                if (i + 1 < line.size() && line[i + 1] == '"') {
                    // Escaped double quote ("") -> literal '"'
                    field.push_back('"');
                    ++i;
                } else {
                    inQuotes = false;
                    expectingSeparator = true;
                }
            } else {
                field.push_back(c);
            }
        } else if (expectingSeparator) {
            if (c == ',') {
                outFields.push_back(fieldWasQuoted ? field : trim(field));
                field.clear();
                fieldWasQuoted = false;
                expectingSeparator = false;
            } else if (c == ' ' || c == '\t' || c == '\r') {
                // Allow trailing whitespace after closing quote
            } else {
                outError = "unexpected character after closing quote";
                return false;
            }
        } else {
            if (c == '"') {
                if (!trim(field).empty()) {
                    outError = "unexpected quote inside unquoted field";
                    return false;
                }
                field.clear();
                inQuotes = true;
                fieldWasQuoted = true;
            } else if (c == ',') {
                outFields.push_back(trim(field));
                field.clear();
                fieldWasQuoted = false;
            } else {
                field.push_back(c);
            }
        }
    }

    if (inQuotes) {
        outError = "unmatched double quote in CSV line";
        return false;
    }

    outFields.push_back(fieldWasQuoted ? field : trim(field));
    return true;
}

bool parsePositiveLongLong(const std::string& s, long long& outVal) {
    if (s.empty()) return false;
    try {
        std::size_t pos = 0;
        long long val = std::stoll(s, &pos);
        if (pos != s.size() || val <= 0) return false;
        outVal = val;
        return true;
    } catch (...) {
        return false;
    }
}

std::string escapeCSV(const std::string& field) {
    if (field.find(',') != std::string::npos || field.find('"') != std::string::npos) {
        std::string escaped = "\"";
        for (char c : field) {
            if (c == '"') escaped += "\"\"";
            else escaped.push_back(c);
        }
        escaped.push_back('"');
        return escaped;
    }
    return field;
}

} // namespace

CSVImportResult CSVHandler::importOrders(const std::string& filePath,
                                         std::size_t maxOrders) {
    CSVImportResult result;
    std::ifstream file(filePath);
    if (!file.is_open()) {
        result.fileOpened = false;
        result.errors.push_back("Could not open CSV file: " + filePath);
        return result;
    }
    result.fileOpened = true;

    std::string line;
    std::size_t lineNumber = 0;

    // Read header line if present
    if (std::getline(file, line)) {
        ++lineNumber;
        std::string first = trim(line);
        // If line does not look like a header, rewind and process it as data
        if (first.find("order_id") == std::string::npos && !first.empty()) {
            file.clear();
            file.seekg(0);
            lineNumber = 0;
        }
    }

    while (std::getline(file, line)) {
        ++lineNumber;
        std::string trimmed = trim(line);
        if (trimmed.empty()) continue;

        if (maxOrders > 0 && result.validRows >= maxOrders) {
            break;
        }

        ++result.totalRows;
        std::vector<std::string> fields;
        std::string parseError;
        if (!splitCSVLine(trimmed, fields, parseError)) {
            ++result.invalidRows;
            result.errors.push_back("Line " + std::to_string(lineNumber) +
                                    ": malformed CSV (" + parseError + ").");
            continue;
        }

        if (fields.size() != 6) {
            ++result.invalidRows;
            result.errors.push_back("Line " + std::to_string(lineNumber) +
                                    ": expected 6 fields, got " +
                                    std::to_string(fields.size()) + ".");
            continue;
        }

        Order o;
        o.orderId = fields[0];
        o.productName = fields[1];

        if (!parsePositiveLongLong(fields[2], o.quantity)) {
            ++result.invalidRows;
            result.errors.push_back("Line " + std::to_string(lineNumber) +
                                    ": invalid quantity '" + fields[2] + "'.");
            continue;
        }

        if (!Order::parseTimeHHMM(fields[3], o.arrivalTime)) {
            ++result.invalidRows;
            result.errors.push_back("Line " + std::to_string(lineNumber) +
                                    ": invalid arrival_time '" + fields[3] + "' (expected valid 24h HH:MM >= 08:00).");
            continue;
        }

        if (!parsePositiveLongLong(fields[4], o.processingTimePerUnit)) {
            ++result.invalidRows;
            result.errors.push_back("Line " + std::to_string(lineNumber) +
                                    ": invalid processing_time_per_unit '" + fields[4] + "'.");
            continue;
        }

        if (!Order::parseTimeHHMM(fields[5], o.deadline)) {
            ++result.invalidRows;
            result.errors.push_back("Line " + std::to_string(lineNumber) +
                                    ": invalid deadline '" + fields[5] + "' (expected valid 24h HH:MM >= 08:00).");
            continue;
        }

        std::string validationError;
        if (!o.validate(validationError)) {
            ++result.invalidRows;
            result.errors.push_back("Line " + std::to_string(lineNumber) +
                                    ": " + validationError);
            continue;
        }

        o.processingDuration = o.calculateDuration();
        result.orders.push_back(o);
        ++result.validRows;
    }

    // Stable sort by arrival time so FIFO matches arrival order even if CSV is unsorted.
    std::stable_sort(result.orders.begin(), result.orders.end(),
                     [](const Order& a, const Order& b) {
                         return a.arrivalTime < b.arrivalTime;
                     });

    return result;
}

bool CSVHandler::exportCompletionReport(const std::string& filePath,
                                        const std::vector<Order>& completedOrders,
                                        std::string& errorMessage) {
    std::ofstream file(filePath);
    if (!file.is_open()) {
        errorMessage = "Could not open output file for writing: " + filePath;
        return false;
    }

    file << "order_id,product_name,quantity,arrival_time,start_time,processing_duration,"
            "completion_time,waiting_time,turnaround_time,deadline,deadline_status\n";

    for (const Order& o : completedOrders) {
        file << escapeCSV(o.orderId) << ','
             << escapeCSV(o.productName) << ','
             << o.quantity << ','
             << Order::formatTimeHHMM(o.arrivalTime) << ','
             << Order::formatTimeHHMM(o.startTime) << ','
             << o.processingDuration << ','
             << Order::formatTimeHHMM(o.completionTime) << ','
             << o.waitingTime << ','
             << o.turnaroundTime << ','
             << Order::formatTimeHHMM(o.deadline) << ','
             << Order::deadlineStatusToString(o.deadlineStatus) << '\n';
    }

    return true;
}

bool CSVHandler::generateSampleDataset(const std::string& filePath,
                                       std::size_t numOrders,
                                       std::string& errorMessage) {
    std::ofstream file(filePath);
    if (!file.is_open()) {
        errorMessage = "Could not create sample dataset file: " + filePath;
        return false;
    }

    const std::vector<std::string> products = {
        "Sensor Control PCB",
        "Power Supply Board",
        "Motor Driver PCB",
        "IoT Gateway Board",
        "LED Matrix Controller",
        "RF Transceiver PCB",
        "BMS Protection Board",
        "Audio Amplifier PCB"
    };

    file << "order_id,product_name,quantity,arrival_time,processing_time_per_unit,deadline\n";

    long long arrival = 0;
    for (std::size_t i = 0; i < numOrders; ++i) {
        if (i > 0) {
            long long gapPattern[] = {5, 10, 0, 15, 25, 8, 40, 6};
            arrival += gapPattern[i % 8];
        }
        long long qty = 5 + static_cast<long long>((i * 7) % 20);
        long long procPerUnit = 1 + static_cast<long long>(i % 4);
        long long dur = qty * procPerUnit;
        long long slack = (i % 3 == 1) ? (dur / 2 + 5) : (dur + 25 + static_cast<long long>((i % 5) * 10));
        long long deadline = arrival + slack;

        std::ostringstream id;
        id << "ORD-" << std::setfill('0') << std::setw(3) << (i + 1);

        file << id.str() << ','
             << products[i % products.size()] << ','
             << qty << ','
             << Order::formatTimeHHMM(arrival) << ','
             << procPerUnit << ','
             << Order::formatTimeHHMM(deadline) << '\n';
    }

    return true;
}

} // namespace assembly
