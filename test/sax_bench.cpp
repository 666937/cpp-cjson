#ifdef _WIN32
#include <windows.h>
#endif
#include "myminjson.h"
#include "sax.h"
#include <chrono>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <string>

// ============ 虚接口版回调（当前 sax.h 的写法） ============
struct CountSax : public SaxHandler {
    long long count = 0;
    void on_object_start() override { ++count; }
    void on_object_end() override { ++count; }
    void on_array_start() override { ++count; }
    void on_array_end() override { ++count; }
    void on_null() override { ++count; }
    void on_document_end() override { ++count; }
    void on_string(const std::string&) override { ++count; }
    void on_key(const std::string&) override { ++count; }
    void on_number(double) override { ++count; }
    void on_integer(std::int64_t)override {++count;}
    void on_bool(bool) override { ++count; }
};

static std::string read_file(const std::string& path) {
    std::ifstream in(path, std::ios::binary);
    if (!in) return {};
    return std::string((std::istreambuf_iterator<char>(in)),
        std::istreambuf_iterator<char>());
}

int main(int argc, char* argv[]) {
    #ifdef _WIN32
        SetConsoleOutputCP(CP_UTF8);
    #endif
    if (argc < 2) {
        std::cerr << "usage: " << argv[0] << " <json file> [runs]\n";
        return 2;
    }
    int runs = (argc >= 3) ? std::atoi(argv[2]) : 20;
    std::string buf = read_file(argv[1]);
    if (buf.empty()) {
        std::cerr << "cannot open " << argv[1] << '\n';
        return 2;
    }
    std::cout << "input: " << buf.size() / 1024.0 << " KB, runs: " << runs << "\n";

    // SAX（虚接口）计时：回调只计数，测的是「回调调用开销」
    double total = 0, best = 1e9;
    for (int i = 0; i < runs; ++i) {
        CountSax cs;
        std::size_t err = 0;
        auto t0 = std::chrono::steady_clock::now();
        JSON::parse_sax(buf, cs, err);
        auto t1 = std::chrono::steady_clock::now();
        double ms = std::chrono::duration<double, std::milli>(t1 - t0).count();
        if (err != std::string_view::npos) {
            std::cerr << "parse FAILED at " << err << "\n";
            return 1;
        }
        total += ms;
        if (ms < best) best = ms;
    }
    std::cout << "SAX(虚接口) avg: " << total / runs << " ms   best: " << best << " ms\n";
    std::cout << "CSV,sax," << buf.size() / 1048576.0 << "," << total / runs << "\n";
    return 0;
}
