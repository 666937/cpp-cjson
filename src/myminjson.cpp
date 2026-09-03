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
//全局静态字符串用于返回错误位置
static const std::string ep;
//取地址后再转换为实际值
const std::string* JSON_GetErrorPtr() { return &ep; }

bool JSON_isequal(const std::string_view s1, const std::string_view s2)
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
//字符串复制函数可以省略
static std::string JSON_strdup(const std::string_view str)
{
	std::string src{ str };
	return src;
}
//解析JSON数字字符串
size_t parse_number(std::string_view input, size_t pos, m_JSON& node, size_t& err_pos)
{
	err_pos = input.size();//错误地址默认为输入字符串的长度
	size_t i = pos;//设置开始位置

	if (i >= input.size())//如果大于尺寸则直接返回解析失败标记 npos
	{
		err_pos = pos;
		return std::string_view::npos;
	}

	double n = 0.0, sign = 1.0, scale = 0.0;//sign为符号标志 ，n为将数字连接起来如123这样，
	int esign = 1;
	int escale = 0;

	// 负号
	if (i < input.size() && input[i] == '-')
	{
		sign = -1.0;
		++i;//往后读取input
	}

	// 整数部分
	if (i < input.size() && input[i] == '0')
	{
		++i;
		// 0后面不能跟数字，如 0123 是非法JSON数字
		if (i < input.size() && input[i] >= '0' && input[i] <= '9')
		{
			err_pos = i;
			return std::string_view::npos;
		}
	}
	else if (i < input.size() && input[i] >= '1' && input[i] <= '9')
	{
		while (i < input.size() && input[i] >= '0' && input[i] <= '9')
		{
			n = (n * 10.0) + (input[i] - '0');//如何123否则就是1+2+3
			++i;
		}
	}
	else
	{
		// 既不是0也不是1‑9，数字格式错误
		err_pos = i;
		return std::string_view::npos;
	}

	// 小数部分 .xxx，i+1是因为有个小数点
	if (i + 1 < input.size() && input[i] == '.' && input[i + 1] >= '0' && input[i + 1] <= '9')
	{
		++i; // 跳过 '.'
		while (i < input.size() && input[i] >= '0' && input[i] <= '9')
		{
			n = (n * 10.0) + (input[i] - '0');
			scale -= 1.0;//scale 用来记录小数需要除以 10 的次数
			++i;
		}
	}

	// 指数 e E
	if (i < input.size() && (input[i] == 'e' || input[i] == 'E'))
	{
		++i;
		esign = 1;//esign为了计算E e的指数以及符号
		if (i < input.size() && input[i] == '+')
		{
			++i;
		}
		else if (i < input.size() && input[i] == '-')
		{
			esign = -1;
			++i;
		}
		// 指数必须至少有一位数字
		if (!(i < input.size() && input[i] >= '0' && input[i] <= '9'))
		{
			err_pos = i;
			return std::string_view::npos;
		}
		escale = 0;//escale用来记录指数规格
		while (i < input.size() && input[i] >= '0' && input[i] <= '9')
		{
			escale = escale * 10 + (input[i] - '0');
			++i;
		}
	}

	// 计算最终数值
	n = sign * n * std::pow(10.0, scale + esign * escale);
	//sign：整体正负；scale：小数部分的 10 的幂次；`
	//esign * escale：e / E 带来的指数；如-5
	//总和 scale + esign * escale 是整体 10 的指数。
	node.set_number(n);

	// 返回解析完成后下一个字符的下标
	return i;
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
//当前代码未调用，预留给后续高性能序列化场景
//确保buffer有足够剩余空间存放needed字节，返回末尾待写入裸指针
static char*ensure(std::string& buffer, size_t needed)
{
	size_t buffer_total = buffer.size() + needed;
	if (buffer_total > buffer.capacity())
	{
		buffer.reserve(buffer_total);
	}
	char* str = &buffer[buffer.size()];
	return str;
}

//将数字转换为字符串
static void print_number(m_JSON& item,std::string &out)
{
	const int i = item.getint();
	const double d = item.getdouble();
	// 分支1：数值等于0，直接输出字符串"0"
	if (d == 0.0)
	{
		out.append("0");
	}
	// 分支2：可以安全当成int输出
	else if (std::fabs(static_cast<double>(i) - d) <= DBL_EPSILON && d <= INT_MAX && d >= INT_MIN)
	{
		char buf[21];
		std::snprintf(buf, sizeof(buf), "%d", i);
		out.append(buf);
	}
	// 分支3：不能当做int，按浮点数处理
	else
	{
		char buf[64];
		// 子条件A：是整数（小数部分为0）并且绝对值不要过于巨大，输出无小数的浮点 %.0f
		// 例如 123.0 输出"123"
		if (std::fabs(std::floor(d) - d) <= DBL_EPSILON && std::fabs(d) < 1.0e60)
		{
			std::snprintf(buf, sizeof(buf), "%.0f", d);
		}
		// 子条件B：极小(<1e‑6) 或者 极大(>1e9)  使用科学计数法%e
		// 例如：0.000001 1.000000e‑06；12345678901 1.234568e+10
		else if (std::fabs(d) < 1.0e-6 || std::fabs(d) > 1.0e9)
		{
			std::snprintf(buf, sizeof(buf), "%e", d);
		}
		// 子条件C：普通小数，输出普通小数
		else
		{
			std::snprintf(buf, sizeof(buf), "%f", d);
		}
		out.append(buf);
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
size_t parse_string(std::string_view input, size_t pos,T&& node, size_t& err_pos)
{
	unsigned h = 0;
	err_pos = input.size();//错误位置默认为输入的字符长度
	if (pos > input.size() || input[pos] != '"')//超出长度或开头不是“则退出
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
					if ((pos + 6) > input.size() && !(input[pos] == '\\' && input[pos+1] == 'u'))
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
				case 4: *--p = static_cast<char>((cp | 0x80U) & 0xBFU); cp >>= 6U; break;
				case 3: *--p = static_cast<char>((cp | 0x80U) & 0xBFU); cp >>= 6U; break;
				case 2: *--p = static_cast<char>((cp | 0x80U) & 0xBFU); cp >>= 6U; break;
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
	if constexpr (std::is_same_v<std::decay_t<T>, m_JSON>)
	{
		//输出到JSON节点
		node.set_string(std::move(out_buf));
	}
	else if constexpr (std::is_same_v<std::decay_t<T>, std::string>)
	{
		//输出到普通string（用于object key）
		node = std::move(out_buf);
	}
	return pos;
}

/*将普通的c字符串转换成json格式（添加双引号并转义特殊字符）
参数：str原字符串
返回转换后的字符串*/
std::string print_string_ptr(std::string_view str)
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
	out += print_string_ptr(str); // 把结果追加到 out 中
}

///跳过空格 \t \r \n，返回新pos
size_t skip(std::string_view input, size_t pos)
{
	while (pos < input.size() && std::isspace(static_cast<unsigned char>(input[pos])))
	{
		pos++;
	}
	return pos;
}
//解析数组
size_t parse_array(std::string_view input, size_t pos, m_JSON& node, size_t err_pos)
{
	err_pos = input.size();//初始化错误位置
	if (pos > input.size())//大于界限则直接退出
	{
		err_pos = pos;
		return std::string_view::npos;
	}
	if (input[pos] != '[')//json语法
	{
		err_pos = pos;
		return std::string_view::npos;
	}
	node.set_array();
	pos++;
	while (pos < input.size() && std::isspace(static_cast<unsigned char>(input[pos])))//isspace判断空白
		//只要还没读到字符串末尾，并且当前字符属于空白字符，就把位置往后移动一位；直到碰到非空白字符停下来。
		pos++;
	if (pos < input.size() && input[pos] == ']')
	{
		pos++;
		return pos;
	}
	while (true)
	{
		m_JSON& child_node = node.emplace_child();
		pos = parse_value(input, pos, child_node, err_pos);
		if (pos == std::string_view::npos)//如果为空size_t为无符号不能写<0
		{
			return std::string_view::npos;//找不到、无效位置、解析失败 代表值-1
		}
		while (pos < input.size() && std::isspace(static_cast<unsigned char>(input[pos])))
			pos++;
		if (pos >= input.size())
		{
			err_pos = pos;
			return std::string_view::npos;
		}

		// 遇到右括号，数组结束
		if (input[pos] == ']')
		{
			pos++;
			break;//读取结束
		}
		if (input[pos] != ',')
		{
			err_pos = pos;
			return std::string_view::npos;
		}
		pos++;
		while (pos < input.size() && std::isspace(static_cast<unsigned char>(input[pos])))
			pos++;
	}
	return pos;
}

//解析json对象
size_t parse_object(std::string_view input, size_t pos, m_JSON& node, size_t&err_pos)
{
	err_pos = input.size();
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
	node.set_object();
	pos++;
	pos = skip(input, pos);
	if (pos < input.size() && input[pos] == '}')
	{
		pos++;
		return pos;
	}
	while (true)
	{
		std::string key;//解析key
		pos = parse_string(input, pos, key, err_pos);
		if (pos == std::string_view::npos)
		{
			err_pos = pos;
			return std::string_view::npos;
		}
		pos++;//跳出：
		pos = skip(input, pos);
		//解析value
		auto child = std::make_unique<m_JSON>();
		pos = parse_value(input, pos, *child, err_pos);
		if (pos == std::string_view::npos)
			return std::string_view::npos;
		//保存节点
		//child->set_key(std::move(key));
		//std::cout << "[DEBUG] key = [" << key << "]\n";
		node.add_item_to_object(key, std::move(child));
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




//解析任意json值
size_t parse_value(std::string_view input, size_t pos, m_JSON& node, size_t& err_pos)
{
	err_pos = input.size();
	if (pos > input.size())
	{
		err_pos = pos;
		return std::string_view::npos;
	}
	if (input.substr(pos, 4) == "null")//如果为null跳过对应的位置数量
	{
		node.set_null();
		return pos + 4;
	}
	if (input.substr(pos, 5) == "false")
	{
		node.set_bool(0);
		return pos + 5;
	}
	if (input.substr(pos, 4) == "true")
	{
		node.set_bool(1);
		return pos + 4;
	}
	if (input[pos] == '\"')//如果为“则为字符串开头
	{
		return parse_string(input, pos, node, err_pos);
	}
	if (input[pos] == '-' || std::isdigit(static_cast<unsigned char>(input[pos])))//判断字符是不是0~9 阿拉伯数字。
	{
		return parse_number(input, pos, node, err_pos);
	}
	if (input[pos] == '[')
	{
		return parse_array(input, pos, node, err_pos);
	}
	if (input[pos] == '{')
	{
		return parse_object(input, pos, node, err_pos);
	}
	err_pos = pos;
	return std::string_view::npos;
}

//将 cJSON 节点转换为字符串（分发到具体类型的打印函数）
void print_value(m_JSON& item, int depth, int fmt, std::string& out);

//打印json的数组，depth 是当前数组本身的层级
/*fmt = 0：紧凑模式，不换行、不加缩进
输出示例：[123, "abc", { "a":1 }]
fmt != 0：美化格式化，输出换行、缩进，方便人阅读*/
 static void print_array(m_JSON& item, int depth, int fmt, std::string& out)
{
	out += '[';//提前打印左边进行判断
	const auto& children = item.getchildren();///获取children的全部节点
	if (children.empty())
	{//空数组打印[]
		out += ']';
		return;
	}//lambda表达式来打印空格
	out += '\n';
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
			if (fmt)out += '\n';
		}
		if (fmt)
		{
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

//输出带转义、带双引号的字符串，用于对象key和string类型节点
static void print_string_escaped(const std::string& s, std::string& out)
{
	out += '"';
	for (char ch : s)
	{
		switch (ch)
		{
		case '"':  out += "\\\""; break;
		case '\\': out += "\\\\"; break;
		case '\n': out += "\\n";  break;
		case '\r': out += "\\r";  break;
		case '\t': out += "\\t";  break;
		case '\b': out += "\\b";  break;
		case '\f': out += "\\f";  break;
		default:
			out += ch;
			break;
		}
	}
	out += '"';
}
//打印json对象
static void print_object(m_JSON& item, int depth, int fmt, std::string& out)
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
		print_string_escaped(child->getkey(), out);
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
void print_value(m_JSON& item, int depth, int fmt, std::string& out)
{
	using type = m_JSON::Type;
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
		print_number(item, out);
		break;
	case type::String:
		print_string(out,item.getstring());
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
std::unique_ptr<m_JSON> JSON_CreateNull(void)
{
	auto item = std::make_unique<m_JSON>();
	item->type = m_JSON::Type::Null;
	return item;
}

std::unique_ptr<m_JSON> JSON_CreateTrue(void)
{
	auto item = std::make_unique<m_JSON>();
	item->type = m_JSON::Type::True;
	return item;
}

std::unique_ptr<m_JSON> JSON_CreateFalse(void)
{
	auto item = std::make_unique<m_JSON>();
	item->type = m_JSON::Type::False;
	return item;
}

std::unique_ptr<m_JSON> JSON_CreateBool(int b)
{
	auto item = std::make_unique<m_JSON>();
	item->type = b ? m_JSON::Type::True : m_JSON::Type::False;
	return item;
}

std::unique_ptr<m_JSON> JSON_CreateNumber(double num)
{
	auto item = std::make_unique<m_JSON>();
	item->type = m_JSON::Type::Number;
	item->valuedouble = num;
	item->valueint = static_cast<int>(num);
	return item;
}

std::unique_ptr<m_JSON> JSON_CreateString(const std::string& s)
{
	auto item = std::make_unique<m_JSON>();
	item->type = m_JSON::Type::String;
	item->valuestring = s; // std::string直接赋值，不需要strdup
	return item;
}

std::unique_ptr<m_JSON> JSON_CreateArray(void)
{
	auto item = std::make_unique<m_JSON>();
	item->type = m_JSON::Type::Array;
	return item;
}

std::unique_ptr<m_JSON> JSON_CreateObject(void)
{
	auto item = std::make_unique<m_JSON>();
	item->type = m_JSON::Type::Object;
	return item;
}
//获得数组长度vector
size_t JSON_GetArraySize(const m_JSON* array)
{
	if (array == nullptr)
		return 0;
	if (array->get_type() != m_JSON::Type::Array)
		return 0;
	return array->getchildren().size();
}
//获得特定的节点
const m_JSON* get_array_item( const m_JSON* children, size_t idx)
{
	if (children == nullptr) return nullptr;
	if (children->get_type() != m_JSON::Type::Array) return nullptr;
	if (idx >= children->getchildren().size()) return nullptr;
	return children->getchildren()[idx].get();
}
//获得特定的节点内容按键名查找
const m_JSON* get_object_item(const m_JSON* children, std::string_view key)
{
	if (children == nullptr) return nullptr;
	if (children->get_type() != m_JSON::Type::Object) return nullptr;
	for (const auto& child : children->getchildren())
	{
		if (child->getkey() == key)
			return child.get();
	}
	return nullptr;
}
// array节点追加子节点，接管item所有权添加节点到尾部
void m_JSON:: add_item_to_array( std::unique_ptr<m_JSON> item)
{
	if (type != Type::Array) return;
	children.push_back(std::move(item));
}
//添加节点到对象尾部
void m_JSON::add_item_to_object(std::string key, std::unique_ptr<m_JSON>item)
{
	//std::cout << "[DEBUG] add_item_to_object key = [" << key << "]\n";
	if (type!= Type::Object)return;
	item->set_key(key);//先设置键值
	children.push_back(std::move(item));//在放到尾部并转交控制权
}
//把元素从vector中移除移除idx项
std::unique_ptr<m_JSON>m_JSON:: detach_item_from_array( size_t idx)
{
	if (type != Type::Array) return nullptr;
	auto& vec = children;
	if (idx >= vec.size()) return nullptr;

	auto out = std::move(vec[idx]);//需要move不然erase直接删除了idx项内存
	vec.erase(vec.begin() + idx);//idx项被删除
	return out;   //返回idx项的控制权
}
//删除第idx项然后释放
void m_JSON::delete_item_from_array(size_t idx)
{
	if (type != Type::Array)return;
	auto& vec = children;
	if (idx >= vec.size())return;
	vec.erase(vec.begin() + idx);
}
//删除idx项然后返回idx项
std::unique_ptr<m_JSON>m_JSON::detach_item_from_object(std::string_view key)
{
	if (type != m_JSON::Type::Object)return nullptr;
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
void m_JSON::delete_item_from_object(std::string_view key)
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
void m_JSON::insert_item_in_array(size_t idx, std::unique_ptr<m_JSON> newitem)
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
void m_JSON::replace_item_in_array(size_t idx, std::unique_ptr<m_JSON> newitem)
{
	if (type != Type::Array) return;
	auto& vec = children;
	if (idx >= vec.size()) return;
	vec[idx] = std::move(newitem);
}
//找到配对的key然后插入newitem到对应节点
void m_JSON::replace_item_in_object(std::string key, std::unique_ptr<m_JSON> newitem)
{
	if (type != Type::Object) return;
	auto& vec = children;
	for (size_t i = 0; i < vec.size(); ++i)
	{
		if (vec[i]->getkey() == key)
		{
			newitem->set_key(std::move(key));
			replace_item_in_array( i, std::move(newitem));
			return;
		}
	}
}
/* 从整型数组创建 JSON 数组 */
std::unique_ptr<m_JSON>CreateIntArray(const int* number, int count)
{
	std::unique_ptr<m_JSON>a = JSON_CreateArray();
	if (!a || number == nullptr || count <= 0)
	{
		return a;
	}
	for (int i = 0; i < count; i++)
	{
		auto n = JSON_CreateNumber(number[i]);
		a->add_item_to_array( std::move(n));
	}
	return a;
}
/* 从单精度浮点数组创建 JSON 数组 */
std::unique_ptr<m_JSON>CreateFloatArray(const float* numbers, int count)
{
	std::unique_ptr<m_JSON>a = JSON_CreateArray();
	if (!a || numbers == nullptr || count <= 0)
	{
		return a;
	}
	for (int i = 0; i < count; i++)
	{
		auto n = JSON_CreateNumber(numbers[i]);
		a->add_item_to_array(std::move(n));

	}
	return a;
}
/* 从双精度浮点数组创建 JSON 数组 */
std::unique_ptr<m_JSON>CreateDoubleArray(const double* numbers, int count)
{
	std::unique_ptr<m_JSON>a = JSON_CreateArray();
	if (!a || numbers == nullptr || count <= 0)
	{
		return a;
	}
	for (int i = 0; i < count; i++)
	{
		auto n = JSON_CreateNumber(numbers[i]);
		a->add_item_to_array(std::move(n));

	}
	return a;
}
/* 从字符串数组创建 JSON 数组 */
std::unique_ptr<m_JSON>CreateStringArray(const std::string* numbers, int count)
{
	std::unique_ptr<m_JSON>a = JSON_CreateArray();
	if (!a || numbers == nullptr || count <= 0)
	{
		return a;
	}
	for (int i = 0; i < count; i++)
	{
		auto n = JSON_CreateString(numbers[i]);
		a->add_item_to_array(std::move(n));

	}
	return a;
}

/* 压缩json字符串：移除所有空白字符*/
void JSON_Minify(std::string &json)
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
std::unique_ptr<m_JSON>duplicate(const m_JSON* item,bool recurse)
{
	if (!item)
	{
		return nullptr;
	}

	auto newitem=std::make_unique<m_JSON>();//auto newitem  std::unique_ptr<m_JSON> newitem
	newitem->set_bool(false); // 占位，后面覆盖type
	newitem->type = item->get_type();
	newitem->valueint = item->get_valueint();
	newitem->valuedouble = item->get_valuedouble();
	newitem->valuestring = item->getstring();
	newitem->key = item->getkey();
	if (!recurse)
	{
		return newitem;
	}
	const auto& src_children = item->children; // 访问私有成员，需要友元
	for (const auto& child : src_children)
	{
		auto sub_copy = duplicate(child.get(), true);//child.get()  返回裸指针 const m_JSON*
		if (!sub_copy)
		{
			// unique_ptr自动释放已经分配的节点，不需要手动销毁
			return nullptr;
		}
		newitem->children.push_back(std::move(sub_copy));
	}

	return newitem;
}
void add_string_to_object(m_JSON* parent, std::string key, std::string value)
{
	auto n = std::make_unique<m_JSON>();
	n->set_string(value);
	parent->add_item_to_object( key, std::move(n));
}
void add_number_to_object(m_JSON* parent, std::string key, double value)
{
	auto n = std::make_unique<m_JSON>();
	n->set_number(value);
	parent->add_item_to_object(key,std::move(n));
}
void add_bool_to_object(m_JSON* parent, std::string key, bool value)
{
	auto n = std::make_unique<m_JSON>();
	n->set_bool(value);
	parent->add_item_to_object( key, std::move(n));
}
std::unique_ptr<m_JSON>make_object()
{
	auto n = std::make_unique<m_JSON>();
	n->set_object();
	return n;
}
void add_object_to_array(m_JSON*parent)
{
	auto n = std::make_unique<m_JSON>();
	n->set_object();
	parent->add_item_to_array( std::move(n));
}
void add_string_to_aray(m_JSON* parent, std::string value)
{
	auto n = std::make_unique<m_JSON>();
	n->set_string(value);
	parent->add_item_to_array( std::move(n));
}
void add_number_to_array(m_JSON* parent, double value)
{
	auto n = std::make_unique<m_JSON>();
	n->set_number(value);
	parent->add_item_to_array( std::move(n));
}
std::string json_print(m_JSON& node)
{
	std::string out;
	print_value(node, 0, 0, out);
	return out;
}
std::string json_print_pretty(m_JSON& node)
{
	std::string out;
	print_value(node, 0, 1, out);
	return out;
}