#include"myminjson.h"
#include<string>
#include<memory>
#include<iostream>
#include<string_view>
#include<cmath>
#include<cfloat>
#include<cstdio>
#include<cstdint>
#include<algorithm>
#include<cctype>//用于大小写转换
#include<limits>
#include<charconv>
#include<system_error>//std::errc，GCC 下不一定由 charconv 带出
#include<optional>
bool is_equal(const std::string_view s1, const std::string_view s2)
{
	return s1.size()==s2.size()&&//先判断字符长度是否相等
	 std::equal(
		s1.begin(), s1.end(),//s1的开头到结尾的区间
		s2.begin(),//s2的起始位置如果长度相等则若区间内字符一样则相等
		[](char a, char b)//lambda表达式是为了判断是否在这两个区间相等都转为小写
		{ //转unsigned char防止std::tolower传入负数字符未定义行为
			return std::tolower(static_cast<unsigned char>(a)) == std::tolower(static_cast<unsigned char>(b));

		}
	);

}

size_t parse_number(std::string_view input, size_t pos, JSON& node, size_t& err_pos,SaxParser*sax)
{
	bool is_float = false;
	err_pos = std::string_view::npos;
	if (pos >= input.size()) { err_pos = pos; return std::string_view::npos; }

	size_t i = pos;

	// 1. 可选负号
	if (i < input.size() && input[i] == '-') ++i;

	// 2. 整数部分：必须至少有一位数字
	if (i >= input.size()) { err_pos = i; return std::string_view::npos; }

	if (input[i] == '0') {
		++i;
		// 前导零：0 后面不能跟数字
		if (i < input.size() && input[i] >= '0' && input[i] <= '9') {
			err_pos = i; return std::string_view::npos;
		}
	}
	else if (input[i] >= '1' && input[i] <= '9') {
		while (i < input.size() && input[i] >= '0' && input[i] <= '9') ++i;
	}
	else {
		err_pos = i; return std::string_view::npos;
	}

	// 3. 小数部分：. 后面必须至少有一位数字
	if (i < input.size() && input[i] == '.') {
		++i;
		if (i >= input.size() || input[i] < '0' || input[i] > '9') {
			err_pos = i; return std::string_view::npos;
		}
		while (i < input.size() && input[i] >= '0' && input[i] <= '9') ++i;
		is_float= true;
	}

	// 4. 指数部分：e/E 后面必须至少有一位数字
	if (i < input.size() && (input[i] == 'e' || input[i] == 'E')) {
		++i;
		if (i < input.size() && (input[i] == '+' || input[i] == '-')) ++i;
		if (i >= input.size() || input[i] < '0' || input[i] > '9') {
			err_pos = i; return std::string_view::npos;
		}
		while (i < input.size() && input[i] >= '0' && input[i] <= '9') ++i;
		is_float= true;
	}

	// 5. 格式合法，用 from_chars 
	double d1 = 0.0;
	int64_t d2 = 0;
	if (is_float) {
		auto [ptr, ec] = std::from_chars(input.data() + pos, input.data() + i, d1);

		if (ec != std::errc{}) {
			if (ec == std::errc::result_out_of_range && d1 == 0.0) {
				// 下溢：归 0，接受（往下走）
				if (sax && sax->on_number)sax->on_number(d1);
				if (sax)return i;
				node.set_double(d1);
				return i;
			}
			else {
				err_pos = pos; return std::string_view::npos;  // 上溢或其它错误：拒绝
			}
		}

		if (sax && sax->on_number)sax->on_number(d1);
		if (sax)return i;
		node.set_double(d1);
		return i;
	}
	else
	{
		auto [ptr, ec] = std::from_chars(input.data() + pos, input.data() + i, d2);

		if (ec != std::errc{}) {
			if (ec == std::errc::result_out_of_range) {
				// 下溢：归 0，接受（往下走）
				auto [ptr, ec] = std::from_chars(input.data() + pos, input.data() + i, d1);
				if (sax && sax->on_number)sax->on_number(d1);
				if (sax)return i;
				node.set_double(d1);
				return i;
			}
			else {
				err_pos = pos; return std::string_view::npos;  // 上溢或其它错误：拒绝
			}
		}

		if (sax && sax->on_number)sax->on_number(d2);
		if (sax)return i;
		node.set_int(d2);
		return i;
	}

}

/* 计算大于等于 x 的最小 2 的幂次（用于动态缓冲区扩容）
   参数：x - 需要的最小大小
   返回值：2^n >= x */
static int pow2gt(int x)
{
	--x;                  // 减1，防止 x 本身是2的幂时多扩容
	x |= x >> 1;          // 将高位移到低位
	x |= x >> 2;
	x |= x >> 4;
	x |= x >> 8;
	x |= x >> 16;
	return x + 1;         // 加1得到下一个2的幂
}


