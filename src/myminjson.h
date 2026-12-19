#ifndef MYMINJSON_H
#define MYMINJSON_H
#include<string>
#include<memory>
#include<vector>
#include<iostream>
#include<charconv>
#include<cstdint>
#include"memorypool.h"
#include"sax.h"
constexpr int myjson_IsReference = 256;
constexpr int myjson_StringIsConst = 512;
class JSON
{
public:
    enum class Type
    {
        False,
        True,
        Null,
        Number,
        Int,
        String,
        Array,
        Object
    };

    // ===== 构造函数 =====
    JSON() = default;
    explicit JSON(Type t) : type(t) {}
    JSON(Type t, double num) :type(t) {
        valuedouble = num;
    };
    JSON(Type t, std::string str) :type(t) {
        valuestring = str;
    }
    JSON(const JSON&) = delete;
    JSON& operator=(const JSON&) = delete;
    JSON(JSON&&) = default;
    JSON& operator=(JSON&&) = default;
    void mark_from_pool() noexcept { from_pool = true; }

    void operator delete(void* ptr) noexcept {
        auto* p = static_cast<JSON*>(ptr);
        if (!p->from_pool) {
            ::operator delete(ptr);  // 堆对象：正常释放
        }
        // 池对象：不释放，由池统一管理
    }

    // ===== 读取（const） =====
    Type get_type() const noexcept { return type; }
    double get_valuedouble() const noexcept { return valuedouble; }
    int64_t get_valueint() const noexcept { return valueint; }
    const std::string& string_value()const { return valuestring; }
   const std::string& getkey()const
    {
        //std::cout << "[DEBUG] get_key received = [" << key << "]\n";
        return key;
    }
    const std::vector<std::unique_ptr<JSON>>& getchildren() const
    {
        return children;
    }

    // ===== 修改 =====
    void set_key(std::string s)
    {
        //std::cout << "[DEBUG] set_key received = [" << s << "]\n";
        //std::cout << "[DEBUG] set_key received = [" << s << "]\n";
        key = std::move(s);
    }
    /*void set_number(double dval)
    {
        type = Type::Number;
        valuedouble = dval;
        valueint = static_cast<int>(dval);
    }*/
    void set_double(double dval)
    {
        type = Type::Number;
        valuedouble = dval;
    }
    void set_int(int64_t dval)
    {
        type = Type::Int;
        valueint = dval;
    }
    void set_null()
    {
        type = Type::Null;
        valueint = 0;
        valuedouble = 0.0;
        valuestring.clear();
        key.clear();
        children.clear();
    }
    void set_bool(bool b)
    {
        type = b ? Type::True : Type::False;
    }
    void set_string(std::string s)
    {
        type = Type::String;
        valuestring = std::move(s);
    }
    void set_array()
    {
        type = Type::Array;
    }
    void set_object()
    {
        type = Type::Object;
    }

    // ===== 子节点管理 =====
    JSON& emplace_child()
    {
        children.push_back(std::make_unique<JSON>());
        return *children.back();
        //back()返回 vector最后一个元素的引用，
        // 也就是 std::unique_ptr<JSON>&（容器里存的是智能指针）
    }
    JSON& emplace_child_pool(JsonPool& pool);
    
    void push_back(std::unique_ptr<JSON> item);
    void emplace(std::string key, std::unique_ptr<JSON>item);
    std::unique_ptr<JSON> take_from_array(size_t idx);
    void erase_from_array(size_t idx);
    std::unique_ptr<JSON>take_from_object(std::string_view key);
    void erase_from_object(std::string_view key);
    void insert_in_array(size_t idx, std::unique_ptr<JSON> newitem);
    void replace_in_array(size_t idx, std::unique_ptr<JSON> newitem);
    void replace_in_object(std::string key, std::unique_ptr<JSON> newitem);
    static std::size_t parse_sax(const std::string& text, SaxHandler& sp, std::size_t& err_pos);
    // ===== 友元 =====
    friend std::unique_ptr<JSON>clone(const JSON* item, bool recurse);
    friend std::unique_ptr<JSON> create_null(void);
    friend std::unique_ptr<JSON> create_true(void);
    friend std::unique_ptr<JSON> create_false(void);
    friend std::unique_ptr<JSON> create_bool(int b);
    friend std::unique_ptr<JSON> create_number(double num);
    friend std::unique_ptr<JSON> create_string(const std::string& s);
    friend std::unique_ptr<JSON> create_array(void);
    friend std::unique_ptr<JSON> create_object(void);
    
private:
    std::vector<std::unique_ptr<JSON>> children;
    Type type = Type::Null;
    std::string valuestring;
    int64_t valueint = 0;
    double valuedouble = 0.0;
    std::string key;
    bool from_pool = false;  // 标记是否来自内存池
};
//用于测试 JSONTestSuite的类
struct ParseResult
{
    std::shared_ptr<JsonPool> pool;
	std::unique_ptr<JSON>root;
	bool ok = false;
	std::size_t error_pos = 0;
};

