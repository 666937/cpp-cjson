#pragma once
#include<functional>
#include<string>
class SaxParser {
public:
	std::function<void()>on_object_start;
	std::function<void()>on_object_end;
	std::function<void()>on_array_start;
	std::function<void()>on_array_end;
	std::function<void()>on_null;
	std::function<void()>on_document_end;
	std::function<void(const std::string&)>on_string;
	std::function<void(const std::string&)>on_key;
	std::function<void(double)>on_number;
	std::function<void(bool)>on_bool;
};		