//将数字转换为字符串
static void format_number(JSON& item,std::string &out)
{
	auto type = item.get_type();
	if (type == JSON::Type::Number)
	{
		const double d1 = item.get_valuedouble();
		// to_chars 的 double 重载生成"最短往返表示"：把它读回来得到的 double 与原值严格相等。
		// 所以 39.9041999 输出就是 39.9041999，不会像 "%f" 那样被截成 39.904200；
		// 1.0 输出 "1"，1e-300 输出 "1e-300"，都不需要再分支判整型/科学计数法。
		// 它不写结尾 '\0'，长度必须从返回的 ptr 算，不能用 append(buf)（那会读到栈垃圾）。
		char buf[32];   // 最长形如 -1.7976931348623157e+308，24 字节，32 够
		const auto res = std::to_chars(buf, buf + sizeof(buf), d1);
		if (res.ec != std::errc{})
		{// 只可能是 buffer 太小；nan/inf 在解析阶段就被 from_chars 拒了
			out.append("null");
			return;
		}
		out.append(buf, static_cast<std::size_t>(res.ptr - buf));
	}
	else 
	{
		const int64_t d2 = item.get_valueint();
		char buf[32];
		const auto res = std::to_chars(buf, buf + sizeof(buf), d2);
		if (res.ec != std::errc{})
		{
			out.append("null");
			return;
		}
		out.append(buf, static_cast<std::size_t>(res.ptr - buf));
	}

}




//解析4个16进制字符，返回对应的整数值
static std::uint16_t parse_hex4(std::string_view sv, bool& ok)
{
	ok = false;
	if (sv.size() != 4)//尺寸长度必须为4
		return 0;

	auto hexch = [](char c) -> int//lambda表达式字符转数字
		{
			if (c >= '0' && c <= '9') return c - '0';
			if (c >= 'A' && c <= 'F') return 10 + (c - 'A');
			if (c >= 'a' && c <= 'f') return 10 + (c - 'a');
			return -1;
		};

	unsigned h = 0;
	int v;

	v = hexch(sv[0]); if (v == -1) return 0; h = (h << 4) | v;//左移4位然后把下一个数放在后面
	v = hexch(sv[1]); if (v == -1) return 0; h = (h << 4) | v;
	v = hexch(sv[2]); if (v == -1) return 0; h = (h << 4) | v;
	v = hexch(sv[3]); if (v == -1) return 0; h = (h << 4) | v;

	ok = true;
	return static_cast<std::uint16_t>(h);
}

constexpr unsigned char firstByteMark[7] = { 0x00, 0x00, 0xC0, 0xE0, 0xF0, 0xF8, 0xFC };

