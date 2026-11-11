#include <nanobind/nanobind.h>
#include <nanobind/ndarray.h>
#include <nanobind/stl/optional.h>
#include <nanobind/stl/vector.h>
namespace py = nanobind;

#include "typedefs.h"
#include "util.hxx"
#include "api_frontend.hxx"
#include "api_grid.hxx"
#include "def_grid.hxx"


#include <vector>
#include <algorithm>
#include <memory>
#include <cstring>

EXPORT_GRID_ARGS

/******************************************************************************/
grid_holder ::  grid_holder /* ctor */
(u8 _nd, step_a _step, axes_a _axes, flags_a _flags, mask_a _mask) {
	
	cfg = std::make_unique<grid_cfg>(_nd, _step, _axes, _flags, _mask);
	
	/* link with backend */
	ctor = lib::load_func<grid_ctor_t>("grid_ctor");
	dtor = lib::load_func<grid_dtor_t>("grid_dtor");
	
	logger::info("create grid at {:p}", (void*)this);
	check_errc(ctor(this, {
		.flags        = (u32)cfg->flags,
		.nsize        = (u32)cfg->nodes.size(),
		.stepinfo_req = req_t(cfg->stepinfo.data(), cfg->stepinfo.size()),
		.axesinfo_req = req_t(cfg->axesinfo.data(), cfg->axesinfo.size()),
		.nodeinfo_req = req_t(cfg->nodeinfo.data(), cfg->nodeinfo.size()),
		.locator_req  = req_t(cfg->locator.data(),  cfg->locator.size()),
		.mainfo_req   = req_t(cfg->mainfo.data(),   cfg->mainfo.size()),
		.madata_req   = req_t(cfg->madata.data(),   cfg->madata.size()),
	}));
}
/******************************************************************************/
grid_holder :: ~grid_holder (void) noexcept {
	if (dtor) {
		dtor(this);
	}
	logger::info("delete grid at {:p}", (void*)this);
}

/******************************************************************************/
void def_grid (py::module_ &m) {
	
	py::class_<grid_holder> (m, "grid")
	
	.def(py::init<u8, step_a, axes_a, flags_a, mask_a>()
	, "nd"_a, "step"_a, "axes"_a, "flags"_a="", "mask"_a=py::none())

	.def_prop_ro("nd", [] (const grid_holder& self) {
		return self.cfg->shape.size();
	})
	
	.def_prop_ro("nodes", [] (const grid_holder& self) {
		return self.cfg->nodes;
	})

	.def("__len__", [] (const grid_holder& self) {
		return self.cfg->nodes.size();
	})
	
	.def_prop_ro("shape", [] (const grid_holder& self) {
		return self.cfg->shape;
	})
	
	.def_prop_ro("units", [] (const grid_holder& self) {
		return self.cfg->units;
	})
	
	.def_prop_ro("step",  [] (const grid_holder& self) {
		return self.cfg->dstep;
	})
	
	.def_prop_ro("axes",  [] (const grid_holder& self) {
		return self.cfg->axes;
	})

	.def_prop_ro("locator",  [] (const grid_holder& self) {
		return self.cfg->locator;
	})
	
	.def_prop_ro("mask"
	, [] (const grid_holder& self) -> std::optional<py::ndarray<u8>> {
		if (self.cfg->mask.size()) {
			return self.cfg->mask;
		} else {
			return std::nullopt;
		}
	})
	
	/* end grid_holder */ ;
	
}
