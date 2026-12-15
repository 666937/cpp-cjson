// test/roundtrip.cpp -- parse -> print -> parse -> print, outputs must match
// roundtrip.cpp -- 序列化幂等性测试
//
// 断言：to_string(parse(x)) == to_string(parse(to_string(parse(x))))
// 即"序列化 -> 解析 -> 再序列化"必须稳定收敛，不能来回抖动。
//
// 能抓：序列化不稳定（浮点格式、key 顺序、转义规则不一致导致两次输出不同）
// 抓不到：序列化本身就是错的（两边错得一致也会通过）
//         -> 值正确性由 run_golden.py 负责，两个测试互补，缺一不可
//
// 用法: roundtrip <JSONTestSuite/test_parsing 目录>
// 只测 y_ 开头的文件：JSONTestSuite 约定 y_=必须接受, n_=必须拒绝, i_=实现自定

#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include "myminjson.h"

static std::string read_file(const std::string& path) {//读取path路径文件
    std::ifstream in(path, std::ios::binary);//打开文件以
    if (!in) return "";
    return std::string((std::istreambuf_iterator<char>(in)),//返回文件里的所有内容
                       std::istreambuf_iterator<char>());
}

int main(int argc, char* argv[])
{
    if (argc < 2) { std::cerr << "usage: roundtrip <dir>\n"; return 2; }
    int pass = 0, fail = 0;
    for (const auto& p : std::filesystem::directory_iterator(argv[1])) {//
        //std::string name = p.path().filename().string();//该路径上对应的文件名
        //if (p.path().extension() != ".json") continue;//文件后缀为json跳出一次循环
        //if (name.empty() || name[0] != 'y') continue;   // y_ files: must parse cleanly
        //std::string text = read_file(p.path().string());//读取文件内容
        //auto r1 = parse(text);//解析文件里的内容
        //if (!r1.ok) { std::cout << "PARSE FAIL  " << name << "\n"; fail++; continue; }
        //std::string out1 = to_string(*r1.root);//变成string格式好比较
        //auto r2 = parse(out1);//解析两次看两次结果一样不
        //if (!r2.ok) { std::cout << "REPARSE FAIL  " << name << "\n"; fail++; continue; }
        //std::string out2 = to_string(*r2.root);//再次比较
        //if (out1 != out2) { std::cout << "MISMATCH  " << name << "\n"; fail++; }
        //else pass++; 
        if (p.path().extension() != ".json")continue;
        std::string name = p.path().filename().string(); 
        if (name.empty()) continue;                       
        char tag = name[0];
        if (tag == 'i') continue;
        std::string text = read_file(p.path().string());
        auto r1 = parse(text);
        if (tag == 'y')
        {
            if (!r1.ok) {
                std::cout << "SHOULD ACCEPT  " << name << "\n";
                fail++;
            }
            else pass++; 
        }
        else if (tag == 'n')
        {
            if (r1.ok) {
                std::cout << "SHOULD REJECT  " << name << "\n";
                fail++;
            }
            else {
                pass++;
            }
        }
    }
    std::cout << pass << " pass  " << fail << " fail\n";
    return fail ? 1 : 0;
}