//解析字符串
template<typename T>
size_t parse_string(std::string_view input, size_t pos,T&& node, size_t& err_pos,SaxParser*sax)
{
	
	unsigned h = 0;
	err_pos = std::string_view::npos;//错误位置默认为输入的字符长度
	if (pos >= input.size() || input[pos] != '"')//超出长度或开头不是“则退出
	{
		err_pos = pos;//退出为恢复读取的位置
		return std::string_view::npos;//返回默认位置
	}
	pos++;//跳过开头”
	std::string out_buf;//写入的内容
	while (pos < input.size() && input[pos] != '"')//当空间长度满足而且不是““这样的格式
	{
		char ch = input[pos];//ch为”后的内容
	if (ch != '\\')//不是\直接写入
	{
		if ((unsigned char)ch < 0x20) {   // 0x20 就是 32 用于判断\n等单字符
			err_pos = pos;
			return std::string_view::npos;
		}
		out_buf.push_back(ch);
		pos++;
	}
	else
	{
		pos++;
		if (pos >= input.size())
		{
			err_pos = pos;
			return std::string_view::npos;
		}
		char esc = input[pos];//转义字符的转换
			switch (esc)
		{
			case 'b': out_buf.push_back('\b'); ++pos; break;
			case 'f': out_buf.push_back('\f'); ++pos; break;
			case 'n': out_buf.push_back('\n'); ++pos; break;
			case 'r': out_buf.push_back('\r'); ++pos; break;
			case 't': out_buf.push_back('\t'); ++pos; break;
			case '\\': out_buf.push_back('\\'); ++pos; break;
			case'\"':out_buf.push_back('\"'); ++pos; break;
			case '/': out_buf.push_back('/'); ++pos; break;
			case 'u':
			{
				++pos;
				if (pos + 4 > input.size())// /u后面必须跟着4位16进制字符
				{
					err_pos = pos;
					return std::string_view::npos;//解析失败标记
				}
				bool hex_ok = false;
				std::uint16_t h = parse_hex4(input.substr(pos, 4), hex_ok);//从pos后面截取4位并判断是否成功
				if (!hex_ok)
				{
					err_pos = pos;
					return std::string_view::npos;
				}
				pos += 4;//跳过4位16进制字符
				if (h >= 0xDC00 && h <= 0xDFFF)//单独出现的低代理是非法，不能单独存在，直接报错
				{//0xDC00	56320	UTF‑16 低位代理起始
				// 0xDFFF	57343	UTF‑16 低位代理结束
					err_pos = pos;
					return std::string_view::npos;
				}
				std::uint32_t codepoint = h;//代理对处理（emoji、超大字符）
				if (h >= 0xD800 && h <= 0xDBFF)//0xD800	55296	UTF‑16 高位代理起 0xDBFF	56319	UTF‑16 高位代理结束
				{
					if ((pos + 6) > input.size() || !(input[pos] == '\\' && input[pos+1] == 'u'))
					{
						err_pos = pos;
						return std::string_view::npos;
					}
					pos += 2;//跳过\u
					bool hex2_ok{ false };
					std::uint16_t h2 = parse_hex4(input.substr(pos, 4), hex2_ok);
					if (!hex2_ok || h2 < 0xDC00 || h2 > 0xDFFF)
					{
						err_pos = pos;
						return std::string_view::npos;
					}
					pos += 4;
					codepoint = 0x10000U + (((static_cast<std::uint32_t>(h) & 0x3FFU) << 10U) | (static_cast<std::uint32_t>(h2) & 0x3FFU));//合并公式：把一对代理对，合并成一个真正的 32 位 Unicode 码点。
				}
				// Unicode 码点 → UTF‑8 字节编码
				char utf8_buf[4]{ 0 };//0x800U	2048	码点 < 0x80：UTF‑8 占 1 字节；0x80~0x7FF：占 2 字节，0x10000U	65536	0x800~0xFFFF：UTF‑8 占 3 字节； >= 0x10000：占 4 字节（emoji）
				int bytes_len;
				if (codepoint < 0x80U)
					bytes_len = 1;
				else if (codepoint < 0x800U)
					bytes_len = 2;
				else if (codepoint < 0x10000U)
					bytes_len = 3;
				else
					bytes_len = 4;

				char* p = utf8_buf + bytes_len;
				std::uint32_t cp = codepoint;
				switch (bytes_len)
				{//0x80U	128	1000'0000	UTF‑8 续字节最高位固定为 1  0xBFU	191	1011'1111	UTF‑8 后续字节掩码，续字节格式固定：10xxxxxx
				// 这里必须逐级穿透（fallthrough），不能加 break：
				// 续字节要从后往前依次填，4 字节字符需要填满 4 个位置。
				// 加了 break 就只会填最后一个字节，前面留 0 —— 中文和 emoji 会全变成空字节。
				case 4: *--p = static_cast<char>((cp | 0x80U) & 0xBFU); cp >>= 6U; [[fallthrough]];
				case 3: *--p = static_cast<char>((cp | 0x80U) & 0xBFU); cp >>= 6U; [[fallthrough]];
				case 2: *--p = static_cast<char>((cp | 0x80U) & 0xBFU); cp >>= 6U; [[fallthrough]];
				case 1: *--p = static_cast<char>(cp | firstByteMark[bytes_len]);   break;
				}
				for (int i = 0; i < bytes_len; ++i)
				{
					out_buf.push_back(utf8_buf[i]);
				}
				break;
			}
			default:
				err_pos = pos;
				return std::string_view::npos;
				
			}
		}
	}
	if (!(pos < input.size() && input[pos] == '"'))
	{
		err_pos = pos;
		return std::string_view::npos;
	}
	++pos;
	if constexpr (std::is_same_v<std::decay_t<T>, JSON>)
	{
		if (sax && sax->on_string)sax->on_string(std::move(out_buf));
		if (sax)return pos;
		//输出到JSON节点
		node.set_string(std::move(out_buf));
	}
	else if constexpr (std::is_same_v<std::decay_t<T>, std::string>)
	{
		//输出到普通string（用于object key）
		node = std::move(out_buf);
	}
	else
	{
		static_assert(detail::always_false<T>, "parse_string: 不支持的类型T");
	}
	return pos;
}

/*将普通的c字符串转换成json格式（添加双引号并转义特殊字符）
参数：str原字符串
返回转换后的字符串*/
std::string escape_string(std::string_view str)
{
	bool need_space = false;//判断是否需要转义
	for (unsigned ch : str)
	{
		if (ch < 32 || ch == '"' || ch == '\\')//需要转义的条件
		{
			need_space = true;
			break;
		}
	}
	if (!need_space)//如果不需要则直接拼
	{
		//快速路径：没有转义，直接拼接 "str"
		std::string out;
		out.reserve(str.size() + 2);
		out.push_back('"');
		out.append(str);
		out.push_back('"');
		return out;
	}
	std::string out;
	out.reserve(str.size());//分配内存
	out.push_back('"');//提前打印左边“
	for (unsigned char ch : str)
	{
		if (ch > 31 && ch != '"' && ch != '\\')//不需要转义
			out.push_back(static_cast<char>(ch));
		else
		{
			switch (ch)
			{
			case '\\': out.append(R"(\\)"); break;//R原始字符串字面量
			case '"':  out.append(R"(\")"); break;
			case '\b': out.append(R"(\b)"); break;
			case '\f': out.append(R"(\f)"); break;
			case '\n': out.append(R"(\n)"); break;
			case '\r': out.append(R"(\r)"); break;
			case '\t': out.append(R"(\t)"); break;
			default:
				char buf[16];
				// 格式化输出 \u00XX
				std::snprintf(buf, sizeof(buf), "\\u%04X", static_cast<unsigned char>(ch));
				out.append(buf);
				break;
			}
		}
	}
	out.push_back('"');
	return out;
}
static void print_string(std::string& out, const std::string& str)
{
	out += escape_string(str); // 把结果追加到 out 中
}

