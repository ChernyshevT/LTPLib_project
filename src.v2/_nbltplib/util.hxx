#pragma once
#include <nanobind/nanobind.h>

#include <algorithm>
#include <sstream>

#include <string>
#include <nanobind/stl/string.h>

#include <string_view>
#include <nanobind/stl/string_view.h>

#include <format>
#include <filesystem>
namespace py = nanobind;
using namespace py::literals;
using namespace std::string_literals;

/******************************************************************************/
template<typename... ts>
void _println (std::format_string<ts...> arg, ts&&... args) {
	namespace py = nanobind;
	py::print(std::format(arg, std::forward<ts>(args)...).c_str());
}

template<typename... ts>
void _print (std::format_string<ts...> arg, ts&&... args) {
	namespace py = nanobind;
	py::print(std::format(arg, std::forward<ts>(args)...).c_str(), py::str(""));
}

template<class ex_tp=std::invalid_argument, typename... ts>
void _raise(std::format_string<ts...> arg, ts&&... args) {
	namespace py = nanobind;
	throw ex_tp(std::format(arg, std::forward<ts>(args)...).c_str());
}

/******************************************************************************/
template<>
struct std::formatter<py::str> : std::formatter<std::string> {
	auto format(const py::str& h, std::format_context& ctx) const {
		return std::formatter<std::string>::format(py::cast<std::string>(h), ctx);
	}
};

/******************************************************************************/
namespace logger {
	namespace py = nanobind;
	extern py::handle logger_obj;
	
	template<typename... ts>
	void debug (std::format_string<ts...> arg, ts&&... args) {
		logger_obj.attr("debug")
		(std::format(arg, std::forward<ts>(args)...).c_str());
	}

	template<typename... ts>
	void info (std::format_string<ts...> arg, ts&&... args) {
		logger_obj.attr("info")
		(std::format(arg, std::forward<ts>(args)...).c_str());
	}
	
	template<typename... ts>
	void warning (std::format_string<ts...> arg, ts&&... args) {
		logger_obj.attr("warning")
		(std::format(arg, std::forward<ts>(args)...).c_str());
	}

	template<typename... ts>
	void error (std::format_string<ts...> arg, ts&&... args) {
		logger_obj.attr("error")
		(std::format(arg, std::forward<ts>(args)...).c_str());
	}

	template<typename... ts>
	void critical (std::format_string<ts...> arg, ts&&... args) {
		logger_obj.attr("critical")
		(std::format(arg, std::forward<ts>(args)...).c_str());
	}
}

/*******************************************************************************
 * Fowler–Noll–Vo hash functions, see ref.
 * [Eastlake, Donald; Hansen, Tony; Fowler, Glenn; Vo, Kiem-Phong; Noll, Landon
 * 29 May 2019. tools.ietf.org. The FNV Non-Cryptographic Hash Algorithm],
 * see also [https://github.com/sindresorhus/fnv1a]
 ******************************************************************************/
inline constexpr size_t _hash (const char *str, size_t n=0) {
	// FNV-1a
	size_t hash{0xcbf29ce484222325}, prime{0x00000100000001b3};
	for (size_t i{0}; (i < n) or (n == 0 and str[i]!='\0'); ++i) {
		hash = hash ^ str[i];
		hash = hash * prime;
	}
	return hash;
}

inline constexpr size_t operator ""_hash (const char *str, size_t n) {
	return _hash (str, n);
}

inline size_t _hash (std::string_view strv) {
	return _hash (strv.data(), strv.size());
}

inline size_t _hash (py::handle strh) {
	namespace py = nanobind;
	if (!py::isinstance<py::str>(strh)) {
		_raise("handle is not a string");
	}
	return _hash (py::cast<std::string_view>(strh));
}

/******************************************************************************/
inline std::string& ltrim(std::string &s) {
	
	s.erase(s.begin(), std::find_if_not(s.begin(), s.end(), [] (unsigned char c) {
		return std::iscntrl(c) or std::isblank(c);
	}));
	
	return s;
}

inline std::string& rtrim(std::string &s) {
	
	s.erase(std::find_if_not(s.rbegin(), s.rend(), [] (unsigned char c) {
		return std::iscntrl(c) or std::isblank(c);
	}).base(), s.end());
	
	return s;
}

inline std::string& trim(std::string &s) {
	ltrim(s);
	rtrim(s);
	return s;
}

/**********************************************************************/
inline std::string operator * (int n, const std::string& s) {
	std::string tmp; tmp.reserve(n*s.size());
	for(int i=0; i<n; ++i) {
		tmp += s;
	}
	return tmp;
}

