#include "def_vcache.hxx"

/******************************************************************************/
vcache_holder ::  vcache_holder \
(grid_a _grid, dtype_a _dtype, u32 _vsize, u32 _guard) {
	
	cfg = std::make_unique<vcache_cfg>(_grid, _dtype, _vsize, _guard);
	
	/* link vtable with backend */
	ctor       = lib::load_func<vcache_ctor_t>("vcache_ctor");
	dtor       = lib::load_func<vcache_dtor_t>("vcache_dtor");
	remap_fn   = lib::load_func<remap_fn_t>(std::format("remap{}{}_fn", cfg->nd, cfg->tpkey));

	u64 element_size{0};
	switch (cfg->tptag) {
		case DTYPE_T::D_U16:
			element_size = sizeof(u16);
			break;
		case DTYPE_T::D_F32:
			element_size = sizeof(f32);
			break;
		case DTYPE_T::D_F64:
			element_size = sizeof(f64);
			break;
	}
	
	u64 vdata_size{cfg->vshift[cfg->vshift.size() - 1]};
	
	u64 vbuff_size{1};
	for (u32 i{0}; i <= cfg->nd; ++i) {
		vbuff_size *= cfg->shape[i];
	}
	
	/* call ctor */
	logger::info("create vcache at {:p}", (void*)this);
	check_errc(ctor(this, vcache_req {
		.vshift_req = req_t(cfg->vshift.data(), cfg->vshift.size()),
		.data_req  = req_t(nullptr, element_size * vdata_size),
		.buff_req  = req_t(nullptr, element_size * vbuff_size),
		.vsize      = cfg->vsize,
		.guard      = cfg->guard,
	}));
	
	/* link with buffer */
	switch (cfg->tptag) {
		case DTYPE_T::D_U16:
			buffer = py::ndarray<py::numpy> (this->vdata[1]
				, /* ndim */    cfg->nd + 1             
				, /* shape */   cfg->shape.data()   
				, /* owner */   {} 
				, /* strides */ nullptr             
				, /* dtype */   cfg->dtype
			);
			break;
		
		case DTYPE_T::D_F32:
			buffer = py::ndarray<py::numpy> (this->vdata[1]
				, /* ndim */    cfg->nd + 1             
				, /* shape */   cfg->shape.data()   
				, /* owner */   {}
				, /* strides */ nullptr             
				, /* dtype */   cfg->dtype
			);
			break;
			
		case DTYPE_T::D_F64:
			buffer = py::ndarray<py::numpy> (this->vdata[1]
				, /* ndim */    cfg->nd + 1             
				, /* shape */   cfg->shape.data()   
				, /* owner */   {}
				, /* strides */ nullptr             
				, /* dtype */   cfg->dtype
			);
			break;
	}
	
};

/******************************************************************************/
vcache_holder :: ~vcache_holder (void) noexcept {
	if (dtor) {
		dtor(this);
	}
	logger::info("delete vcache at {:p}", (void*)this);
};

/******************************************************************************/
void def_vcache (py::module_ &m) {
	
	py::class_<vcache_holder> (m, "vcache")

	.def(py::init<grid_a, dtype_a, u32, u32>()
	, "grid"_a, "dtype"_a, "vsize"_a=1, "order"_a=0
	, py::keep_alive<1,2>() /* implicit *this keeps grid alive */
	)
	
	.def_prop_ro("shape", [] (const vcache_holder &self) {
		return self.cfg->shape;
	})
	
	.def_prop_ro("dtype", [] (const vcache_holder &self) {
		return self.buffer.dtype();
	})
	
	.def_prop_ro("view", [] (const vcache_holder &self) -> py::ndarray<py::numpy> {
		return self.buffer;
	}, py::rv_policy::reference_internal)
	
	.def("__getitem__", [] (const vcache_holder &self, py::handle arg) {
		return py::find(self).attr("view").attr("__getitem__")(arg);
	}, "index"_a)

	.def("__setitem__", [] (vcache_holder &self, py::handle arg, py::handle val) {
		py::find(self).attr("view").attr("__setitem__")(arg, val);
	}, "index"_a, "value"_a)
	
	.def("remap", [] (vcache_holder &self, py::str _mode) {
		REMAP_MODE mode;
		switch (_hash(_mode)) {
			default:
				_raise("invalid mode \"{}\"", _mode);
			
			case "<"_hash:
			case "in"_hash:
				mode = REMAP_MODE::TILES;
				break;
			
			case ">"_hash:
			case "out"_hash:
				mode = REMAP_MODE::NDBUFF;
				break;
		}
		self.remap_fn(&self, self.cfg->gridp, mode);
	}, "mode"_a)

	/* end vcache */;
}