///跳过空格 \t \r \n，返回新pos
size_t skip(std::string_view input, size_t pos)
{
	while (pos < input.size()) {
		switch (input[pos]) {
		case ' ': case '\t': case '\r': case '\n': ++pos; break;
		default: return pos;
		}
	}return pos;
}

// 深度上限：防无限嵌套打爆栈（那 5 个 timeout 就靠它）
static constexpr int kMaxDepth = 1000;

JSON& JSON::emplace_child_pool(JsonPool& pool) {
	void* mem = pool.allocate(sizeof(JSON));
	JSON* child = new (mem) JSON();
	child->mark_from_pool();
	children.push_back(std::unique_ptr<JSON>(child));  // 必须 push 进 children
	return *children.back();  // 返回 children 里的那个
}
//解析数组
size_t parse_array(std::string_view input, size_t pos, JSON& node, size_t &err_pos,int depth, JsonPool* pool, SaxParser* sax)
{
	if (depth >= kMaxDepth)
	{ 
		err_pos = pos; 
		return std::string_view::npos;
	}
	//err_pos = std::string_view::npos;//初始化错误位置
	if (pos >= input.size())//大于界限则直接退出
	{
		err_pos = pos;
		return std::string_view::npos;
	}
	if (input[pos] != '[')//json语法
	{
		err_pos = pos;
		return std::string_view::npos;
	}
	if (sax && sax->on_array_start)sax->on_array_start();
	if(!sax)node.set_array();
	pos++;
	pos=skip(input, pos);
	if (pos < input.size() && input[pos] == ']')
	{
		pos++;
		if (sax && sax->on_array_end)sax->on_array_end();
		return pos;
	}
	while (true)
	{
		if (sax)
		{ 
			JSON dummy;
			pos=parse_value(input, pos, dummy, err_pos, depth + 1, pool, sax); 
		}
		else {
			JSON& child_node = pool ? node.emplace_child_pool(*pool) : node.emplace_child();
			pos = parse_value(input, pos, child_node, err_pos, depth + 1, pool);
		}
		if (pos == std::string_view::npos)//如果为空size_t为无符号不能写<0
		{
			return std::string_view::npos;//找不到、无效位置、解析失败 代表值-1
		}
		pos=skip(input, pos);
		if (pos >= input.size())
		{
			err_pos = pos;
			return std::string_view::npos;
		}

		// 遇到右括号，数组结束
		if (input[pos] == ']')
		{
			pos++;
			if (sax && sax->on_array_end)sax->on_array_end();
			break;//读取结束
		}
		if (input[pos] != ',')
		{
			err_pos = pos;
			return std::string_view::npos;
		}
		pos++;
		pos=skip(input, pos);
	}
	return pos;
}

//解析json对象
size_t parse_object(std::string_view input, size_t pos, JSON& node, size_t&err_pos,int depth, JsonPool* pool, SaxParser* sax)
{
	//err_pos = std::string_view::npos;
	if (depth >= kMaxDepth) 
	{          // 嵌套太深，直接判失败，别递归
		err_pos = pos;
		return std::string_view::npos;
	}
	if (pos >= input.size())
	{
		err_pos = pos;
		return std::string_view::npos;
		//npos = (size_t)-1，不是真的 - 1，是无符号溢出后的超大数字，用来标记：无效位置、解析失败、查找不到。
	}
	if (input[pos] != '{')
	{
		err_pos = pos;
		return std::string_view::npos;
	}
	if (sax && sax->on_object_start)sax->on_object_start();
	if(!sax)node.set_object();
	pos++;
	pos = skip(input, pos);
	if (pos < input.size() && input[pos] == '}')
	{
		if (sax && sax->on_object_end)sax->on_object_end();
		pos++;
		return pos;
	}
	while (true)
	{
		std::string key;//解析key
		pos = parse_string(input, pos, key, err_pos, sax);
		if (pos == std::string_view::npos)
		{
			return std::string_view::npos;
		}
		if (sax && sax->on_key)sax->on_key(key);
		
		pos = skip(input, pos);
		if (pos >= input.size() || input[pos] != ':')
		{
			err_pos = pos;
			return std::string_view::npos;
		}
		pos++;//跳出：
		std::unique_ptr<JSON> child;
		if (sax)
		{
			JSON dummy;
			pos = parse_value(input, pos, dummy, err_pos, depth + 1, pool, sax);
		}
		else
		//解析value
	{
		
		if (pool) {
			void* mem = pool->allocate(sizeof(JSON));//从池里拿内存
			JSON* raw = new (mem) JSON();//会再分配内存，而是直接在 mem指向的那块内存上调用 JSON 的构造函数
			raw->mark_from_pool();//调用from_pool = true;默认
			child = std::unique_ptr<JSON>(raw);//类型转换
		}
		else {
			child = std::make_unique<JSON>();
		}
		pos = parse_value(input, pos, *child, err_pos, depth + 1, pool, sax);
		node.emplace(key, std::move(child));
	}
		if (pos == std::string_view::npos)
			return std::string_view::npos;
		//保存节点
		//child->set_key(std::move(key));
		//std::cout << "[DEBUG] key = [" << key << "]\n";
		
		//跳过空白，检查逗号或结束符
		pos = skip(input, pos);
		if (pos >= input.size())
		{
			err_pos = pos;
			return std::string_view::npos;
		}

		// 如果遇到了 '}'，说明对象解析结束，跳出循环
		if (input[pos] == '}')
		{
			pos++; // 跳过 '}'
			if (sax && sax->on_object_end)sax->on_object_end();
			return pos; // 正常返回
		}

		// 如果遇到了 ','，说明还有下一个键值对，继续循环
		if (input[pos] == ',')
		{
			pos++;
			pos = skip(input, pos);
			continue; // 或者直接进入下一次循环
		}

		// 既不是 '}' 也不是 ','，才是真的语法错误
		err_pos = pos;
		return std::string_view::npos;
	}
	return pos;
}
//cJSON* cJSON_ParseWithOpts(const char* value, const char** return_parse_end, int require_null_terminated)




