#ifndef _API_FRONTEND_H
#define _API_FRONTEND_H

#include "typedefs.h"
#include <nanobind/nanobind.h>
namespace py = nanobind;

// define base primitives
void def_csections (py::module_ &);
void def_grid (py::module_ &);
void def_pstore (py::module_ &);
void def_vcache (py::module_ &);

// define base functions:
void def_ppost_fn (py::module_ &);
void def_ppush_fn (py::module_ &);
void def_mcsim_fn (py::module_ &);

/* field-related stuff */
void def_poisson_eq (py::module_ &);

void  check_errc (u32 errc);

/* backend */
namespace lib {
	
	extern void        *handle;
	extern std::string  name;
	
	void  load_lib (const std::string&);
	void  close_lib (void) noexcept;
	void *load_sym (const std::string&);

	template<typename tp>
	tp *load_func (const std::string &name) {
		#if (defined(__GNUC__) && __GNUC__ >= 8)
			#pragma GCC diagnostic push
			#pragma GCC diagnostic ignored "-Wcast-function-type"
		#endif
		return  reinterpret_cast<tp*>(load_sym(name));
		#if (defined(__GNUC__) && __GNUC__ >= 8)
			#pragma GCC diagnostic pop
		#endif
	};

	template<typename tp>
	tp &load_var (const std::string &name) {
		return *reinterpret_cast<tp*>(load_sym(name));
	};
}

#endif /* _API_FRONTEND_H */
