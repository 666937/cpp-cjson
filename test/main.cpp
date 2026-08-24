#include <iostream>
#include<string>
#include<string_view>
#include<fstream>
#include "myminjson.h"
//解析，并输出内容
void doit(std::string_view text,m_JSON&node)
{
	std::string out;
	size_t err_pos{};
	node.set_null();
	size_t parse_end = parse_value(text, 0, node,err_pos);
	if (parse_end!=std::string_view::npos)
	{
		print_value(node, 0, 1,out);
		std::cout << out << '\n';
	}
	else
	{
		std::cout << "parse error at pos:" << err_pos << "\n";
	}

}
//读取文件信息并拷贝
bool dofile(const char* filename, m_JSON& node)
{
	std::ifstream fin(filename, std::ios::binary);//std::ios::binary二进制模式，不做任何转换
	if (!fin.is_open())
	{
		std::cout << "can not open file : " << filename << '\n';
		return false;
	}
	std::string data;
	fin.seekg(0, std::ios::end);
	auto len = fin.tellg();//获取长度
	fin.seekg(0, std::ios::beg);

	data.resize(static_cast<size_t>(len));
	fin.read(&data[0], static_cast<std::streamsize>(len));//拷贝从fin中读取长度len数据到data
	fin.close();

	doit(data, node);
	return true;
}
void create_objects()
{

}
int main(int argc, const char* argv[]) {
	m_JSON json;
	char text1[] = "{\n\"name\": \"Jack (\\\"Bee\\\") Nimble\", \n\"format\": {\"type\":       \"rect\", \n\"width\":      1920, \n\"height\":     1080, \n\"interlace\":  false,\"frame rate\": 24\n}\n}";
	char text2[] = "[\"Sunday\", \"Monday\", \"Tuesday\", \"Wednesday\", \"Thursday\", \"Friday\", \"Saturday\"]";
	char text3[] = "[\n    [0, -1, 0],\n    [1, 0, 0],\n    [0, 0, 1]\n	]\n";
	char text4[] = "{\n		\"Image\": {\n			\"Width\":  800,\n			\"Height\": 600,\n			\"Title\":  \"View from 15th Floor\",\n			\"Thumbnail\": {\n				\"Url\":    \"http:/*www.example.com/image/481989943\",\n				\"Height\": 125,\n				\"Width\":  \"100\"\n			},\n			\"IDs\": [116, 943, 234, 38793]\n		}\n	}";
	char text5[] = "[\n	 {\n	 \"precision\": \"zip\",\n	 \"Latitude\":  37.7668,\n	 \"Longitude\": -122.3959,\n	 \"Address\":   \"\",\n	 \"City\":      \"SAN FRANCISCO\",\n	 \"State\":     \"CA\",\n	 \"Zip\":       \"94107\",\n	 \"Country\":   \"US\"\n	 },\n	 {\n	 \"precision\": \"zip\",\n	 \"Latitude\":  37.371991,\n	 \"Longitude\": -122.026020,\n	 \"Address\":   \"\",\n	 \"City\":      \"SUNNYVALE\",\n	 \"State\":     \"CA\",\n	 \"Zip\":       \"94085\",\n	 \"Country\":   \"US\"\n	 }\n	 ]";

	/* Process each json textblock by parsing, then rebuilding: */
	doit(text1,json);
	doit(text2,json);
	doit(text3,json);
	doit(text4,json);
	doit(text5,json);

	/* Parse standard testfiles: */
/*	dofile("../../tests/test1"); */
/*	dofile("../../tests/test2"); */
/*	dofile("../../tests/test3"); */
/*	dofile("../../tests/test4"); */
/*	dofile("../../tests/test5"); */

	/* Now some samplecode for building objects concisely: */
	create_objects();

	return 0;
}
