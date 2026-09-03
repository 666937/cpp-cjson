#ifndef myminjson__h
#define myminjson__h
#include<string>
#include<memory>
#include<vector>
constexpr int myjson_IsReference = 256;
constexpr int myjson_StringIsConst = 512;

class m_JSON
{
public:
	enum class Type
	{
		False,
		True,
		Null,
		Number,
		String,
		Array,
		Object
	};
private:
	std::vector<std::unique_ptr<m_JSON>> children;
	Type type = Type::Null;
	std::string valuestring;
	int valueint = 0;
	double valuedouble = 0.0;
	std::string key;
public:
	void set_key(std::string s)
	{
		key = std::move(s);
	}
	void set_valueint(int value)
	{
		type = Type::Number;
		valueint = value;
	}
	void set_number(double dval)
	{
		type = Type::Number;
		valuedouble = dval;
		valueint = static_cast<int>(dval);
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
	m_JSON& emplace_child()
	{
		children.push_back(std::make_unique<m_JSON>());
		return *children.back();
		//back()返回 vector最后一个元素的引用，
		// 也就是 std::unique_ptr<m_JSON>&（容器里存的是智能指针）
	}
	int getint()
	{
		return valueint;
	}
	double getdouble()
	{
		return valuedouble;
	}
	std::vector<std::unique_ptr<m_JSON>>& getchildren()
	{
		return children;
	}

	const std::vector<std::unique_ptr<m_JSON>>& getchildren() const
	{
		return children;
	}
	std::string getstring()const
	{
		return valuestring;
	}

	std::string getkey()const
	{
		return key;
	}
	Type get_type() const noexcept { return type; }
	double get_valuedouble() const noexcept { return valuedouble; }
	int get_valueint() const noexcept { return valueint; }
	m_JSON() = default;
	m_JSON(const m_JSON&) = delete;
	m_JSON& operator=(const m_JSON&) = delete;
	m_JSON(m_JSON&&) = default;
	m_JSON& operator=(m_JSON&&) = default;
	friend std::unique_ptr<m_JSON>duplicate(const m_JSON* item, bool recurse);
	friend std::unique_ptr<m_JSON> JSON_CreateNull(void);
	friend std::unique_ptr<m_JSON> JSON_CreateTrue(void);
	friend std::unique_ptr<m_JSON> JSON_CreateFalse(void);
	friend std::unique_ptr<m_JSON> JSON_CreateBool(int b);
	friend std::unique_ptr<m_JSON> JSON_CreateNumber(double num);
	friend std::unique_ptr<m_JSON> JSON_CreateString(const std::string& s);
	friend std::unique_ptr<m_JSON> JSON_CreateArray(void);
	friend std::unique_ptr<m_JSON> JSON_CreateObject(void);
};
//解析任意json值
extern size_t parse_value(std::string_view input, size_t pos, m_JSON& node, size_t& err_pos);
//将 cJSON 节点转换为字符串（分发到具体类型的打印函数）
extern  void print_value(m_JSON& item, int depth, int fmt, std::string& out);
//获得数组长度vector
extern size_t JSON_GetArraySize(m_JSON* array);
//获得特定的节点
extern const m_JSON* get_array_item(const m_JSON* children, size_t idx);
//获得特定的节点内容按键名查找
extern const m_JSON* get_object_item(const m_JSON* children, std::string_view key);
//取地址后再转换为实际值
extern const std::string*JSON_GetErrorPtr();
/* 从整型数组创建 JSON 数组 */
extern std::unique_ptr<m_JSON>CreateIntArray(const int* number, int count);
/* 从单精度浮点数组创建 JSON 数组 */
extern std::unique_ptr<m_JSON>CreateFloatArray(const float* numbers, int count);
/* 从双精度浮点数组创建 JSON 数组 */
extern std::unique_ptr<m_JSON>CreateDoubleArray(const double* numbers, int count);
/* 从字符串数组创建 JSON 数组 */
extern std::unique_ptr<m_JSON>CreateStringArray(const std::string* numbers, int count);

// array节点追加子节点，接管item所有权添加节点到尾部
extern void add_item_to_array(m_JSON* children, std::unique_ptr<m_JSON> item);
//添加节点到对象尾部
extern void add_item_to_object(m_JSON* children, std::string key, std::unique_ptr<m_JSON>item);
//在指定位置插入
extern void insert_item_in_array(m_JSON* children, size_t idx, std::unique_ptr<m_JSON> newitem);


//把元素从vector中移除移除idx项
extern std::unique_ptr<m_JSON> detach_item_from_array(m_JSON* children, size_t idx);
//删除第idx项然后释放
extern void delete_item_from_array(m_JSON* children, size_t idx);
//删除idx项然后返回idx项
extern std::unique_ptr<m_JSON>detach_item_from_object(m_JSON* children, std::string_view key);
//根据key进行删除
extern void delete_item_from_object(m_JSON* children, std::string_view key);
//旧元素被 erase 自动销毁，传入新节点
extern void replace_item_in_array(m_JSON* children, size_t idx, std::unique_ptr<m_JSON> newitem);
//找到配对的key然后插入newitem到对应节点
extern void replace_item_in_object(m_JSON* children, std::string key, std::unique_ptr<m_JSON> newitem);

//拷贝选择false浅拷贝，true深拷贝
extern std::unique_ptr<m_JSON>duplicate(const m_JSON* item, bool recurse);
/* 压缩json字符串：移除所有空白字符*/
extern void JSON_Minify(std::string& json);

#define JSON_AddNullToObject(object,name)		JSON_AddItemToObject(object, name, cJSON_CreateNull())
#define JSON_AddTrueToObject(object,name)		JSON_AddItemToObject(object, name, cJSON_CreateTrue())
#define JSON_AddFalseToObject(object,name)		JSON_AddItemToObject(object, name, cJSON_CreateFalse())
#define JSON_AddBoolToObject(object,name,b)	JSON_AddItemToObject(object, name, cJSON_CreateBool(b))
#define JSON_AddNumberToObject(object,name,n)	JSON_AddItemToObject(object, name, cJSON_CreateNumber(n))
#define JSON_AddStringToObject(object,name,s)	JSON_AddItemToObject(object, name, cJSON_CreateString(s))

#define JSON_SetIntValue(object,val)			((object)?(object)->valueint=(object)->valuedouble=(val):(val))
#define JSON_SetNumberValue(object,val)		((object)?(object)->valueint=(object)->valuedouble=(val):(val))



#endif 