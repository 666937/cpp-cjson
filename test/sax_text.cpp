#include"sax.h"
#include"myminjson.h"
#include<charconv>
class MySax :public SaxHandler {
public:std::string sig;
	  void on_object_start()override { sig += "obj {"; }
	  void on_key(const std::string& k)override { sig += "key:" + k + " "; }
	  void on_string(const std::string& s)override { sig += "str:" + s + " "; }
	  void on_array_start()override { sig += "arr[ "; }
	  void on_object_end()override { sig += "}obj"; }
	  void on_array_end()override { sig += "]arr"; }
	  void on_bool(bool b)override { sig += b ? "true " : "false "; }
	  void on_number(double d)override { char b[32]; auto r = std::to_chars(b, b + 32, d); sig.append("num:", 4).append(b, r.ptr - b).append(" ", 1); }
	  void on_integer(std::int64_t i)override { char b[32]; auto r = std::to_chars(b, b + 32, i); sig.append("num:", 4).append(b, r.ptr - b).append(" ", 1); }
	  void on_null()override { sig+="null "; }
	  void on_document_end()override { sig += "</doc>"; }

};
template<class H>
class My_H :public SaxHandler {
	H& h;
public:
	My_H(H& obj) :h(obj) {}
	void on_object_start()override { h.on_object_start(); }
	void on_object_end()override { h.on_object_end(); }
	void on_array_start()override { h.on_array_start(); }
	void on_array_end()override { h.on_array_end(); }
	void on_key(const std::string& k)override{ h.on_key(k); }
	void on_string(const std::string& s)override { h.on_string(s); }
	void on_bool(bool b)override { h.on_bool(b); }
	void on_number(double d)override { h.on_number(d); }
	void on_integer(std::int64_t i)override { h.on_integer(i); }
	void on_null()override { h.on_null(); }
	void on_document_end()override { h.on_document_end(); }

};
static std::string run_sax(const std::string& text, std::size_t&err)
{
	MySax cp;
	My_H sp(cp);
	std::size_t end = JSON::parse_sax(text, sp, err);
	if (end == std::string_view::npos)cp.sig += "(err)";
	return cp.sig;
}
int main()
{
	struct Case { const std::string in; const char*expect; };
	Case cases[] = {
		{"{}","obj {}obj</doc>"},
		{"[]","arr[ ]arr</doc>"},
		{ "{\"name\":\"tom\",\"tags\":[\"a\",\"b\"]}",
											 "obj {key:name str:tom key:tags arr[ str:a str:b ]arr}obj</doc>" },
		{ "{\"a\":1,\"b\":[1,2],\"c\":{\"d\":null}}",
											 "obj {key:a num:1 key:b arr[ num:1 num:2 ]arrkey:c obj {key:d null }obj}obj</doc>" },
		{ "[1,\"x\",true,null]",             "arr[ num:1 str:x true null ]arr</doc>" },
		{ "{\"a\":1,}",                      "obj {key:a num:1 (err)" },
		{ "[1,2] trailing",                  "arr[ num:1 num:2 ]arr(err)" },
		{ "",                                "(err)" },
		{ "9007199254740993", "num:9007199254740993 </doc>" },
	};
	const int total = (int)(sizeof(cases) / sizeof(cases[0]));
	int pass = 0;
	for (auto& c : cases)
	{
		std::size_t err = 0;
		auto got = run_sax(c.in,err);
		bool ok = (got == c.expect);
		std::cout << c.in << ' ' << (ok ? "Pass" : "Fail")  << '\n';
		if (!ok)
		{
			std::cout << "  got:     " << got << "\n";
			std::cout << "  expect:  " << c.expect << "\n";
		}
		if (ok)pass++;
	}
	std::cout << pass <<"/"<<total << '\n';
	return pass==total ? 0 : 1;
}