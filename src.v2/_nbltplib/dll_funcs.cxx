#include <cstring>
#include "api_frontend.hxx"
#include "api_backend.hxx"
#include "typedefs.h"
#include "util.hxx"

#if (defined(_WIN32) || defined(_WIN64))
	#include <windows.h>
	#define LIB_SUFFIX ".dll"
	#define OPEN_LIB(path) (LoadLibraryA((path).c_str()))
	#define LOAD_SYM(name) (GetProcAddress(lib::handle, (name).c_str()))
	#define CLOSE_LIB(ptr) (FreeLibrary((ptr)))
	#error
#else
	#include <dlfcn.h>
	#if defined(__APPLE__)
		#define LIB_SUFFIX ".dylib"
	#else
		#define LIB_SUFFIX ".so"
	#endif
	#define OPEN_LIB(path) (dlopen((path).c_str(), RTLD_NOW | RTLD_LOCAL))
	#define LOAD_SYM(name) (dlsym(lib::handle, (name).c_str())) 
	#define CLOSE_LIB(ptr) (dlclose((ptr)))
#endif

namespace lib {
	void        *handle;
	std::string  name;
}

void lib::load_lib (const std::string& _name) try {
	if (lib::handle != nullptr  && _name.size() != 0) {
		_raise<std::runtime_error>("backend \"{}\" is already in use!", lib::name);
	}
	
	std::string path = std::filesystem::path(
		py::cast<std::string>(py::module_::import_("_nbltplib").attr("__file__"))
	).parent_path()/(_name + LIB_SUFFIX);

	lib::handle = OPEN_LIB(path);
	if (lib::handle == nullptr) {
		_raise<std::runtime_error>("couldn't load \"{}\"", _name);
	} else {
		lib::name = _name;
	}

	char *descr = lib::load_var<char*>("descr");
	char *build = lib::load_var<char*>("build");
	char *api_v = lib::load_var<char*>("api_v");

	if (strcmp(api_v, API_V) != 0) {
		_raise("incompatable backaned API: {} != {}", api_v, API_V);
	}
	logger::info("using \"_{}\" backend: {}, {}, build: {}"
	, lib::name, descr, api_v, build
	);
} catch (const std::exception& e) {
	//lib::close_lib();
	throw e;
}

void lib::close_lib (void) noexcept {
	if (lib::handle) {
		logger::info ("close \"{}\" backend", lib::name);
		CLOSE_LIB(lib::handle);
	}
}

void *lib::load_sym (const std::string& key) {
	if (nullptr == lib::handle) {
		lib::load_lib("_nbdefault");
	}
	void * sym = LOAD_SYM(key);
	if (sym == nullptr) {
		_raise<std::runtime_error>("can't find symbol \"{}:{}\"", lib::name, key);
	}
	logger::debug("using symbol \"{}:{}\"", lib::name, key);
	return sym;
}
