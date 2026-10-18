// test/roundtrip.cpp -- parse -> print -> parse -> print, outputs must match
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include "myminjson.h"

static std::string read_file(const std::string& path) {
    std::ifstream in(path, std::ios::binary);
    if (!in) return "";
    return std::string((std::istreambuf_iterator<char>(in)),
                       std::istreambuf_iterator<char>());
}

int main(int argc, char* argv[])
{
    if (argc < 2) { std::cerr << "usage: roundtrip <dir>\n"; return 2; }
    int pass = 0, fail = 0;
    for (const auto& p : std::filesystem::directory_iterator(argv[1])) {
        std::string name = p.path().filename().string();
        if (p.path().extension() != ".json") continue;
        if (name.empty() || name[0] != 'y') continue;   // y_ files: must parse cleanly
        std::string text = read_file(p.path().string());
        auto r1 = parse(text);
        if (!r1.ok) { std::cout << "PARSE FAIL  " << name << "\n"; fail++; continue; }
        std::string out1 = to_string(*r1.root);
        auto r2 = parse(out1);
        if (!r2.ok) { std::cout << "REPARSE FAIL  " << name << "\n"; fail++; continue; }
        std::string out2 = to_string(*r2.root);
        if (out1 != out2) { std::cout << "MISMATCH  " << name << "\n"; fail++; }
        else pass++;
    }
    std::cout << pass << " pass  " << fail << " fail\n";
    return fail ? 1 : 0;
}
