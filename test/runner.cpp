// test/runner.cpp
#include <iostream>
#include <fstream>
#include <string>
#include "myminjson.h"

int main(int argc, char* argv[])
{
    //if (argc < 2) {
    //    // 无参数时跑自测
    //    std::cout << (parse("null").ok ? "null OK\n" : "null FAIL\n");
    //    std::cout << (parse("-1").ok ? "-1 OK\n" : "-1 FAIL\n");
    //    std::cout << (parse("true").ok ? "true OK\n" : "true FAIL\n");
    //    std::cout << (parse("[]").ok ? "[] OK\n" : "[] FAIL\n");
    //    return 0;
    //}

    std::ifstream in(argv[1], std::ios::binary);
    /*std::ifstream in("D:/VS/cpp-cjson/JSONTestSuite/test_parsing/n_string_unescaped_newline.json", std::ios::binary);*/
    //std::ifstream in("D:/VS/cpp-cjson/JSONTestSuite/test_parsing/y_array_empty.json", std::ios::binary);
    /*std::ifstream in("D:/VS/cpp-cjson/JSONTestSuite/test_parsing/n_structure_comma_instead_of_closing_brace.json", std::ios::binary);
    if (!in) { std::cerr << "cannot open\n"; return 2; }*/
   if (!in) { std::cerr << "cannot open " << argv[1] << '\n'; return 2; }
    std::string buf((std::istreambuf_iterator<char>(in)),
        std::istreambuf_iterator<char>());
    auto r = parse(buf);
    std::cout << (r.ok ? "OK\n" : "ERR\n");
    return r.ok ? 0 : 1;
}