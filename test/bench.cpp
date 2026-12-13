#include "myminjson.h"
#include <chrono>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <string>

int main(int argc, char* argv[])
{//检查命令行输入参数部分
    if (argc < 2) {
        std::cerr << "usage: " << argv[0] << " <json file> [runs]\n";
        return 2;
    }
    int runs = (argc >= 3) ? std::atoi(argv[2]) : 20;//atoi把c字符串解析成int
    //文件写入打开
    std::ifstream in(argv[1], std::ios::binary);
    if (!in) {
        std::cerr << "cannot open " << argv[1] << '\n';
        return 2;
    }
    std::string buf((std::istreambuf_iterator<char>(in)),
        std::istreambuf_iterator<char>());//从in第一个字符开始直到文件结束
    std::cout << "input: " << buf.size() / 1024.0 << " KB, runs: " << runs << "\n";
    //计时部分
    double total = 0, best = 1e9;
    for (int i = 0; i < runs; ++i) {
        auto t0 = std::chrono::steady_clock::now();
        auto r = parse(buf);   // r dtor frees tree + pool together
        auto t1 = std::chrono::steady_clock::now();
        double ms = std::chrono::duration<double, std::milli>(t1 - t0).count();
        if (!r.ok) {
            std::cerr << "parse FAILED at " << r.error_pos << "\n";
            return 1;
        }
        total += ms;
        if (ms < best) best = ms;
    }
    std::cout << "avg: " << total / runs << " ms   best: " << best << " ms\n";
    // CSV行：CSV,大小MB,平均ms （供阶段四汇总用）
    std::cout << "CSV," << buf.size() / 1048576.0 << "," << total / runs << "\n";
    return 0;
}