//解析任意json值返回的是读到哪里了
size_t parse_value(std::string_view input, size_t pos, JSON& node, size_t& err_pos,int depth, JsonPool* pool,SaxParser *sax)
{
	pos = skip(input, pos);

	if (pos >= input.size())
	{
		err_pos = pos;
		return std::string_view::npos;
	}
	char c = input[pos];

	if (c == 'n') {                                 //先判首字符再比长度
		if (pos + 4 <= input.size() && input.compare(pos, 4, "null") == 0) {
			if (sax && sax->on_null)sax->on_null();
			if (sax)return pos + 4;
			node.set_null();
			return pos + 4;
		}
		err_pos = pos; return std::string_view::npos;
	}
	if (c == 't') {
		if (pos + 4 <= input.size() && input.compare(pos, 4, "true") == 0) {
			if (sax && sax->on_bool)sax->on_bool(true);
			if (sax)return pos + 4;
			node.set_bool(1);
			return pos + 4;
		}
		err_pos = pos; return std::string_view::npos;
	}
	if (c == 'f') {
		if (pos + 5 <= input.size() && input.compare(pos, 5, "false") == 0) {
			if (sax && sax->on_bool)sax->on_bool(false);
			if (sax)return pos + 5;
			node.set_bool(0);
			return pos + 5;
		}
		err_pos = pos; return std::string_view::npos;
	}
	if (c == '\"')//如果为“则为字符串开头
	{
		return parse_string(input, pos, node, err_pos,sax);
	}
	if (c =='-' || std::isdigit(static_cast<unsigned char>(c)))//判断字符是不是0~9 阿拉伯数字。
	{
		return parse_number(input, pos, node, err_pos,sax);
	}
	if (c == '[')
	{
		return parse_array(input, pos, node, err_pos,depth,pool,sax);
	}
	if (c == '{')
	{
		return parse_object(input, pos, node, err_pos,depth,pool,sax);
	}
	err_pos = pos;
	return std::string_view::npos;
}

//将 cJSON 节点转换为字符串（分发到具体类型的打印函数）
void print_value(JSON& item, int depth, int fmt, std::string& out);

//打印json的数组，depth 是当前数组本身的层级
/*fmt = 0：紧凑模式，不换行、不加缩进
输出示例：[123, "abc", { "a":1 }]
fmt != 0：美化格式化，输出换行、缩进，方便人阅读*/
 static void print_array(JSON& item, int depth, int fmt, std::string& out)
{
	out += '[';//提前打印左边进行判断
	const auto& children = item.getchildren();///获取children的全部节点
	if (children.empty())
	{//空数组打印[]
		out += ']';
		return;
	}//lambda表达式来打印空格
	
	auto indent = [&](int d)
		{
			for (int i = 0; i < d; i++)
				out += "  ";

		};
	bool first = true;//打印，和\n条件第一个不用
	for (const auto& child : children)
	{//遍历访问children中的数组数据
		if (!first)
		{
			out += ',';
		}
		if (fmt)
		{//换行只在这里加一次：每个元素前面一个 '\n' + 缩进
			out += '\n';
			indent(depth + 1);//数组里面每一个元素，要比数组本身多缩进一级
		}
		print_value(*child, depth + 1, fmt, out);//通过递归打印
		first = false;
	}//如果只有一个节点
	if (fmt)
	{
		out += '\n';
		indent(depth);
	}
	out += ']';
}

//打印json对象
static void print_object(JSON& item, int depth, int fmt, std::string& out)
{
	out += '{';
	const auto& children = item.getchildren();
	if (children.empty())
	{
		out += '}';
		return;
	}
	auto indent = [&](int d)
		{
			for (int i = 0; i < d; i++)
			{
				out += "  ";
			}
		};
	if (fmt)
	{
		out += '\n';
	}
	bool first = true;
	for (const auto& child : children)
	{
		if (!first)
		{
			out += ',';
			if (fmt)
				out += '\n';
		}
		if (fmt)
		{
			indent(depth + 1);
		}
		print_string(out, child->getkey());
		out += ':';
		if (fmt) out += ' ';  // 格式化时冒号后加个空格，好看一点
		print_value(*child, depth + 1, fmt, out);  // 递归输出 value
		first = false;
	}
	if (fmt)
	{
		out += '\n';
		indent(depth);
	}
	out += '}';
}


