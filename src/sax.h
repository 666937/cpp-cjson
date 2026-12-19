#pragma once
#include<string>
class SaxHandler {
public:
	virtual ~SaxHandler() = default;
	virtual void on_object_start()=0;
	virtual void on_object_end() = 0;
	virtual void on_array_start() = 0;
	virtual void on_array_end() = 0;
	virtual void on_null() = 0;
	virtual void on_document_end()=0;
	virtual void on_string(const std::string&)=0;
	virtual void on_key(const std::string&)=0;
	virtual void on_number(double)=0;
	virtual void on_bool(bool)=0;
};		