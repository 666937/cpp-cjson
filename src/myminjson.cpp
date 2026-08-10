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
//0为s1大于s2及s1不等于s2，1为s1=s2或s1小于s2
bool JSON_isequal(const std::string_view s1, const std::string_view s2)
{
	return s1.size()==s2.size()&&
	 std::equal(
		s1.begin(), s1.end(),
		s2.begin(),
		[](char a, char b)
		{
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
static const std::string_view parse_number(m_JSON &item, const std::string_view num)
{
	if (num.empty())return num;
	double n = 0, sign = 1, scale = 0;
	int esign = 1, escale = 0;
	size_t i = 0;
	if (i<num.size()&&num[i] == '-')
		sign = -1, i++;
	if (i < num.size() && num[i] == '0')
	{
		i++;
		if (i < num.size() && num[i] >= '0' && num[i] <= '9')
			return num;
	}
	if (i < num.size() && num[i] >= '1' && num[i] <= '9')
	{
		while (i < num.size() && num[i] >= '0' && num[i] <= '9') {
			n = (n * 10) + (num[i++] - '0');
		}
	}
	if (i<num.size()-1&&num[i] == '.' && num[i + 1] >= '0' && num[i + 1] <= '9')
		do n = (n * 10) + (num[i++] - '0'), scale--;
	while (num[i] >= '0' && num[i] <= '9');
	if (num[i] == 'e' || num[i] == 'E')
	{
		i++;
		if (i < num.size() && num[i] == '+')
			i++;
		else if (i < num.size() && num[i] == '-')
		{
			esign = -1;
			i++;
		}
		while (i < num.size() && num[i] >= '0' && num[i] <= '9')
		{
			escale = escale * 10 + (num[i] - '0');
			i++;
		}
	}
	n = sign * n *std:: pow(10.0, (scale + esign*escale));

	item.set_number(n);
	return num.substr(i);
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
static std::string print_number(m_JSON& item,std::string &out)
{
	const int i = item.getint();
	const double d = item.getdouble();
	if (d == 0.0)
	{
		out.append("0");
	}
	else if (std::fabs(static_cast<double>(i) - d) <= DBL_EPSILON && d <= INT_MAX && d >= INT_MIN)
	{
		char buf[21];
		std::snprintf(buf, sizeof(buf), "%d", i);
		out.append(buf);
	}
	else
	{
		char buf[64];
		if (std::fabs(std::floor(d) - d) <= DBL_EPSILON && std::fabs(d) < 1.0e60)
		{
			std::snprintf(buf, sizeof(buf), "%.0f", d);
		}
		else if (std::fabs(d) < 1.0e-6 || std::fabs(d) > 1.0e9)
		{
			std::snprintf(buf, sizeof(buf), "%e", d);
		}
		else
		{
			std::snprintf(buf, sizeof(buf), "%f", d);
		}
		out.append(buf);
	}
	return out;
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

//
size_t parse_string(std::string_view input, size_t pos, m_JSON& node, size_t& err_pos)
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
	if (ch != '\\')//不是/直接写入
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
					if (!(pos + 6) > input.size() && input[pos] == '\\' && input[pos] == 'u')
					{
						err_pos = pos;
						return std::string_view::npos;
					}
					pos += 2;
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
				case 4: *--p = static_cast<char>((cp | 0x80U) & 0xBFU); cp >>= 6U;
				case 3: *--p = static_cast<char>((cp | 0x80U) & 0xBFU); cp >>= 6U;
				case 2: *--p = static_cast<char>((cp | 0x80U) & 0xBFU); cp >>= 6U;
				case 1: *--p = static_cast<char>(cp | firstByteMark[bytes_len]);
				}
				for (int i = 0; i < bytes_len; ++i)
				{
					out_buf.push_back(utf8_buf[i]);
				}
			}
			default:
				out_buf.push_back(esc);
				++pos;
				break;
				
		}
	}
	}
	if (!(pos < input.size() && input[pos] == '"'))
	{
		err_pos = pos;
		return std::string_view::npos;
	}
	++pos;
	node.set_string(out_buf);
	return pos;

}