//将 cJSON 节点转换为字符串（分发到具体类型的打印函数）
void print_value(JSON& item, int depth, int fmt, std::string& out)
{
	using type = JSON::Type;
	switch (item.get_type())
	{
	case type::Null:
		out += "null";
		break;
	case type::False:
		out += "false";
		break;
	case type::True:
		out += "true";
		break;
	case type::Number:
		format_number(item, out);
		break;
	case type::Int:
		format_number(item, out);
		break;
	case type::String:
		print_string(out,item.string_value());
		break;
	case type::Array:
		print_array(item, depth, fmt, out);
		break;
	case type::Object:
		print_object(item, depth, fmt, out);
		break;
	default:
		out += "null";
		break;
	}
}
//创建对应的值节点并改变type
std::unique_ptr<JSON> create_null(void)
{
	auto item = std::make_unique<JSON>();
	item->type = JSON::Type::Null;

	return item;
}

std::unique_ptr<JSON> create_true(void)
{
	auto item = std::make_unique<JSON>();
	item->type = JSON::Type::True;
	return item;
}

std::unique_ptr<JSON> create_false(void)
{
	auto item = std::make_unique<JSON>();
	item->type = JSON::Type::False;
	return item;
}

std::unique_ptr<JSON> create_bool(int b)
{
	auto item = std::make_unique<JSON>();
	item->type = b ? JSON::Type::True : JSON::Type::False;
	return item;
}

std::unique_ptr<JSON> create_number(double num)
{
	auto item = std::make_unique<JSON>();
	item->type = JSON::Type::Number;
	item->valuedouble = num;
	item->valueint = static_cast<int>(num);
	return item;
}

std::unique_ptr<JSON> create_string(const std::string& s)
{
	auto item = std::make_unique<JSON>();
	item->type = JSON::Type::String;
	item->valuestring = s; // std::string直接赋值，不需要strdup
	return item;
}

std::unique_ptr<JSON> create_array(void)
{
	auto item = std::make_unique<JSON>();
	item->type = JSON::Type::Array;
	return item;
}

std::unique_ptr<JSON> create_object(void)
{
	auto item = std::make_unique<JSON>();
	item->type = JSON::Type::Object;
	return item;
}


