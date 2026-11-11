#include "def_vcache.hxx"

vcache_cfg ::  vcache_cfg \
(grid_a _grid, dtype_a _dtype, u32 _vsize, u32 _guard) {
	gridp = &_grid;
	
	nd = _grid.cfg->nd;

	/* set-up datatype */
	switch (_hash(_dtype)) {
		default:
			_raise("invalid dtype: \"{}\"", _dtype);
		case "u16"_hash:
		case "U16"_hash:
			dtype = py::dtype<u16>();
			tptag = DTYPE_T::D_U16;
			tpkey = "u16";
			break;
		case "f32"_hash:
		case "F32"_hash:
		case "float"_hash:
			dtype = py::dtype<f32>();
			tptag = DTYPE_T::D_F32;
			tpkey = "f32";
			break;
		case "f64"_hash:
		case "F64"_hash:
		case "double"_hash:
			dtype = py::dtype<f64>();
			tptag = DTYPE_T::D_F64;
			tpkey = "f64";
			break;
	}

	/* vector's size */
	if (_vsize == 0) {
		vsize = 1;
	} else {
		vsize = _vsize;
	} 
	if (vsize >= 256) {
		_raise("pstore.vsize = {} >= 256", _vsize);
	}
	
	/* guard cells (form factor order) */
	switch (_guard) {
		default:
			_raise("vcache.order = {} > 3", _guard);
		case 0: /* nearest */
		case 1: /* linear */
		case 2: /* quadric */
		case 3: /* cubic */
			guard = _guard;
	}

	/* set-up shape */
	shape.resize(_grid.cfg->nd + 1);
	for (u32 i{0}; i < _grid.cfg->nd; ++i) {
		u32 a, b;
		a = _grid.cfg->axes[i][0];
		b = _grid.cfg->axes[i][_grid.cfg->shape[i]];
		shape[i] = b - a + guard;
	}
	shape[_grid.cfg->nd] = vsize;
		
	/* set-up tiles */
	vshift.resize(_grid.cfg->nodes.size()+1, 0);
	for (u32 k{0}; k < _grid.cfg->nodes.size(); ++k) {
		u32 tile_size{vsize}, a, b;
		for (u32 i{0}; i < _grid.cfg->nd; ++i) {
			a = _grid.cfg->axes[i][_grid.cfg->nodes[k][i]+0];
			b = _grid.cfg->axes[i][_grid.cfg->nodes[k][i]+1];
			tile_size *= b - a + guard;
		}
		vshift[k+1] = vshift[k] + tile_size;
	}
}
