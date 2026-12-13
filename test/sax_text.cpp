#include"sax.h"
#include"myminjson.h"
#include<charconv>
static std::string run_sax(const std::string& text, std::size_t&err)
{
	std::string sig;
	SaxParser sp;
	sp.on_object_start = [&] {sig += "obj {"; };
	sp.on_key = [&](const std::string& k) { sig += "key:" + k + " "; };
	sp.on_string = [&](const std::string& s) { sig += "str:" + s + " "; };
	sp.on_array_start = [&] { sig += "arr[ "; };
	sp.on_array_end = [&] {sig += "]arr"; };
	sp.on_object_end = [&] {sig += "}obj"; };
	sp.on_bool = [&](bool b) { sig += b ? "true " : "false "; };
	sp.on_number = [&](double d) { char b[32]; auto r = std::to_chars(b, b + 32, d); sig.append("num:", 4).append(b, r.ptr - b).append(" ", 1); };
	sp.on_null = [&] {sig += "null "; };
	sp.on_document_end = [&] {sig += "</doc>"; };
	std::size_t end = JSON::parse_sax(text, sp, err);
	if (end == std::string_view::npos)sig += "(err)";
	return sig;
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