//获得数组长度vector
size_t array_size(const JSON* array)
{
	if (array == nullptr)
		return 0;
	if (array->get_type() != JSON::Type::Array)
		return 0;
	return array->getchildren().size();
}
//获得特定的节点
const JSON* get_array_item( const JSON* children, size_t idx)
{
	if (children == nullptr) return nullptr;
	if (children->get_type() != JSON::Type::Array) return nullptr;
	if (idx >= children->getchildren().size()) return nullptr;
	return children->getchildren()[idx].get();
}
//获得特定的节点内容按键名查找
const JSON* get_object_item(const JSON* children, std::string_view key)
{
	if (children == nullptr) return nullptr;
	if (children->get_type() != JSON::Type::Object) return nullptr;
	for (const auto& child : children->getchildren())
	{
		if (child->getkey() == key)
			return child.get();
	}
	return nullptr;
}
// array节点追加子节点，接管item所有权添加节点到尾部
void JSON:: push_back( std::unique_ptr<JSON> item)
{
	if (type != Type::Array) return;
	children.push_back(std::move(item));
}
//添加节点到对象尾部
void JSON::emplace(std::string key, std::unique_ptr<JSON>item)
{
	//std::cout << "[DEBUG] emplace key = [" << key << "]\n";
	if (type!= Type::Object)return;
	item->set_key(key);//先设置键值
	children.push_back(std::move(item));//在放到尾部并转交控制权
}
//把元素从vector中移除移除idx项
std::unique_ptr<JSON>JSON:: take_from_array( size_t idx)
{
	if (type != Type::Array) return nullptr;
	auto& vec = children;
	if (idx >= vec.size()) return nullptr;

	auto out = std::move(vec[idx]);//需要move不然erase直接删除了idx项内存
	vec.erase(vec.begin() + idx);//idx项被删除
	return out;   //返回idx项的控制权
}
//删除第idx项然后释放
void JSON::erase_from_array(size_t idx)
{
	if (type != Type::Array)return;
	auto& vec = children;
	if (idx >= vec.size())return;
	vec.erase(vec.begin() + idx);
}
//删除idx项然后返回idx项
std::unique_ptr<JSON>JSON::take_from_object(std::string_view key)
{
	if (type != JSON::Type::Object)return nullptr;
	auto& vec = children;
	for (size_t i = 0; i < vec.size(); ++i)
	{
		if (vec[i]->getkey() == key)//key为符合标志
		{
			auto out = std::move(vec[i]);
			vec.erase(vec.begin() + i);
			return out;
		}
	}
	return nullptr;
}
//根据key进行删除
void JSON::erase_from_object(std::string_view key)
{
	if (type != Type::Object) return;
	auto& vec = children;
	for (size_t i = 0; i < vec.size(); ++i)
	{
		if (vec[i]->getkey() == key)//符合然后删除
		{
			vec.erase(vec.begin() + i);//等价与vec【i】
			return;
		}
	}
}
//在指定位置插入
void JSON::insert_in_array(size_t idx, std::unique_ptr<JSON> newitem)
{
	if (type!= Type::Array) return;
	auto& vec = children;
	if (idx > vec.size())
	{
		vec.push_back(std::move(newitem));
	}
	else//insert第一个参数为插入位置，第二个参数为插入内容后面的往后移一位
	{
		vec.insert(vec.begin() + idx, std::move(newitem));
	}
}
//旧元素被 erase 自动销毁，传入新节点
void JSON::replace_in_array(size_t idx, std::unique_ptr<JSON> newitem)
{
	if (type != Type::Array) return;
	auto& vec = children;
	if (idx >= vec.size()) return;
	vec[idx] = std::move(newitem);
}
//找到配对的key然后插入newitem到对应节点
void JSON::replace_in_object(std::string key, std::unique_ptr<JSON> newitem)
{
	if (type != Type::Object) return;
	auto& vec = children;
	for (size_t i = 0; i < vec.size(); ++i)
	{
		if (vec[i]->getkey() == key)
		{
			newitem->set_key(std::move(key));
			replace_in_array( i, std::move(newitem));
			return;
		}
	}
}
/* 从整型数组创建 JSON 数组 */
std::unique_ptr<JSON>create_int_array(const int* number, int count)
{
	std::unique_ptr<JSON>a = create_array();
	if (!a || number == nullptr || count <= 0)
	{
		return a;
	}
	for (int i = 0; i < count; i++)
	{
		auto n = create_number(number[i]);
		a->push_back( std::move(n));
	}
	return a;
}
/* 从单精度浮点数组创建 JSON 数组 */
std::unique_ptr<JSON>create_float_array(const float* numbers, int count)
{
	std::unique_ptr<JSON>a = create_array();
	if (!a || numbers == nullptr || count <= 0)
	{
		return a;
	}
	for (int i = 0; i < count; i++)
	{
		auto n = create_number(numbers[i]);
		a->push_back(std::move(n));

	}
	return a;
}
/* 从双精度浮点数组创建 JSON 数组 */
std::unique_ptr<JSON>create_double_array(const double* numbers, int count)
{
	std::unique_ptr<JSON>a = create_array();
	if (!a || numbers == nullptr || count <= 0)
	{
		return a;
	}
	for (int i = 0; i < count; i++)
	{
		auto n = create_number(numbers[i]);
		a->push_back(std::move(n));

	}
	return a;
}
/* 从字符串数组创建 JSON 数组 */
std::unique_ptr<JSON>create_string_array(const std::string* numbers, int count)
{
	std::unique_ptr<JSON>a = create_array();
	if (!a || numbers == nullptr || count <= 0)
	{
		return a;
	}
	for (int i = 0; i < count; i++)
	{
		auto n = create_string(numbers[i]);
		a->push_back(std::move(n));

	}
	return a;
}