ParseResult parse(std::string_view input);
//解析任意json值
extern size_t parse_value(std::string_view input, size_t pos, JSON& node, size_t& err_pos, int depth, JsonPool* pool = nullptr,SaxHandler*sax=nullptr);
extern size_t parse_array(std::string_view input, size_t pos, JSON& node, size_t& err_pos, int depth, JsonPool* pool = nullptr, SaxHandler* sax = nullptr);
extern size_t parse_object(std::string_view input, size_t pos, JSON& node, size_t& err_pos, int depth, JsonPool* pool = nullptr, SaxHandler* sax = nullptr);
extern size_t parse_number(std::string_view input, size_t pos, JSON& node, size_t& err_pos, SaxHandler* sax=nullptr);
//将 cJSON 节点转换为字符串（分发到具体类型的打印函数）
extern  void print_value(JSON& item, int depth, int fmt, std::string& out);
//获得数组长度vector
extern size_t array_size(const JSON* array);
//获得特定的节点
extern const JSON* get_array_item(const JSON* children, size_t idx);
//获得特定的节点内容按键名查找
extern const JSON* get_object_item(const JSON* children, std::string_view key);
/* 从整型数组创建 JSON 数组 */
extern std::unique_ptr<JSON>create_int_array(const int* number, int count);
/* 从单精度浮点数组创建 JSON 数组 */
extern std::unique_ptr<JSON>create_float_array(const float* numbers, int count);
/* 从双精度浮点数组创建 JSON 数组 */
extern std::unique_ptr<JSON>create_double_array(const double* numbers, int count);
/* 从字符串数组创建 JSON 数组 */
extern std::unique_ptr<JSON>create_string_array(const std::string* numbers, int count);

// array节点追加子节点，接管item所有权添加节点到尾部
//extern void push_back(std::unique_ptr<JSON> item);
//添加节点到对象尾部
//extern void emplace( std::string key, std::unique_ptr<JSON>item);


//拷贝选择false浅拷贝，true深拷贝
extern std::unique_ptr<JSON>clone(const JSON* item, bool recurse);
/* 压缩json字符串：移除所有空白字符*/
extern void minify(std::string& json);
//往对象里加一个字符
extern void add_string_to_object(JSON* parent,std::string key, std::string value);
//往对象里加一个数字
extern void add_number_to_object(JSON* parent, std::string key, double value);
//往对象里添加一个布尔值
extern void add_bool_to_object(JSON* parent, std::string key, bool value);
//往对象里加一个子对象
extern std::unique_ptr<JSON>make_object();
//往数组里加一个子对象
extern void add_object_to_array(JSON* parent);
//往数组里加一个字符串
extern void add_string_to_array(JSON* parent, std::string value);
//往数组里添加一个数字
extern void add_number_to_array(JSON* parent, double value);
//json打印
extern std::string to_string(JSON& node);
//json打印美化
extern std::string to_string_pretty(JSON& node);
template<typename T>
size_t parse_string(std::string_view input, size_t pos, T&& node, size_t& err_pos,SaxHandler*sax=nullptr);

JSON* create_null(JsonPool& pool);
JSON* create_bool(JsonPool& pool, bool value);
JSON* create_number(JsonPool& pool, double num);
JSON* create_string(JsonPool& pool, std::string str);
JSON* create_object(JsonPool& pool);
JSON* create_array(JsonPool& pool);
namespace detail {
	template<typename T>
	inline constexpr bool always_false = false;
}
#endif 