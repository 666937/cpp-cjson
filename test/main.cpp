#include <iostream>
#include<string>
#include<memory>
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

struct record
{
	std::string precision;
	double lat, lon;
	std::string address, city, state, zip, country;
};


void create_objects()
{
	std::unique_ptr<m_JSON> root, fmt, img, thm, fld;
	std::string out;
	int i;

	const std::string strings[7] = { "Sunday","Monday","Tuesday","Wednesday","Thursday","Friday","Saturday" };
	int numbers[3][3] = { {0,-1,0},{1,0,0},{0,0,1} };
	int ids[4] = { 116,943,234,38793 };

	record fields[2] = {
		{"zip",37.7668,-1.223959e+2,"","SAN FRANCISCO","CA","94107","US"},
		{"zip",37.371991,-1.22026e+2,"","SUNNYVALE","CA","94085","US"}
	};


	//===== 1.Video 对象 =====
	// ===== 1. Video 对象 =====
	root = std::make_unique<m_JSON>();
	root->set_object();
	add_string_to_object(root.get(), "name", "Jack (\"Bee\") Nimble");

	fmt = make_object();
	add_string_to_object(fmt.get(), "type", "rect");
	add_number_to_object(fmt.get(), "width", 1920);
	add_number_to_object(fmt.get(), "height", 1080);
	add_bool_to_object(fmt.get(), "interlace", false);
	add_number_to_object(fmt.get(), "frame rate", 24);
	root->add_item_to_object( "format", std::move(fmt));

	out.clear();
	print_value(*root, 0, 1, out);
	std::cout << out << "\n";
	root.reset();


	//=====2. days of week 字符串数组 =====
	root = std::make_unique<m_JSON>();
	root->set_array();
	for (i = 0; i < 7; i++)
	{
		add_string_to_aray(root.get(), strings[i]);
	}
	out.clear();
	std::cout << json_print_pretty(*root) << "\n";
	root.reset();


	//=====3. matrix二维数组 =====
	root = std::make_unique<m_JSON>();
	root->set_array();
	for (i = 0; i < 3; i++)
	{
		auto sub_arr = std::make_unique<m_JSON>();
		sub_arr->set_array();
		for (int k = 0; k < 3; k++)
		{
			add_number_to_array(sub_arr.get(), numbers[i][k]);
		}
		root->add_item_to_array( std::move(sub_arr));
	}
	out.clear();
	std::cout << json_print_pretty(*root) << "\n";
	root.reset();


	//=====4. gallery图片对象 =====
	root = std::make_unique<m_JSON>();
	root->set_object();

	img = std::make_unique<m_JSON>();
	img->set_object();

	add_number_to_object(img.get(), "Width", 800);
	add_number_to_object(img.get(), "Height",600);
	add_string_to_object(img.get(), "Title", "View from 15th Floor");

	// Thumbnail
	thm = std::make_unique<m_JSON>();
	thm->set_object();
	add_string_to_object(thm.get(), "Url", "http:/*www.example.com/image/481989943");
	add_number_to_object(thm.get(), "Height", 125);
	add_string_to_object(thm.get(), "Width", "100");
	root->add_item_to_object( "Thumbnail", std::move(thm));

	// IDs int数组
	auto id_arr = std::make_unique<m_JSON>();
	id_arr->set_array();
	for (int k = 0; k < 4; k++)
	{
		add_number_to_array(id_arr.get(),ids[k]);
	}
	root->add_item_to_object("IDs", std::move(id_arr));

	root->add_item_to_object( "Image", std::move(img));

	out.clear();
	std::cout << json_print_pretty(*root) << "\n";
	root.reset();


	//=====5. records记录数组 =====
	root = std::make_unique<m_JSON>();
	root->set_array();
	for (i = 0; i < 2; i++)
	{
		fld = std::make_unique<m_JSON>();
		fld->set_object();
		add_string_to_object(fld.get(), "precision", fields[i].precision);
		add_number_to_object(fld.get(), "Latitude", fields[i].lat);
		add_number_to_object(fld.get(), "Longitude", fields[i].lon);
		add_string_to_object(fld.get(), "Address", fields[i].address);
		add_string_to_object(fld.get(), "City", fields[i].city);
		add_string_to_object(fld.get(), "State", fields[i].state);
		add_string_to_object(fld.get(), "Zip", fields[i].zip);
		add_string_to_object(fld.get(), "Country", fields[i].country);
		root->add_item_to_array( std::move(fld));
	}

	out.clear();
	std::cout << json_print_pretty(*root) << "\n";
	root.reset();
}

int main(int argc, const char* argv[]) {
	m_JSON json;
	std::string text1 = "{\n\"name\": \"Jack (\\\"Bee\\\") Nimble\", \n\"format\": {\"type\":       \"rect\", \n\"width\":      1920, \n\"height\":     1080, \n\"interlace\":  false,\"frame rate\": 24\n}\n}";
	std::string text2 = "[\"Sunday\", \"Monday\", \"Tuesday\", \"Wednesday\", \"Thursday\", \"Friday\", \"Saturday\"]";
	std::string text3 = "[\n    [0, -1, 0],\n    [1, 0, 0],\n    [0, 0, 1]\n	]\n";
	std::string text4 = "{\n		\"Image\": {\n			\"Width\":  800,\n			\"Height\": 600,\n			\"Title\":  \"View from 15th Floor\",\n			\"Thumbnail\": {\n				\"Url\":    \"http:/*www.example.com/image/481989943\",\n				\"Height\": 125,\n				\"Width\":  \"100\"\n			},\n			\"IDs\": [116, 943, 234, 38793]\n		}\n	}";
	std::string text5 = "[\n	 {\n	 \"precision\": \"zip\",\n	 \"Latitude\":  37.7668,\n	 \"Longitude\": -122.3959,\n	 \"Address\":   \"\",\n	 \"City\":      \"SAN FRANCISCO\",\n	 \"State\":     \"CA\",\n	 \"Zip\":       \"94107\",\n	 \"Country\":   \"US\"\n	 },\n	 {\n	 \"precision\": \"zip\",\n	 \"Latitude\":  37.371991,\n	 \"Longitude\": -122.026020,\n	 \"Address\":   \"\",\n	 \"City\":      \"SUNNYVALE\",\n	 \"State\":     \"CA\",\n	 \"Zip\":       \"94085\",\n	 \"Country\":   \"US\"\n	 }\n	 ]";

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
