#include"myminjson.h"
JSON* create_null(JsonPool& pool) {
    JSON* obj = new (pool.allocate(sizeof(JSON))) JSON(JSON::Type::Null);
    obj->mark_from_pool();  // 加这行
    return obj;
}

inline JSON* create_bool(JsonPool& pool, bool value) {
    JSON* obj = new (pool.allocate(sizeof(JSON))) JSON(
        value ? JSON::Type::True : JSON::Type::False
    );
    obj->mark_from_pool();  // 加这行
    return obj;
}

JSON* create_number(JsonPool& pool, double num) {
    JSON* obj = new (pool.allocate(sizeof(JSON))) JSON(JSON::Type::Number, num);
    obj->mark_from_pool();  //  加这行
    return obj;
}

JSON* create_string(JsonPool& pool, std::string str) {
    JSON* obj = new (pool.allocate(sizeof(JSON))) JSON(JSON::Type::String, std::move(str));
    obj->mark_from_pool();  //  加这行
    return obj;
}

JSON* create_object(JsonPool& pool) {
    JSON* obj = new (pool.allocate(sizeof(JSON))) JSON(JSON::Type::Object);
    obj->mark_from_pool();  //  加这行
    return obj;
}

JSON* create_array(JsonPool& pool) {
    JSON* obj = new (pool.allocate(sizeof(JSON))) JSON(JSON::Type::Array);
    obj->mark_from_pool();  
    return obj;
}