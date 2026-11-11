#ifndef _DEF_VCACHE_H
#define _DEF_VCACHE_H

#include <nanobind/nanobind.h>
#include <nanobind/ndarray.h>
#include <nanobind/stl/optional.h>
#include <nanobind/stl/vector.h>
#include <nanobind/stl/variant.h>
#include <nanobind/stl/tuple.h>
namespace py = nanobind;

#include "typedefs.h"
#include "util.hxx"

#include "api_frontend.hxx"
#include "api_grid.hxx"
#include "api_vcache.hxx"

#include "def_grid.hxx"

using grid_a  = const grid_holder &;
using dtype_a = py::str;

struct vcache_cfg {
	
	vcache_cfg (grid_a, dtype_a, u32, u32);
	
	const grid_holder *gridp;
	
	u32                nd;
	py::dlpack::dtype  dtype;
	u32                tptag;
	std::string        tpkey;
	
	u32                vsize;
	u32                guard;
	std::vector<u64>   vshift;
	std::vector<u64>   shape;
};

class vcache_holder : public vcache_h {

public: /* iface */
	std::unique_ptr<vcache_cfg> cfg;
	 vcache_holder (grid_a, dtype_a, u32, u32);
	~vcache_holder (void) noexcept;
	
private:
	vcache_ctor_t *ctor;
	vcache_dtor_t *dtor;

public:
	remap_fn_t    *remap_fn;
	
	py::ndarray<py::numpy>    buffer;
	
	
};

#endif /* _DEF_VCACHE_H */
