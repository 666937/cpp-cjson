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
	root = std::make_unique<m_JSON>();
	root->set_object();//root用于控制输出｛

	// name 节点
	auto name_node = std::make_unique<m_JSON>();
	name_node->set_string("Jack (\"Bee\") Nimble");
	add_item_to_object(root.get(), "name", std::move(name_node));//不会把string转成object// 把name_node挂到root里面

	// format 对象
	fmt = std::make_unique<m_JSON>();
	fmt->set_object();

	{
		auto n = std::make_unique<m_JSON>();
		n->set_string("rect");
		add_item_to_object(fmt.get(), "type", std::move(n));
	}
	{
		auto n = std::make_unique<m_JSON>();
		n->set_number(1920);
		add_item_to_object(fmt.get(), "width", std::move(n));
	}
	{
		auto n = std::make_unique<m_JSON>();
		n->set_number(1080);
		add_item_to_object(fmt.get(), "height", std::move(n));
	}
	{
		auto n = std::make_unique<m_JSON>();
		n->set_bool(false);
		add_item_to_object(fmt.get(), "interlace", std::move(n));
	}
	{
		auto n = std::make_unique<m_JSON>();
		n->set_number(24);
		add_item_to_object(fmt.get(), "frame rate", std::move(n));
	}

	add_item_to_object(root.get(), "format", std::move(fmt));

	out.clear();
	print_value(*root, 0, 1, out);
	std::cout << out << "\n";
	root.reset();


	//=====2. days of week 字符串数组 =====
	root = std::make_unique<m_JSON>();
	root->set_array();
	for (i = 0; i < 7; i++)
	{
		auto n = std::make_unique<m_JSON>();
		n->set_string(strings[i]);
		add_item_to_array(root.get(), std::move(n));
	}
	out.clear();
	print_value(*root, 0, 1, out);
	std::cout << out << "\n";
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
			auto num_node = std::make_unique<m_JSON>();
			num_node->set_number(numbers[i][k]);
			add_item_to_array(sub_arr.get(), std::move(num_node));
		}
		add_item_to_array(root.get(), std::move(sub_arr));
	}
	out.clear();
	print_value(*root, 0, 1, out);
	std::cout << out << "\n";
	root.reset();


	//=====4. gallery图片对象 =====
	root = std::make_unique<m_JSON>();
	root->set_object();

	img = std::make_unique<m_JSON>();
	img->set_object();

	{
		auto n = std::make_unique<m_JSON>();
		n->set_number(800);
		add_item_to_object(img.get(), "Width", std::move(n));
	}
	{
		auto n = std::make_unique<m_JSON>();
		n->set_number(600);
		add_item_to_object(img.get(), "Height", std::move(n));
	}
	{
		auto n = std::make_unique<m_JSON>();
		n->set_string("View from 15th Floor");
		add_item_to_object(img.get(), "Title", std::move(n));
	}

	// Thumbnail
	thm = std::make_unique<m_JSON>();
	thm->set_object();
	{
		auto n = std::make_unique<m_JSON>();
		n->set_string("http:/*www.example.com/image/481989943");
		add_item_to_object(thm.get(), "Url", std::move(n));
	}
	{
		auto n = std::make_unique<m_JSON>();
		n->set_number(125);
		add_item_to_object(thm.get(), "Height", std::move(n));
	}
	{
		auto n = std::make_unique<m_JSON>();
		n->set_string("100");
		add_item_to_object(thm.get(), "Width", std::move(n));
	}
	add_item_to_object(img.get(), "Thumbnail", std::move(thm));

	// IDs int数组
	auto id_arr = std::make_unique<m_JSON>();
	id_arr->set_array();
	for (int k = 0; k < 4; k++)
	{
		auto n = std::make_unique<m_JSON>();
		n->set_number(ids[k]);
		add_item_to_array(id_arr.get(), std::move(n));
	}
	add_item_to_object(img.get(), "IDs", std::move(id_arr));

	add_item_to_object(root.get(), "Image", std::move(img));

	out.clear();
	print_value(*root, 0, 1, out);
	std::cout << out << "\n";
	root.reset();


	//=====5. records记录数组 =====
	root = std::make_unique<m_JSON>();
	root->set_array();
	for (i = 0; i < 2; i++)
	{
		fld = std::make_unique<m_JSON>();
		fld->set_object();

		{
			auto n = std::make_unique<m_JSON>();
			n->set_string(fields[i].precision);
			add_item_to_object(fld.get(), "precision", std::move(n));
		}
		{
			auto n = std::make_unique<m_JSON>();
			n->set_number(fields[i].lat);
			add_item_to_object(fld.get(), "Latitude", std::move(n));
		}
		{
			auto n = std::make_unique<m_JSON>();
			n->set_number(fields[i].lon);
			add_item_to_object(fld.get(), "Longitude", std::move(n));
		}
		{
			auto n = std::make_unique<m_JSON>();
			n->set_string(fields[i].address);
			add_item_to_object(fld.get(), "Address", std::move(n));
		}
		{
			auto n = std::make_unique<m_JSON>();
			n->set_string(fields[i].city);
			add_item_to_object(fld.get(), "City", std::move(n));
		}
		{
			auto n = std::make_unique<m_JSON>();
			n->set_string(fields[i].state);
			add_item_to_object(fld.get(), "State", std::move(n));
		}
		{
			auto n = std::make_unique<m_JSON>();
			n->set_string(fields[i].zip);
			add_item_to_object(fld.get(), "Zip", std::move(n));
		}
		{
			auto n = std::make_unique<m_JSON>();
			n->set_string(fields[i].country);
			add_item_to_object(fld.get(), "Country", std::move(n));
		}

		add_item_to_array(root.get(), std::move(fld));
	}

	out.clear();
	print_value(*root, 0, 1, out);
	std::cout << out << "\n";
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