inline std::string operator * (const std::string& s, int n) {
	return n*s;
}
/******************************************************************************/
template <typename T>
constexpr auto __type_name() noexcept {
  std::string_view name = "Error: unsupported compiler", prefix, suffix;
#ifdef __clang__
  name = __PRETTY_FUNCTION__;
  prefix = "auto _type_name() [T = ";
  suffix = "]";
#elif defined(__GNUC__)
  name = __PRETTY_FUNCTION__;
  prefix = "constexpr auto _type_name() [with T = ";
  suffix = "]";
#elif defined(_MSC_VER)
  name = __FUNCSIG__;
  prefix = "auto __cdecl _type_name<";
  suffix = ">(void) noexcept";
#endif
  name.remove_prefix(prefix.size());
  name.remove_suffix(suffix.size());
  return name;
}
#define TYPESTR(X) (__type_name<decltype(X)>())

/******************************************************************************/
template<typename... ts>
std::tuple<ts...> parse_vals (std::istringstream& istr) {
	std::tuple<ts...>  vals;

	auto done = std::apply ([&] (auto&&... val) {
		return ((istr >> val) and ...);
	}, vals);

	if (not done) throw std::invalid_argument
	(std::format("failed to parse \"{}\" -> {}", istr.str(), TYPESTR(vals)));
	
	return vals;
}

template<typename... ts>
std::tuple<ts...> parse_vals (const std::string& line) {
	std::istringstream istr (line);
	return parse_vals<ts...> (istr);
}

/*

template<typename t, size_t n, typename = std::enable_if_t<not std::is_same<t,char>(), void>>
decltype(auto) operator <<
(std::ostream & lhs, const t (&rhs)[n]){
	for(auto [i,val] : enumerate(rhs,1)){
		lhs << (i==1?"[":"") << val << (i==n? "]":", ");
	} return lhs;
}
template<typename... ts>
decltype(auto) operator <<
(std::ostream & lhs, const std::tuple<ts...>& rhs) {
	auto func = [&lhs](auto&&... arg) {
		size_t n=sizeof...(arg), i=1;
		((lhs << (i==1? "(":"") << arg << (i==n? ")":", "), ++i), ...);
	}; std::apply(func, rhs);
	return lhs;
}

template<typename t>
decltype(auto) operator <<
(std::ostream & lhs, const std::vector<t>& rhs){
	for(auto [i,x] : enumerate(rhs,size_t(1))){
		lhs << (i==1?"[":"") << x << (i==rhs.size()? "]":", ");
	} return lhs;
}

template<typename t, size_t n>
decltype(auto) operator <<
(std::ostream & lhs, const std::array<t,n>& rhs) {
	for(auto [i,x] : enumerate(rhs,size_t(1))){
		lhs << (i==1?"[":"") << x << (i==n? "]":", ");
	} return lhs;
}

template<class x, typename y>
decltype(auto) operator <<
(std::ostream & lhs, const std::map<x,y>& rhs) {
	for(auto [i,rh] : enumerate(rhs,size_t(1))) {
		auto& [k,v] = rh;
		lhs << (i==1?"{":"") << k<<":"<<v << (i==rhs.size()?"}":", ");
	} return lhs;
}
template<typename t, size_t n, typename = std::enable_if_t<not std::is_same<t,char>(), void>>
decltype(auto) operator <<
(std::ostream & lhs, const t (&rhs)[n]){
	for(auto [i,val] : enumerate(rhs,1)){
		lhs << (i==1?"[":"") << val << (i==n? "]":", ");
	} return lhs;
}
template<typename... ts>
decltype(auto) operator <<
(std::ostream & lhs, const std::tuple<ts...>& rhs) {
	auto func = [&lhs](auto&&... arg) {
		size_t n=sizeof...(arg), i=1;
		((lhs << (i==1? "(":"") << arg << (i==n? ")":", "), ++i), ...);
	}; std::apply(func, rhs);
	return lhs;
}

template<typename t>
decltype(auto) operator <<
(std::ostream & lhs, const std::vector<t>& rhs){
	for(auto [i,x] : enumerate(rhs,size_t(1))){
		lhs << (i==1?"[":"") << x << (i==rhs.size()? "]":", ");
	} return lhs;
}

template<typename t, size_t n>
decltype(auto) operator <<
(std::ostream & lhs, const std::array<t,n>& rhs) {
	for(auto [i,x] : enumerate(rhs,size_t(1))){
		lhs << (i==1?"[":"") << x << (i==n? "]":", ");
	} return lhs;
}

template<class x, typename y>
decltype(auto) operator <<
(std::ostream & lhs, const std::map<x,y>& rhs) {
	for(auto [i,rh] : enumerate(rhs,size_t(1))) {
		auto& [k,v] = rh;
		lhs << (i==1?"{":"") << k<<":"<<v << (i==rhs.size()?"}":", ");
	} return lhs;
}
*/
