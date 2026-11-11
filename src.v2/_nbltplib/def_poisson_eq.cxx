#include <nanobind/nanobind.h>
#include <nanobind/ndarray.h>
#include <nanobind/stl/optional.h>
#include <nanobind/stl/vector.h>
namespace py = nanobind;

#include "typedefs.h"
#include "util.hxx"
#include "api_frontend.hxx"
#include "api_poisson_eq.hxx"
#include "def_poisson_eq.hxx"

#include <vector>
#include <algorithm>
#include <memory>
#include <cstring>

void def_poisson_eq (py::module_ &m) {
	
	py::class_<poisson_eq_holder> (m, "poisson_eq")
	
	.def(py::init<umap_a, step_a, py::kwargs>()
	, "umap"_a, "step"_a, "kwargs"_a)

	/* end poisson_eq */;
	
	_println("POISSON!");
	
	m.def("DIFFop", [] (const char *mode_str) -> u8 {
		constexpr struct {
			const char* key;
			u8          val;
		} table[] = {
			{"NIL", 0},
			{"XLF", DIFFOP_T::LFDIFF<<0},
			{"XRT", DIFFOP_T::RTDIFF<<0},
			{"XCN", DIFFOP_T::CNDIFF<<0},
			{"YLF", DIFFOP_T::LFDIFF<<2},
			{"YRT", DIFFOP_T::RTDIFF<<2},
			{"YCN", DIFFOP_T::CNDIFF<<2},
			{"ZLF", DIFFOP_T::LFDIFF<<4},
			{"ZRT", DIFFOP_T::RTDIFF<<4},
			{"ZCN", DIFFOP_T::CNDIFF<<4},
		};
		constexpr u8 n{sizeof(table)/sizeof(*table)};

		bool matched, used[n]{false};
		u8 flags = 0;
		
		while (*mode_str) {
			if ('|' == *mode_str) {
				mode_str += 1;
				continue;
			}
			matched = false;
			for (u8 i{0u}; i<n; ++i) {
				size_t len = std::strlen(table[i].key);
				if (std::strncmp(mode_str, table[i].key, len) == 0) {
					if (used[i]) {
						_raise("flag duplication: \"{}\"", table[i].key);
					}
					used[i] = true;
					matched = true;
					flags = flags | table[i].val;
					mode_str += len;
					break;
				}
			}
			if (not matched) {
				_raise("invalid flag segment: \"{}\"", mode_str);
			}
		}

		return flags;
	});
}

poisson_eq_cfg :: poisson_eq_cfg \
(umap_a _umap, step_a _step, py::kwargs kwargs) {
	
	nd = (u32)_umap.ndim();
	if (py::len(_step) != nd) {
		_raise("umap.ndim != len(step)");
	}
	shape.resize(nd);
	dstep.resize(nd+1);
	
	for (u32 i{0}; i < nd; ++i) {
		shape[i] = (u32)_umap.shape(i);
		dstep[i] = py::cast<f32>(_step[i]);
		if (not (dstep[i] > 0.0f)) {
			_raise("invalid {:c}-step: {}", 'x'+i, dstep[i]);
		}
	}
	
	dstep[nd] = NAN;
	tptag     = DTYPE_T::D_F32;
	
	for (auto [key, arg]: kwargs) switch (_hash(key)) {
		default:
			_raise("invalid kwarg: \"{}\"", py::str(key));
		case "radius"_hash:
			dstep[nd] = py::cast<f32>(arg);
			if (not (dstep[nd] >= 0.0f)) {
				_raise("invalid radius: {}", dstep[nd]);
			}
			continue;
		case "dtype"_hash:switch (_hash(arg)) {
			default:
				_raise("invalid dtype: \"{}\"", py::str(arg));
			case "f32"_hash:
			case "F32"_hash:
				tptag = DTYPE_T::D_F32;
				continue;
			case "f64"_hash:
			case "F64"_hash:
				tptag = DTYPE_T::D_F64;
				continue;
		}
	}
	
	
	
	
}

poisson_eq_holder ::  poisson_eq_holder \
(umap_a _umap, step_a _step, py::kwargs kwargs) {
	
	cfg = std::make_unique<poisson_eq_cfg>(_umap, _step, kwargs);
	
	logger::info("create poisson_eq at {:p}", (void*)this);
}


poisson_eq_holder :: ~poisson_eq_holder (void) noexcept {
	logger::info("delete poisson_eq at {:p}", (void*)this);
}
