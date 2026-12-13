#include"validate.h"
namespace myjson {//类型获取并转换成字符串格式
    std::string type_name(const JSON& v)
    {
        switch (v.get_type()) {
        case JSON::Type::Number: return "number";
        case JSON::Type::String: return "string";
        case JSON::Type::True:
        case JSON::Type::False:return "boolean";
        case JSON::Type::Null:  return "null";
        case JSON::Type::Array:  return "array";
        case JSON::Type::Object:  return "object";
        default: return "error";
        }
    }
    //data：“当前这一层要被检查的数据”
    // ——注意是“当前层”，递归进去后传的是子节点，不是整个数据
   //schema：“当前这一层的规则”
   // ——同样，递归时传子 schema
    // path 是 JSON 路径
    // ——描述“错误发生在数据树的哪个位置”的字符串
    std::vector<ValidationError>validate(const JSON& data, const JSON& schema)//检查类型错误并写入返回
    {
        std::vector<ValidationError>err;//错误内容
        if (schema.get_type() != JSON::Type::Object)
        {
            err.push_back({ "$", "invalid schema: schema must be an object" });
            return err;
        }
        const JSON* t = get_object_item(&schema, "type");//获取type里面的对应名称
        if (t == nullptr)
        {
            return err;
        }
        if (t->get_type() != JSON::Type::String) {//判断字符因为里面只有字符，数字和object目前
            err.push_back({ "$", "invalid schema: type must be string" });
            return err;
        }
        const std::string& expected = t->string_value();
        std::string actual = type_name(data);
        if (actual != expected) {
            err.push_back({ "$", "expected " + expected + ", got " + actual });
        }
        return err;
    }
    void validate_p(const JSON& data, const JSON& schema, std::string& path, std::vector<ValidationError>& err)//递归检查
    {
        const JSON* t1 = get_object_item(&schema, "type");//查找两个名称
        const JSON* t2 = get_object_item(&schema, "properties");
        if (t1)//只做检查
        {
            if (t1->get_type() != JSON::Type::String)
            {
                err.push_back({ path, "invalid schema: type must be string" });
                return;
            }
            const std::string& expected = t1->string_value();//获取预期type名称
            std::string actual = type_name(data);//实际type名称
            if (actual != expected) {
                err.push_back({ path, "expected " + expected + ", got " + actual });
                return;
            }
        }
        if (t2)//存在 properties 说明有子 schema，逐个递归检查
        {
            if (t2->get_type() != JSON::Type::Object)//必须是object类型
            {
                err.push_back({ path, "invalid schema: type must be object" });
                return;
            }
            const auto& props = t2->getchildren();//获取子schema节点
            if (data.get_type() == JSON::Type::Object)
            {
                for (const auto& schemachild : props)
                {
                    std::string key = schemachild->getkey();//获取子 schema 的属性名
                    if (schemachild->get_type() != JSON::Type::Object)   // 守卫：循环开头，管住所有路径
                    {
                        err.push_back({ path + "." + key, "invalid schema: property schema must be an object" });
                        continue;
                    }
                    const JSON* datachild = get_object_item(&data, key);//然后再次查数据
                      
                   if (datachild == nullptr)
                   {
                       const JSON* req = get_object_item(schemachild.get(), "required");
                       if (req && req->get_type() == JSON::Type::True)
                       {
                           err.push_back({ path + "." + key, "missing required property" });
                       }
                       continue;
                   }    
                    std::string newpath = path + "." + key;
                    validate_p(*datachild, *schemachild, newpath, err);//都通过继续递归
                }
            }
        }
    }
}


