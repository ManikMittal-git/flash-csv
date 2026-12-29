#include <chrono>
#include <cmath>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include <string_view>

#include <flashcsv/flashcsv.hpp>

namespace {

using Clock = std::chrono::steady_clock;

void generate_dataset(const std::string& path, std::size_t num_rows) {
    if (std::filesystem::exists(path)) {
        return;
    }
    std::cout << "Generating " << num_rows << " rows at " << path << "...\n";
    std::ofstream out(path, std::ios::binary);
    if (!out) {
        std::cerr << "Failed to create " << path << "\n";
        std::exit(1);
    }

    // Buffer writes in ~1 MB chunks so generation takes < 1 second
    std::string buf;
    buf.reserve(1 << 20);
    buf += "timestamp,ticker,price,qty\n";

    constexpr std::string_view kTickers[] = {"AAPL", "NVDA", "MSFT", "GOOG", "META", "AMZN", "TSLA", "JPM"};
    for (std::size_t i = 0; i < num_rows; ++i) {
        std::uint64_t ts = 1700000000ULL + i;
        std::string_view ticker = kTickers[i & 7];
        int price_whole = 100 + static_cast<int>(i % 900);
        int price_cents = static_cast<int>((i * 37) % 100);
        int qty = 10 + static_cast<int>((i * 13) % 500);

        buf += std::to_string(ts);
        buf += ',';
        buf += ticker;
        buf += ',';
        buf += std::to_string(price_whole);
        buf += '.';
        if (price_cents < 10) buf += '0';
        buf += std::to_string(price_cents);
        buf += ',';
        buf += std::to_string(qty);
        buf += '\n';

        if (buf.size() >= (1 << 20)) {
            out.write(buf.data(), static_cast<std::streamsize>(buf.size()));
            buf.clear();
        }
    }
    if (!buf.empty()) {
        out.write(buf.data(), static_cast<std::streamsize>(buf.size()));
    }
}

struct BenchResult {
    double elapsed_ms;
    double mb_per_sec;
    double m_rows_per_sec;
    double notional;
    std::size_t rows;
};

void print_row(std::string_view name, const BenchResult& r, double baseline_ms) {
    double speedup = baseline_ms / r.elapsed_ms;
    std::cout << std::left << std::setw(32) << name
              << std::right << std::fixed
              << std::setw(10) << std::setprecision(1) << r.elapsed_ms << " ms"
              << std::setw(11) << std::setprecision(1) << r.mb_per_sec << " MB/s"
              << std::setw(10) << std::setprecision(2) << r.m_rows_per_sec << " M/s"
              << std::setw(9) << std::setprecision(2) << speedup << "x\n";
}

// 1. Standard C++ baseline: ifstream + getline + stringstream + stod/stoll
BenchResult run_baseline(const std::string& path, double file_mb) {
    auto t0 = Clock::now();
    std::ifstream in(path);
    std::string line;
    std::getline(in, line); // skip header

    double notional = 0.0;
    std::size_t rows = 0;
    std::string tok;
    while (std::getline(in, line)) {
        std::stringstream ss(line);
        std::getline(ss, tok, ','); // timestamp
        std::getline(ss, tok, ','); // ticker
        std::getline(ss, tok, ','); // price
        double price = std::stod(tok);
        std::getline(ss, tok, ','); // qty
        std::int64_t qty = std::stoll(tok);

        notional += price * static_cast<double>(qty);
        ++rows;
    }
    auto t1 = Clock::now();
    double ms = std::chrono::duration<double, std::milli>(t1 - t0).count();
    double sec = ms / 1000.0;
    return {ms, file_mb / sec, (static_cast<double>(rows) / 1e6) / sec, notional, rows};
}

// 2. flashcsv structural scan (iterate every row & field, no numeric conversion)
BenchResult run_flashcsv_scan(const std::string& path, double file_mb) {
    auto t0 = Clock::now();
    auto file = flashcsv::MappedFile::open(path);
    if (!file) {
        std::cerr << "MappedFile::open failed\n";
        std::exit(1);
    }

    std::size_t total_bytes = 0;
    std::size_t rows = 0;
    flashcsv::Parser parser(file.value().view());
    auto row_it = parser.begin();
    auto row_end = parser.end();
    if (row_it != row_end) ++row_it; // skip header

    for (; row_it != row_end; ++row_it) {
        for (flashcsv::Field f : *row_it) {
            total_bytes += f.size();
        }
        ++rows;
    }
    auto t1 = Clock::now();
    double ms = std::chrono::duration<double, std::milli>(t1 - t0).count();
    double sec = ms / 1000.0;
    return {ms, file_mb / sec, (static_cast<double>(rows) / 1e6) / sec, static_cast<double>(total_bytes), rows};
}

BenchResult run_flashcsv_quant(const std::string& path, double file_mb) {
    auto t0 = Clock::now();
    auto file = flashcsv::MappedFile::open(path);
    if (!file) {
        std::cerr << "MappedFile::open failed\n";
        std::exit(1);
    }

    double notional = 0.0;
    std::size_t rows = 0;
    flashcsv::Parser parser(file.value().view());
    auto row_it = parser.begin();
    auto row_end = parser.end();
    if (row_it != row_end) ++row_it; // skip header

    for (; row_it != row_end; ++row_it) {
        flashcsv::Row row = *row_it;
        auto it = row.begin();
        ++it; // skip timestamp
        ++it; // skip ticker
        auto price = (*it).as<double>();
        ++it;
        auto qty = (*it).as<std::int64_t>();
        if (price && qty) {
            notional += price.value() * static_cast<double>(qty.value());
        }
        ++rows;
    }
    auto t1 = Clock::now();
    double ms = std::chrono::duration<double, std::milli>(t1 - t0).count();
    double sec = ms / 1000.0;
    return {ms, file_mb / sec, (static_cast<double>(rows) / 1e6) / sec, notional, rows};
}

} // namespace

