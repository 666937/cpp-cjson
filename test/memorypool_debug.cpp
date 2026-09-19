#include "myminjson.h"
#include <iostream>
#include <fstream>

int main()
{
    // 测试1：小JSON（走普通new路径）
    {
        std::string small = R"({"name":"Alice","age":30,"active":true})";
        auto result = parse(small);
        if (result.ok) {
            std::cout << "Small OK: " << to_string_pretty(*result.root) << "\n";
        }
        else {
            std::cout << "Small FAIL at pos " << result.error_pos << "\n";
        }
    }

    // 测试2：大JSON（走内存池路径，手动构造一个>64KB的字符串）
    {
        std::string big = "[";
        for (int i = 0; i < 2000; ++i) {
            big += "{\"id\":" + std::to_string(i) + ",\"data\":\"" + std::string(50, 'x') + "\"},";
        }
        big.back() = ']'; // 去掉最后一个逗号
        auto result = parse(big);
        if (result.ok) {
            std::cout << "Big OK: array size = " << result.root->getchildren().size() << "\n";
        }
        else {
            std::cout << "Big FAIL at pos " << result.error_pos << "\n";
        }
    }

    // 测试3：错误解析
    {
        std::string bad = R"({"name": "Bob", "age": })";
        auto result = parse(bad);
        if (!result.ok) {
            std::cout << "Bad JSON correctly rejected at pos " << result.error_pos << "\n";
        }
    }

    return 0;
}