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
#include <math.h>

using axes_aa = const std::vector<std::vector<u32>> &;

static
u8 parse_grid_flags(u8 nd, py::str arg) {
	constexpr struct {
		const char* key;
		u8          val;
	} table[] = {
		{"CYLINDER", AXIS_FLAG::CYLINDER},
		{"LOOPX",    AXIS_FLAG::LOOPX},
		{"LOOPY",    AXIS_FLAG::LOOPY},
		{"LOOPZ",    AXIS_FLAG::LOOPZ},
	};
	constexpr u8 n{sizeof(table)/sizeof(*table)};

	const char *mode_str = arg.c_str();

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
			if (std::strncmp(mode_str, table[i].key, len) != 0) {
				continue;
			}
			if (used[i]) {
				_raise("flag duplication: \"{}\"", table[i].key);
			}
			used[i] = true;
			matched = true;
			flags = flags | table[i].val;
			mode_str += len;
			break;
		}
		if (not matched) {
			_raise("invalid flag segment: \"{}\"", mode_str);
		}
	}
	
	if (CHECK_FLAGS(flags, AXIS_FLAG::CYLINDER) and nd != 2) {
		_raise("{}d-grid can not be used with CYLINDER flag!", nd);
	}
	if (CHECK_FLAGS(flags, AXIS_FLAG::CYLINDER|AXIS_FLAG::LOOPY)) {
		_raise("can not use CYLINDER and LOOPY flags at the same time!");
	}
	
	return flags;
}

static
std::vector<std::vector<u32>> gen_nodes(u8 nd, axes_aa axes) {
	
	u32 node_size = 1;
	for (u8 i{0}; i<nd; ++i) {
		node_size *= 3;
	}
	node_size = nd + node_size - 1; // {position..., neighbors...}

	std::vector<std::vector<u32>> nodes;
	std::vector<u32>              node(node_size, 0);

	/* gen combinations */
	auto&& fn = [&] (auto &&fn, u8 md=0) -> void {
		if (md < nd) for (u8 i{0}; i<axes[md].size()-1; ++i) {
			node[md] = i;
			fn(fn, md + 1);
		} else {
			nodes.push_back(node);
		}
	}; fn(fn);
	
	return nodes;
}

static
std::vector<u8> get_mask_element
(u8 nd, std::vector<u32> &node, grid_cfg *cfg) {
	std::vector<u8> mcache;
	
	auto fn = [&] (auto &&fn, u8 i=0, i64 sh=0) -> void {
		if (i < nd) for (u32 j1{cfg->axes[i][node[i]]}, j2{cfg->axes[i][1+node[i]]}; j1<j2; ++j1) {
			fn(fn, i+1, sh + j1*cfg->mask.stride(i)/cfg->mask.itemsize());
		} else {
			mcache.push_back(cfg->mask.data()[sh]);
		}
	}; fn(fn);

	return mcache;
}

/******************************************************************************/
grid_cfg :: grid_cfg \
(u8 _nd, step_a _step, axes_a _axes, flags_a _flags, mask_a _mask) {
	
	switch (_nd) {
		default:
			_raise("nd ∉ [1, 2, 3]");
		case 1:
		case 2:
		case 3:
			nd = _nd;
	}
	
	/* set-up axes ***********/
	if (py::len(_step) != nd) {
		_raise<std::invalid_argument>("len(step) != {}", nd);
	}
	if (py::len(_axes) != nd) {
		_raise<std::invalid_argument>("len(axes) != {}", nd);
	}
	dstep = py::cast<std::vector<f32>>(_step);
	axes  = py::cast<std::vector<std::vector<u32>>>(_axes);
	units.resize(nd);
	shape.resize(nd);
	edges.resize(nd);
	for (u32 i{0}; i<nd; ++i) {
		if (dstep[i] <= 0.0f or !isfinite(dstep[i])) {
			_raise("invalid {:c}-step: %f", 'x'+i, dstep[i]);
		}
		if (axes[i].size() <= 2) {
			_raise("invalid length: {:c}-axis", 'x'+i);
		}
		edges[i].resize(axes[i].size());
		for (u32 j{0}; j < axes[i].size(); ++j) {
			if (j and axes[i][j] <= axes[i][j-1]) {
				_raise("invalid {:c}-axis: %u <= %u", 'x'+i, axes[i][j], axes[i][j-1]);
			}
			edges[i][j] = dstep[i]*(f32)axes[i][j];
		}
		shape[i] = (u32)(axes[i].size()-1);
		units[i] = axes[i][shape[i]] - axes[i][0];
	}
	
	/* axesinfo */
	for (auto& axis: axes) {
		axesinfo.push_back((u32)axis.size());
	}
	for (auto& axis: axes) {
		std::copy_n(axis.begin(), axis.size(), std::back_inserter(axesinfo));
	}

	/* stepinfo */
	for (auto& step: dstep) {
		stepinfo.push_back(step);
	}
	for (auto& edge: edges) {
		std::copy_n(edge.begin(), edge.size(), std::back_inserter(stepinfo));
	}

	/* set-up flags */
	flags = parse_grid_flags(nd, _flags);
	
	/* set-up mask ***/
	if (_mask.size()) {
		if (_mask.ndim () != nd) {
			_raise("mask.ndim != {}", nd);
		}
		for (u32 i{0}; i<nd; ++i) {
			if (_mask.shape(i) != units[i]) {
				_raise("mask.shape[{}] != {}", i, units[i]);
			}
		}
		mask = _mask;
	}
	
	/* set-up locator */
	u32 lsize{1};
	for (auto& axis: axes) {
		lsize *= axis.size() + 1;
	}
	locator.resize(lsize, 0);

	/* generate nodes *********************/
	for (auto&& node: gen_nodes(nd, axes)) {
		u32 id{0}; 
		for (u32 i{1}, sh{1}; i<=nd; ++i) {
			id += sh * (node[nd-i] + 1);
			sh *= axes[nd-i].size()+1;
		}
		/* apply mask */
		if (mask.size() != 0) {
			std::vector<u8> mcache{get_mask_element(nd, node, this)};
			if (std::all_of(mcache.begin(), mcache.end(), [] (u8 m) {return m>0;})) {
				continue; /* skip the node if it is fully masked */
			}
			if (std::any_of(mcache.begin(), mcache.end(), [] (u8 m) {return m>0;})) {
				/* mark adsorbing cells */
				mainfo.push_back(1 + madata.size());
				std::copy_n(mcache.begin(), mcache.size(), std::back_inserter(madata));
			} else {
				/* no adsorbing cells */
				mainfo.push_back(0);
			}
		} else {
			/* no adsorbing cells (no mask) */
			mainfo.push_back(0);
		}
		nodes.push_back(std::move(node));
		locator[id] = nodes.size();
	}
	
	/* links nodes **********/
	for (auto& node : nodes) {
		auto &&fn = [&, k=0] (auto &&fn, u8 n, u32 sh=0, u32 w=1) mutable -> void {
			if (n > 0) for (u32 i{1}, m; i<=3; ++i) {
				m = node[n-1]+i%3;
				if (CHECK_BIT(flags, n) and m%(1 + shape[n-1]) == 0) {
					m = (m != 0)? 1 : shape[n-1];
				}
				fn(fn, n-1, sh+w*m, w*(2 + shape[n-1]));
			} else {
				if (k) {
					node[nd+k-1] = locator[sh];
				} k++;
			}
		}; fn(fn, nd);
	}

	/* nodeinfo */
	for (auto& node: nodes) {
		std::copy_n(node.begin(), node.size(), std::back_inserter(nodeinfo));
	}

}
