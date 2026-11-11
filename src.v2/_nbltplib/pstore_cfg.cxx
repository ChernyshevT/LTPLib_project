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

pstore_cfg ::  pstore_cfg \
(grid_a _grid, info_a _ptinfo, pcap_a _capacity, u8 _vsize) {
	
	gridp = &_grid;
	
	nd = _grid.cfg->nd;
	md = 1;
	for (u8 j{0}; j<nd; ++j) {
		md *= 3;
	}
	
	/* parse ptinfo */
	ntags = 0;
	for (auto entry: py::cast<py::list>(_ptinfo)) try {
		u32 flags{0};
		for (auto [key, val]: py::cast<py::dict>(entry)) {
			switch (_hash(key)) {
				default:
					_raise("unknown field \"{}\"", py::cast<std::string>(key));
				case "KEY"_hash:
					ptlist.push_back(py::cast<py::str>(val));
					flags = flags | 0x1; 
					continue;
				case "CHARGE/MASS"_hash:
					consts.push_back(py::cast<f32>(val));
					flags = flags | 0x2;
					continue;
			}
		}
		if (flags != (0x1 | 0x2)) {
			_raise("entry isn't complete");
		}
		ntags += 1;
	} catch (const std::exception &e) {
		_raise("ptinfo#{}: {}", ntags, e.what());
	}

	/* determine node capacity & calculate shifts */
	nsize = _grid.cfg->nodes.size();
	if (std::holds_alternative<u64>(_capacity)) {
		u64 val = (u32)(std::get<u64>(_capacity)/_grid.cfg->nodes.size());
		capacity.resize(_grid.cfg->nodes.size(), val);
	} else {
		capacity = py::cast<std::vector<u32>>(std::get<py::typed<py::list, u32>>(_capacity));
		if (capacity.size() != nsize) {
			_raise("len(capacity) != len(grid.nodes)");
		}
	}
	if (std::ranges::any_of(capacity, [] (u32 v) {return v >= (1<<23);})) {
		_raise("node's capacity: >= {}", (1<<23));
	}
	pshift.resize(1 + capacity.size(), 0);
	for (u64 j{0}; j<capacity.size(); ++j) {
		pshift[1+j] = pshift[j] + capacity[j];
	}
	
	/* vector size */
	vsize = (_vsize != 0? _vsize: 1+3+nd);
	if (vsize <= nd+3) {
		_raise("vsize: {} <= {}", vsize, nd+3);
	}
}
