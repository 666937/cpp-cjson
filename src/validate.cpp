#include"validate.h"
namespace myjson {//类型获取并转换成字符串格式
    std::string type_name(const JSON& v)
    {
        switch (v.get_type()) {
        case JSON::Type::Int:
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
    //数字转字符串
    void help(const JSON& item, std::string &out)
    {
        auto type = item.get_type();
        if (type == JSON::Type::Number)
        {
            const double min_val = item.get_valuedouble();
            char buf[32];   
            const auto res = std::to_chars(buf, buf + sizeof(buf), min_val);
            if (res.ec != std::errc{})
            {// 只可能是 buffer 太小；nan/inf 在解析阶段就被 from_chars 拒了
                out.append("null");
                return;
            }
            out.append(buf, static_cast<std::size_t>(res.ptr - buf));
        }
        else
        {
            const int64_t data_val = item.get_valueint();
            char buf[32];
            const auto res = std::to_chars(buf, buf + sizeof(buf), data_val);
            if (res.ec != std::errc{})
            {
                out.append("null");
                return;
            }
            out.append(buf, static_cast<std::size_t>(res.ptr - buf));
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
        // 从 schema 里取各个关键字对应的「规则」，取不到就是 nullptr（表示没有这条规则）
        const JSON* t1 = get_object_item(&schema, "type");          // type：数据的类型要求
        const JSON* t2 = get_object_item(&schema, "properties");    // properties：对象各字段的子规则
        const JSON* min_mode = get_object_item(&schema, "minimum"); // minimum：数字最小值下限
        const JSON* item_mode = get_object_item(&schema, "items");  // items：数组元素的子规则
        const JSON* maxlength_mode = get_object_item(&schema, "maxLength"); // maxLength：字符串最大长度
        const JSON* req = get_object_item(&schema, "required");     // required：必须存在的键列表（数组）
        if (t1)//只做检查
        {
            if (t1->get_type() != JSON::Type::String)
            {
                err.push_back({ path, "invalid schema: type must be string" });
                return;
            }
            const std::string& expected = t1->string_value();//获取预期type名称
            std::string actual = type_name(data);//实际type名称
            if (expected != "object" && expected != "array" && expected != "string"
                && expected != "number" && expected != "boolean" && expected != "null")
            {
                err.push_back({ path, "invalid schema: unknown type" });
                return;
            }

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
                        continue;
                    }
                    std::string newpath = path + "." + key;
                    validate_p(*datachild, *schemachild, newpath, err);//都通过继续递归
                }
            }
        }
        if (req)
        {
            if (req->get_type() != JSON::Type::Array)
            {
                err.push_back({ path,"required must be array" });
            }
            else
            {
                const auto& req_children = req->getchildren();
                for (const auto& req_child : req_children)
                {
                    std::string str = req_child->string_value();
                    if (get_object_item(&data, str) == nullptr) {
                        err.push_back({ path, "missing required property: " + str });
                    }
                }
                    
            }
        }
        if (min_mode)//最小值期限minimum的判断
        {
            if (min_mode->get_type() != JSON::Type::Number && min_mode->get_type() != JSON::Type::Int)
            {
                err.push_back({ path, "minimum must be number" });
            }
            else
            {
                if (min_mode->get_type() == JSON::Type::Number&& data.get_type() == JSON::Type::Number)
                {
                    double min_val = 0.0, data_val = 0.0;
                    min_val = min_mode->get_valuedouble();
                    data_val = data.get_valuedouble();
                    std::string c1, c2;
                    help(*min_mode, c1);
                    help(data, c2);
                    if (data_val < min_val)
                    {
                        err.push_back({ path, c2 + " is less than minimum " + c1 });
                    }
                }
                else  if (min_mode->get_type() == JSON::Type::Int&& data.get_type() == JSON::Type::Int)
                {
                    int64_t min_val = 0, data_val = 0;
                    min_val = min_mode->get_valueint();
                    data_val = data.get_valueint();
                    std::string c1, c2;
                   help(*min_mode, c1);
                   help(data, c2);
                    if (data_val < min_val)
                    {
                        err.push_back({ path, c2 + " is less than minimum " + c1 });
                    }
                }
                else  if (min_mode->get_type() == JSON::Type::Int && data.get_type() == JSON::Type::Number)
                {
                    int64_t min_val = 0,tmp=0;
                    double data_val = 0.0,data_val_tmp=0.0;
                    min_val = min_mode->get_valueint();
                    data_val = data.get_valuedouble();
                    std::string c1, c2;
                    help(*min_mode, c1);
                    help(data, c2);
                    tmp = static_cast<int64_t>(data_val);
                    data_val_tmp = data_val - tmp;
                   if (min_val> tmp)
                   {
                      err.push_back({ path, c2 + " is less than minimum " + c1 });
                   }
                   else if (tmp == min_val && data_val_tmp <0.0)
                   {
                       err.push_back({ path, c2 + " is less than minimum " + c1 });
                   }

                }
                else  if (min_mode->get_type() == JSON::Type::Number && data.get_type() == JSON::Type::Int)
                {
                    int64_t data_val = 0,tmp=0;
                    double min_val = 0.0,min_val_tmp=0.0;
                    data_val = data.get_valueint();
                    min_val = min_mode->get_valuedouble();
                    std::string c1, c2;
                    help(*min_mode, c1);
                    help(data, c2);
                    tmp = static_cast<int64_t>(min_val);
                    min_val_tmp = min_val - tmp;
                    if (tmp >data_val)
                    {
                        err.push_back({ path, c2 + " is less than minimum " + c1 });
                    }
                    else if (tmp == data_val && min_val_tmp >0.0)
                    {
                        err.push_back({ path, c2 + " is less than minimum " + c1 });
                    }
                    
                }
            }
        }
        if (item_mode)
        {
            if (item_mode->get_type() != JSON::Type::Object)
            {
                err.push_back({ path, "invalid schema: type must be object" });
                return;
            }
            if (data.get_type() == JSON::Type::Array)
            {
                std::size_t item_array_size = data.getchildren().size();
                for (std::size_t i = 0; i < item_array_size; i++)
                {
                    
                    std::string v = std::to_string(i);
                    std::string newpath = path + "[" + v + "]";
                    validate_p(*data.getchildren()[i], *item_mode, newpath, err);
                }
            }
        }
        if (maxlength_mode)
        {
            if (maxlength_mode->get_type() != JSON::Type::Int)
            {
                err.push_back({ path, "maxLength must be number" });
            }
            else if (data.get_type() == JSON::Type::String)
            {
                int count = 0;
                for (char ch :data.string_value())
                {
                    unsigned char sh = static_cast<unsigned char>(ch);
                    if (sh >= 128 && sh <= 191)
                    {
                        continue;
                    }
                    else
                        count++;
                }
                if (count > static_cast<std::size_t>(maxlength_mode->get_valueint()))
                {
                    err.push_back({ path, "string too long" });
                }
                
            }
        }
    }
}


