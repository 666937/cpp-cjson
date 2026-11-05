#pragma once
#include"myminjson.h"
#include<variant>
//schema测试头文件
namespace myjson {//专属命名空间
std::string type_name(const JSON& v);
struct ValidationError{
    std::string path;   
    std::string msg;    
};//错误的路径和错误类型
std::vector<ValidationError> validate(const JSON& data, const JSON& schema);//
void validate_p(const JSON& data,const JSON& schema,std::string& path,std::vector<ValidationError>& err);
}
