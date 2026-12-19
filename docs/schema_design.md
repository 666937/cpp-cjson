# Schema 验证器设计（P3）

## 1. 支持的关键词（第一版，砍到最小）

支持：
  type       — "object" / "array" / "string" / "number" / "boolean" / "null"
  required   — 数组，列对象必有的键
  minimum    — 数字下限（number / int，含跨类型比较）
  properties — 对象各键的子规则（递归）
  items      — 数组元素的子规则（递归）
maxLength  — 字符串最大长度（按 Unicode 字符数，中文算 1）

明确不做（防止加戏，做到 P3 结束都不加）：
  pattern / oneOf / anyOf / $ref / format / enum

## 2. 错误信息格式

$.age: expected number, got string
$.user.name: required property missing
$.scores[2]: 15.5 is less than minimum 0
$.tags[1]: expected string, got object
$.name: string too long

格式规则：$<路径>: <描述>
  对象键用 .键名（$.user.name）
  数组下标用 [n]（$.scores[2]）

## 3. 行为规则

- 收集全部错误，不遇错即停
- 退出码：
    0 = 数据合规
    4 = 数据违规
    3 = schema 或数据文件本身是坏 JSON（复用现有退出码）
    1 = 用法错误（如 --validate 后面没跟 schema 路径）
- schema 缺 "type" 键 → 对任何类型放行（第一版宽容策略）
- schema 的 type 值拼错（如 "strng"）→ 算 schema 自身非法，报
  "schema error: unknown type"，rc=4（简单处理，不细分新退出码）
- 数据缺键且键不在 required 里 → 放行
- minimum 只对 number / int 生效；对 string 写 minimum → 忽略，不报错
  （宽容策略，写进文档就不会写代码时纠结）

## 4. 验收标准

- run_cli_test.py 新增用例：合规 rc=0 / 违规 rc=4 / 坏 schema rc=3 /
  --validate 缺参数 rc=1，全绿
- 坏 schema（截断的 JSON）喂进去不崩溃
- 错误信息含路径，格式与第 2 节一致
