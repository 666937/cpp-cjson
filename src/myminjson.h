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
		type = Type::String;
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
	}
	int getint()
	{
		return valueint;
	}
	double getdouble()
	{
		return valuedouble;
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
extern m_JSON* cJSON_Parse(const std::string value);
extern std::string JSON_Print(m_JSON* item);

extern std::string JSON_PrintUnformatted(m_JSON* item);

extern std::string JSON_PrintBuffered(m_JSON* item, int prebuffer, int fmt);

extern int JSON_GetArraySize(m_JSON* array);

extern m_JSON* JSON_GetArrayItem(m_JSON* array, int item);

extern m_JSON* JSON_GetObjectItem(m_JSON* object, const std::string str);

extern const std::string*JSON_GetErrorPtr();




extern m_JSON* JSON_CreateIntArray(const int* numbers, int count);
extern m_JSON* JSON_CreateFloatArray(const float* numbers, int count);
extern m_JSON* JSON_CreateDoubleArray(const double* numbers, int count);
extern m_JSON* JSON_CreateStringArray(const char** strings, int count);


extern void JSON_AddItemToArray(m_JSON* array, m_JSON* item);
extern void	JSON_AddItemToObject(m_JSON* object, const std::string str, m_JSON* item);
extern void	JSON_AddItemToObjectCS(m_JSON* object, const std::string str, m_JSON* item);

extern void JSON_AddItemReferenceToArray(m_JSON* array, m_JSON* item);
extern void	JSON_AddItemReferenceToObject(m_JSON* object, const std::string str, m_JSON* item);


extern m_JSON* JSON_DetachItemFromArray(m_JSON* array, int which);
extern void   JSON_DeleteItemFromArray(m_JSON* array, int which);
extern m_JSON* JSON_DetachItemFromObject(m_JSON* object, const std::string str);
extern void   JSON_DeleteItemFromObject(m_JSON* object, const std::string str);


extern void JSON_InsertItemInArray(m_JSON* array, int which, m_JSON* newitem);
extern void JSON_ReplaceItemInArray(m_JSON* array, int which, m_JSON* newitem);
extern void JSON_ReplaceItemInObject(m_JSON* object, const std::string str, m_JSON* newitem);


extern m_JSON* JSON_Duplicate(m_JSON* item, int recurse);


extern m_JSON* JSON_ParseWithOpts(const std::string value, const char** return_parse_end, int require_null_terminated);

extern void JSON_Minify(char* json);

#define JSON_AddNullToObject(object,name)		JSON_AddItemToObject(object, name, cJSON_CreateNull())
#define JSON_AddTrueToObject(object,name)		JSON_AddItemToObject(object, name, cJSON_CreateTrue())
#define JSON_AddFalseToObject(object,name)		JSON_AddItemToObject(object, name, cJSON_CreateFalse())
#define JSON_AddBoolToObject(object,name,b)	JSON_AddItemToObject(object, name, cJSON_CreateBool(b))
#define JSON_AddNumberToObject(object,name,n)	JSON_AddItemToObject(object, name, cJSON_CreateNumber(n))
#define JSON_AddStringToObject(object,name,s)	JSON_AddItemToObject(object, name, cJSON_CreateString(s))

#define JSON_SetIntValue(object,val)			((object)?(object)->valueint=(object)->valuedouble=(val):(val))
#define JSON_SetNumberValue(object,val)		((object)?(object)->valueint=(object)->valuedouble=(val):(val))



#endif 