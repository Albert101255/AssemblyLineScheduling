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

std::vector<std::string> splitCSVLine(const std::string& line) {
    std::vector<std::string> fields;
    std::string field;
    bool inQuotes = false;

    for (char c : line) {
        if (c == '"') {
            inQuotes = !inQuotes;
        } else if (c == ',' && !inQuotes) {
            fields.push_back(trim(field));
            field.clear();
        } else {
            field.push_back(c);
        }
    }
    fields.push_back(trim(field));
    return fields;
}

bool parsePositiveInt(const std::string& s, int& outVal) {
    if (s.empty()) return false;
    try {
        std::size_t pos = 0;
        int val = std::stoi(s, &pos);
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
        // If line does not look like a header, process it as data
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
        std::vector<std::string> fields = splitCSVLine(trimmed);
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

        if (!parsePositiveInt(fields[2], o.quantity)) {
            ++result.invalidRows;
            result.errors.push_back("Line " + std::to_string(lineNumber) +
                                    ": invalid quantity '" + fields[2] + "'.");
            continue;
        }

        if (!Order::parseTimeHHMM(fields[3], o.arrivalTime)) {
            ++result.invalidRows;
            result.errors.push_back("Line " + std::to_string(lineNumber) +
                                    ": invalid arrival_time '" + fields[3] + "' (expected HH:MM >= 08:00).");
            continue;
        }

        if (!parsePositiveInt(fields[4], o.processingTimePerUnit)) {
            ++result.invalidRows;
            result.errors.push_back("Line " + std::to_string(lineNumber) +
                                    ": invalid processing_time_per_unit '" + fields[4] + "'.");
            continue;
        }

        if (!Order::parseTimeHHMM(fields[5], o.deadline)) {
            ++result.invalidRows;
            result.errors.push_back("Line " + std::to_string(lineNumber) +
                                    ": invalid deadline '" + fields[5] + "' (expected HH:MM >= 08:00).");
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

    int arrival = 0;
    for (std::size_t i = 0; i < numOrders; ++i) {
        if (i > 0) {
            // Mix of overlapping arrivals and idle gaps
            int gapPattern[] = {5, 10, 0, 15, 25, 8, 40, 6};
            arrival += gapPattern[i % 8];
        }
        int qty = 5 + static_cast<int>((i * 7) % 20);
        int procPerUnit = 1 + static_cast<int>(i % 4);
        int dur = qty * procPerUnit;
        // Alternate tight and comfortable deadlines
        int slack = (i % 3 == 1) ? (dur / 2 + 5) : (dur + 25 + static_cast<int>((i % 5) * 10));
        int deadline = arrival + slack;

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
