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
#include "api_pstore.hxx"

#include "def_grid.hxx"
#include "def_pstore.hxx"

#include <vector>
#include <algorithm>
#include <memory>
#include <cstring>
#include <ranges>
#include <iostream>

EXPORT_PSTORE_ARGS

/******************************************************************************/
pstore_holder ::  pstore_holder \
(grid_a _grid, info_a _info, pcap_a _pcap, u8 _vsize) {
	
	cfg = std::make_unique<pstore_cfg>(_grid, _info, _pcap, _vsize);
	
	/* link vtable with backend */
	ctor       = lib::load_func<pstore_ctor_t>("pstore_ctor");
	dtor       = lib::load_func<pstore_dtor_t>("pstore_dtor");
	reset_fn   = lib::load_func<resetpp_fn_t>(std::format("resetpp{}_fn", cfg->nd));
	count_fn   = lib::load_func<countpp_fn_t>(std::format("countpp{}_fn", cfg->nd));
	inject_fn  = lib::load_func<injectpp_fn_t>(std::format("injectpp{}_fn", cfg->nd));
	extract_fn = lib::load_func<extractpp_fn_t>(std::format("extractpp{}_fn", cfg->nd));
	
	logger::info("create pstore at {:p}", (void*)this);
	check_errc(ctor(this, pstore_req {
		.vsize      = cfg->vsize,
		.ntags      = cfg->ntags,
		.pshift_req = req_t(cfg->pshift.data(), cfg->pshift.size()),
		.pparts_req = req_t((f32*)nullptr,      cfg->pshift[cfg->capacity.size()] * cfg->vsize),
		.pindex_req = req_t((u32*)nullptr,      cfg->nsize * (1 + cfg->md)),
		.pflags_req = req_t((u32*)nullptr,      cfg->pshift[cfg->capacity.size()]),
		.consts_req = req_t(cfg->consts.data(), cfg->consts.size()),
		.pcount_req = req_t((u64*)nullptr,      cfg->ptlist.size() + 2),
	}));
	reset_fn((pstore_h*)this, cfg->gridp);
};

/******************************************************************************/
pstore_holder :: ~pstore_holder (void) noexcept {
	if (dtor) {
		dtor(this);
	}
	logger::info("delete pstore at {:p}", (void*)this);
};

/******************************************************************************/
template<typename tp>
py::ndarray<f32,py::numpy> make_ndarray(std::initializer_list<size_t> shape) {
	size_t n{1};
	for (auto& dim: shape) {
		n *= dim;
	}
	tp *data = (tp*)malloc(sizeof(tp)*n);
	return py::ndarray<tp, py::numpy> (data, shape, py::capsule(data, free));
}

/******************************************************************************/
void def_pstore (py::module_ &m) {
	
	py::class_<pstore_holder> (m, "pstore")
	
	.def(py::init<grid_a, info_a, pcap_a, u8>()
	, "grid"_a, "ptinfo"_a, "capacity"_a, "vsize"_a=0
	, py::keep_alive<1,2>() /* implicit *this keeps grid alive */
	)

	.def_prop_ro("capacity", [] (const pstore_holder& self) {
		return self.cfg->capacity;
	})
	
	.def_prop_ro("ptlist", [] (const pstore_holder& self) {
		return self.cfg->ptlist;
	})

	.def("reset", [] (pstore_holder& self) {
		self.reset_fn(&self, self.cfg->gridp);
	})

	.def("__len__", [] (const pstore_holder& self) {
		self.count_fn(&self, self.cfg->gridp);
		return (&self)->ppcount[0][0];
	})

	.def("inject", [] (pstore_holder& self, py::str key, inject_a input) {
		if (input.ndim() != 2 or input.shape(1) != 3+self.cfg->nd) {
			_raise("invalid input.shape");
		}
		for (u32 j{0}; j<self.cfg->ptlist.size(); ++j) {
			if (key.equal(self.cfg->ptlist[j])) {
				check_errc(self.inject_fn(
					&self,self.cfg->gridp,
					j,
					{input.data(), input.shape(0)}
				));
				return;
			}
		}
		_raise("\"{}\" isn't in ptlist", key);
	}, "key"_a, "data"_a)
	
	.def("extract", [] (const pstore_holder& self) -> extract_rv {
		self.count_fn((pstore_h*)&self, self.cfg->gridp);
		
		u64 npp = ((pstore_h*)&self)->ppcount[0][0];
		
		py::ndarray<f32, py::numpy> pdata{make_ndarray<f32>({npp, self.cfg->nd+3})};
		
		self.extract_fn(&self, self.cfg->gridp, pdata.data());
		
		std::vector<u64> pindex(self.ppcount[0],self.ppcount[0]+self.cfg->ntags+1);
		
		return extract_rv{std::move(pindex), std::move(pdata)};
	})
	
	/* end pstore */;
}