int main() {
    const std::string path = "data/ticks_large.csv";
    constexpr std::size_t kRows = 5'000'000;

    generate_dataset(path, kRows);
    double file_mb = static_cast<double>(std::filesystem::file_size(path)) / (1024.0 * 1024.0);
    std::cout << "Dataset: " << path << " (" << std::fixed << std::setprecision(1)
              << file_mb << " MB, " << kRows << " rows)\n\n";

    // Warm up OS page cache so we measure parsing speed, not cold disk I/O
    {
        auto warmup = flashcsv::MappedFile::open(path);
        volatile std::size_t sink = 0;
        if (warmup) {
            auto v = warmup.value().view();
            for (std::size_t i = 0; i < v.size(); i += 4096) sink += static_cast<unsigned char>(v[i]);
        }
    }

    auto base  = run_baseline(path, file_mb);
    auto scan  = run_flashcsv_scan(path, file_mb);
    auto quant = run_flashcsv_quant(path, file_mb);

    std::cout << std::left << std::setw(32) << "Workload"
              << std::right << std::setw(13) << "Elapsed"
              << std::setw(16) << "Throughput"
              << std::setw(14) << "Rows/sec"
              << std::setw(10) << "Speedup\n";
    std::cout << std::string(85, '-') << "\n";

    print_row("std::ifstream + stringstream", base, base.elapsed_ms);
    print_row("flashcsv (quant: as<double/i64>)", quant, base.elapsed_ms);
    print_row("flashcsv (structural scan only)", scan, base.elapsed_ms);

    std::cout << "\nVerification:\n"
              << "  Rows match:     " << (base.rows == quant.rows ? "YES" : "NO")
              << " (" << quant.rows << ")\n"
              << "  Notional match: "
              << (std::abs(base.notional - quant.notional) / base.notional < 1e-9 ? "YES" : "NO")
              << " (sum = " << std::setprecision(2) << quant.notional << ")\n"
              << "  Scan bytes:     " << static_cast<std::size_t>(scan.notional) << "\n";

    return 0;
}