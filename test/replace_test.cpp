#include "myminjson.h"
#include <iostream>
#include <string>

static int failures = 0;

static void check(bool ok, const std::string& name)
{
    if (ok) {
        std::cout << name << ": PASS\n";
    } else {
        std::cout << name << ": FAIL\n";
        ++failures;
    }
}

int main()
{
    // 测试1：替换已存在的 key，值应该改变
    {
        auto r = parse(std::string(R"({"a":1,"b":2})"));
        if (!r.ok) { std::cout << "parse failed\n"; return 1; }
        auto* root = r.root.get();

        auto r99 = parse(std::string("99"));
        root->replace_in_object("a", std::move(r99.root));
        auto after = to_string(*root);

        // 期望：a 变成 99，b 不变
        check(after == R"({"a":99,"b":2})",
              "test1 replace existing key (a:1 -> a:99)");
    }

    // 测试2：key 保持不变（语义 A：只换值，不换 key）
    {
        auto r = parse(std::string(R"({"a":1})"));
        if (!r.ok) { std::cout << "parse failed\n"; return 1; }
        auto* root = r.root.get();

        auto newitem = parse(std::string("7"));
        newitem.root->set_key("zzz");
        root->replace_in_object("a", std::move(newitem.root));
        auto after = to_string(*root);

        check(after == R"({"a":7})",
              "test2 key preserved, value replaced");
    }

    // 测试3：替换不存在的 key，对象不变
    {
        auto r = parse(std::string(R"({"a":1})"));
        if (!r.ok) { std::cout << "parse failed\n"; return 1; }
        auto* root = r.root.get();

        auto r5 = parse(std::string("5"));
        root->replace_in_object("nope", std::move(r5.root));
        auto after = to_string(*root);

        check(after == R"({"a":1})",
              "test3 replace missing key (no change)");
    }

    std::cout << (failures == 0 ? "ALL PASS" : "HAS FAILURES") << "\n";
    return failures == 0 ? 0 : 1;
}