/* 压缩json字符串：移除所有空白字符*/
void minify(std::string &json)
{
	size_t write_pos = 0;
	size_t read_pos = 0;
	const size_t len = json.size();//防溢出
	while (read_pos < len)
	{
		char ch = json[read_pos];//跳过空格
		if (ch == ' ' || ch == '\t' || ch == '\r' || ch == '\n')
		{
			read_pos++;
		}
		else if (ch == '/' && read_pos + 1 < len && json[read_pos + 1] == '/')//跳过//
		{
			while (read_pos < len && json[read_pos] != '\n')read_pos++;
		}
		else if (ch == '/' && read_pos + 1 < len && json[read_pos + 1] == '*')
		{//跳过/**/
			read_pos += 2;
			while (read_pos + 1 < len && !(json[read_pos + 1] == '/' && json[read_pos] == '*'))
				read_pos++;
			read_pos += 2;
		}
		else if (ch == '"')
		{//复制有效的内容并开辟空间
			json[write_pos++] = json[read_pos++];
			while (read_pos < len && json[read_pos] != '"')
			{
				// 转义字符 \ ，跳过下一个字符
				if (json[read_pos] == '\\' && read_pos + 1 < len)
				{
					json[write_pos++] = json[read_pos++];
				}
				json[write_pos++] = json[read_pos++];
			}
			json[write_pos++] = json[read_pos++];
		}else
		{
			json[write_pos++] = json[read_pos++];
		}
	}json.resize(write_pos);
}
//拷贝选择false只复制本层节点子树不复制，true深拷贝
std::unique_ptr<JSON>clone(const JSON* item,bool recurse)
{
	if (!item)
	{
		return nullptr;
	}

	auto newitem=std::make_unique<JSON>();//auto newitem  std::unique_ptr<JSON> newitem
	newitem->set_bool(false); // 占位，后面覆盖type
	newitem->type = item->get_type();
	newitem->valueint = item->get_valueint();
	newitem->valuedouble = item->get_valuedouble();
	newitem->valuestring = item->string_value();
	newitem->key = item->getkey();
	if (!recurse)
	{
		return newitem;
	}
	const auto& src_children = item->children; // 访问私有成员，需要友元
	for (const auto& child : src_children)
	{
		auto sub_copy = clone(child.get(), true);//child.get()  返回裸指针 const JSON*
		if (!sub_copy)
		{
			// unique_ptr自动释放已经分配的节点，不需要手动销毁
			newitem.reset();
			return nullptr;
		}
		newitem->children.push_back(std::move(sub_copy));
	}

	return newitem;
}
//用于添加错误的位置方便调出都存在了r.error_pos里
ParseResult parse(std::string_view input)
{
	ParseResult r;
	if (input.empty())//如果为空则头就错了
	{
		r.error_pos = 0;
		return r;
	}
#ifndef MYJSON_POOL_THRESHOLD
#define MYJSON_POOL_THRESHOLD 65536   // 手动编译时的默认值
#endif
	constexpr size_t POOL_THRESHOLD = MYJSON_POOL_THRESHOLD;
	bool use_pool = (input.size() >= POOL_THRESHOLD);
	if (use_pool)
	{
		r.pool = std::make_shared<JsonPool>();
		r.pool->reserve(input.size()/4);
	}
	std::unique_ptr<JSON> root;
	if (use_pool) {
		void* mem = r.pool->allocate(sizeof(JSON));
		JSON* raw = new (mem) JSON();
		raw->mark_from_pool();
		root = std::unique_ptr<JSON>(raw);
	}
	else {
		root = std::make_unique<JSON>();
	}
	size_t err_pos = std::string_view::npos;
	std::size_t pos = 0;
	pos = skip(input, pos);
	if (pos == input.size())
	{
		r.error_pos = pos;
		return r;
	}
	std::size_t end = parse_value(input, pos, *root, err_pos, 0, use_pool ? r.pool.get() : nullptr);//返回读到哪里
	if (err_pos != std::string_view::npos || end == 0)//只有err_pos为0且end不为0的情况下才算成功否则返回失败位置
	{
		r.error_pos = err_pos;
		return r;
	}
	while (end < input.size() && isspace(static_cast<unsigned char>(input[end])))//跳过空格
		end++;
	if (end != input.size())//如果空格跳完后面还有东西则返回end
	{
		r.error_pos = end;
		return r;
	}
	r.root = std::move(root);//将root对象所有权给r
	r.ok = true;//解析状态为正确
	/*if (!r.ok) {
		size_t show = std::min(r.error_pos, input.size());
		std::cerr << "FAIL at " << show << ": near ["
			<< input.substr(show, std::min<size_t>(20, input.size() - show)) << "]\n";
	}*/
	return r;//方便后面调用知道错误坐标

}
std::size_t JSON::parse_sax(const std::string& text, SaxParser& sp, std::size_t& err_pos)
{
	JSON dummy;
	err_pos = std::string_view::npos;
	std::size_t end = parse_value(text, 0, dummy, err_pos, 0, nullptr, &sp);
	if (err_pos != std::string_view::npos || end == std::string_view::npos)return std::string_view::npos;
	end = skip(text, end);
	if (end != text.size()) { err_pos = end; return std::string_view::npos; }
	if (sp.on_document_end)sp.on_document_end();
	return end;
}
void add_string_to_object(JSON* parent, std::string key, std::string value)
{
	if (!parent) return;
	auto n = std::make_unique<JSON>();
	n->set_string(value);
	parent->emplace( key, std::move(n));
}
void add_number_to_object(JSON* parent, std::string key, double value)
{
	if (!parent) return;
	auto n = std::make_unique<JSON>();
	n->set_double(value);
	parent->emplace(key,std::move(n));
}
void add_bool_to_object(JSON* parent, std::string key, bool value)
{
	if (!parent) return;
	auto n = std::make_unique<JSON>();
	n->set_bool(value);
	parent->emplace( key, std::move(n));
}
std::unique_ptr<JSON>make_object()
{
	auto n = std::make_unique<JSON>();
	n->set_object();
	return n;
}
void add_object_to_array(JSON*parent)
{
	if (!parent) return;
	auto n = std::make_unique<JSON>();
	n->set_object();
	parent->push_back( std::move(n));
}
void add_string_to_array(JSON* parent, std::string value)
{
	if (!parent) return;
	auto n = std::make_unique<JSON>();
	n->set_string(value);
	parent->push_back( std::move(n));
}
void add_number_to_array(JSON* parent, double value)
{
	if (!parent) return;
	auto n = std::make_unique<JSON>();
	n->set_double(value);
	parent->push_back( std::move(n));
}
std::string to_string(JSON& node)
{
	std::string out;
	print_value(node, 0, 0, out);
	return out;
}
std::string to_string_pretty(JSON& node)
{
	std::string out;
	print_value(node, 0, 1, out);
	return out;
}
