#include"validate.h"
#include<fstream>
#include<iostream>
#include<filesystem>
#include<string>
namespace fs = std::filesystem;
static bool read_file(const std::string& path,std::string&out)
{
	std::ifstream in(path, std::ios::binary);
	if (!in)return false;
	out.assign((std::istreambuf_iterator<char>(in)),
		std::istreambuf_iterator<char>());
	return true;
}
int main(int argc,char*argv[])
{
	if (argc < 3)
	{
		std::cerr << "输入命令行错误 " << std::endl;
		return 1;
	}
	if (std::string(argv[1]) == "--validate")
	{
		if (argc < 4)return 1;
		fs::path p1{ argv[2] };
		fs::path p2{ argv[3] };
		std::string text1,text2;
		if (!read_file(p1.string(), text1) || !(read_file(p2.string(), text2)))
		{
			std::cerr<<"无法打开文件夹:" << '\n';
			return 2;
		}
		auto r1 = parse(text1);
		auto r2 = parse(text2);
		if (!r1.ok) { std::cerr << "schema parse failed at " << r1.error_pos << '\n'; return 3; }
		if (!r2.ok) { std::cerr << "data parse failed at " << r2.error_pos << '\n'; return 3; }
		//auto errs = myjson::validate(*r2.root, *r1.root);
		std::string root_path = "$";
		std::vector<myjson::ValidationError>errs;
		myjson::validate_p(*r2.root, *r1.root, root_path, errs);
		if (errs.empty()){ std::cout << "valid" << '\n';return 0;}
		for (const auto& e : errs)
		{
			std::cerr << e.path << ": " << e.msg << '\n';

		}
		return 3;
	}
//jsoncli data.json --pretty  
	//判断文件名和后缀
	fs::path p1{ argv[1]};
	std::string input3 = argv[2];
	std::string text; 
	if (!read_file(p1.string(), text))
	{
		std::cerr << "无法打开文件: " << p1.string() << '\n';
		return 2;
	}
	auto r1 = parse(text);
	if (!(r1.ok))
	{
	std::cerr << "解析失败 " <<r1.error_pos<<'\n';
	return 3;
	}
	if (input3 == "--pretty")
		std::cout << to_string_pretty(*r1.root) << '\n';
	
	else if (input3 == "--minify")
		std::cout << to_string(*r1.root) << '\n';
	else
	{
		std::cerr << " jsoncli <文件> --pretty|--minify " << '\n';
		return 1;
	}
	return 0;
}