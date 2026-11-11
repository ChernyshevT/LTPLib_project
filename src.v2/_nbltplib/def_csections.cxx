#include "typedefs.h"
#include "api_csections.hxx"

#include "util.hxx"

#include <nanobind/nanobind.h>
#include <nanobind/ndarray.h>
#include <nanobind/make_iterator.h>

#include <nanobind/stl/optional.h>
#include <nanobind/stl/string.h>
#include <nanobind/stl/vector.h>
#include <nanobind/stl/tuple.h>
namespace py = nanobind;

#include <ranges>

#include <cmath>
using std::pow;

#include "csection_set_cfg.cxx"

struct csection_set_holder : private csection_set_h {
	csection_set_cfg *cfg;

	 csection_set_holder
	(py::typed<py::list, py::dict>, f32, py::kwargs);

	~csection_set_holder (void);
};

/******************************************************************************/
void def_csections (py::module_ &m) {

	py::class_<csection_set_holder> cset_cls (m, "csection_set");
	py::class_<db_group_t>          group_cls (cset_cls, "db_group");
	py::class_<db_entry_t>          entry_cls (cset_cls, "db_entry");

	/* https://nanobind.readthedocs.io/en/latest/refleaks.html */
	py::set_leak_warnings(false);
	/* It is not a big deal -- just is a result of saving python lambdas */
	
	/* start cross-section database class */ cset_cls
	.def(py::init<py::typed<py::list, py::dict>, f32, py::kwargs>()
	, "cfg"_a, "max_energy"_a, "kwargs"_a)
	
	.def_prop_ro("points", [] (const csection_set_holder& self) {
		return py::ndarray<f32, py::numpy, py::ro> (self.cfg->points.data()
		, {self.cfg->points.size()});
	}, "energy grid")
	
	.def_prop_ro("max_energy", [] (const csection_set_holder& self) {
		return self.cfg->max_energy;
	},"energy limit")
	
	.def("__len__", [] (const csection_set_holder& self) {
		return self.cfg->db_entries.size();
	}, "number of reaction channels")
	
	.def("__getitem__", [] (const csection_set_holder& self, u16 k) {
		if (k < self.cfg->db_entries.size()) {
			return self.cfg->db_entries[k];
		} else throw std::out_of_range(std::format("{} >= {}", k, self.cfg->db_entries.size()));
	}, "channel_id"_a, "returns specific entry, same as self.db_entries[channel_id]"
	, py::keep_alive<0, 1>())
	
	.def("__iter__", [] (const csection_set_holder& self) {
		return py::make_iterator(
			py::type<decltype(self.cfg->db_entries)>()
			, "db_entries.iterator"
			, self.cfg->db_entries.begin()
			, self.cfg->db_entries.end()
		);
	}, "iterate over db_entries"
	, py::keep_alive<0, 1>())

	.def_prop_ro("db_entries", [] (const csection_set_holder &self) {
		return self.cfg->db_entries;
	})
	
	.def_prop_ro("db_groups", [] (const csection_set_holder &self) {
		return self.cfg->db_groups;
	})

	/* end cross-section database class */;
	
	/* start database group class */ group_cls

	.def_ro("descr", &db_group_t::descr)
	
	.def_prop_ro ("index", [] (const db_group_t &self) -> std::tuple<u16, u16> {
		return {self.index[1], self.index[2]};
	})
	
	.def_prop_ro ("pt_tag", [] (const db_group_t &self) -> u16 {
		return self.index[0];
	})
	
	.def ("__repr__", [] (const db_group_t &self) -> std::string {
		return std::format("<GROUP \"{}\" CHANNELS[{}..{}]>"
		, self.descr, self.index[0], self.index[1]);
	})
	
	/* end database group class */;
	
	/* start database entry class */ entry_cls
	.def ("__repr__", [] (const db_entry_t &self) -> std::string {
		return std::format("<{}{}>"
		, CSX_TYPE_DESCR[self.cstype], self.fns[2]? "+DCS": ""
		);
	})
	
	.def_ro("enth", &db_entry_t::enth,
	"energy threshold")
	
	.def_ro("rate_max", &db_entry_t::rmax,
	"cumulative rate max (null-collision)")
	
	.def_prop_ro("rate_fn"
	, [] (const db_entry_t& self) -> csfunc_t {
		return self.fns[3];
	}, "cumulative rate function ϑ(ε)")
	
	.def_prop_ro("csec_fn"
	, [] (const db_entry_t& self) -> csfunc_t {
		return self.fns[0];
	}, "cross-section function σ(ε)")
	
	.def_prop_ro("mtcs_fn"
	, [] (const db_entry_t& self) -> std::optional<csfunc_t> {
		if (self.fns[1]) {
			return self.fns[1];
		} else {
			return std::nullopt;
		}
	}, "momentum-transfer function σₘ(ε) (if present)")
	
	.def ("__getattr__"
	, [] (const db_entry_t& self, py::str key) -> std::optional<py::object> {
		if (self.extra.contains(key)) {
			return self.extra[key];
		} else {
			return std::nullopt;
		}
	}, py::keep_alive<0, 1>())
	
	/* end database entry class */;
}

/******************************************************************************/
csection_set_holder:: ~csection_set_holder (void) {
	delete cfg;
}

csection_set_holder::  csection_set_holder
(py::typed<py::list, py::dict> entries, f32 max_energy, py::kwargs kwargs) {
	cfg = new csection_set_cfg();
	
	logger::error("csection_set: TODO, unfinished");
	
	std::map<std::string, u8> bgflags;
	
	/* process kwargs */
	py::dict opts;
	for (auto [key, val]: kwargs) try {
		switch (_hash(key)) {
			default:
				_raise("unknown kwarg: \"{}\"", py::cast<py::str>(key));
			case "debug"_hash:
				opts["debug"] = py::isinstance<int>(val);
				continue;
			case "scale"_hash:
				opts["scale"] = py::cast<f32>(val);
				continue; 
			case "exterp"_hash:
				opts["exterp"] = py::cast<f32>(val);
				continue; 
			case "ptdescr"_hash:
				opts["ptdescr"] = py::cast<py::str>(val);
				continue;
			case "bgdescr"_hash:
					bgflags = parse_bgdescr(val);
				continue; 
			case "quality"_hash:
				switch (_hash(val)) {
					default:
						_raise("is not valid, only l/low/1, m/medium/2, h/high/3 are allowed");
					case "l"_hash:
					case "low"_hash:
					case "1"_hash:
						cfg->quality = CSX_QUALITY::LOW;
						continue;
					case "m"_hash:
					case "medium"_hash:
					case "2"_hash:
						cfg->quality = CSX_QUALITY::MEDIUM;
						continue;
					case "h"_hash:
					case "high"_hash:
					case "3"_hash:
						cfg->quality = CSX_QUALITY::HIGH;
						continue;
					case "e"_hash:
					case "x"_hash:
					case "extra"_hash:
					case "4"_hash:
						cfg->quality = CSX_QUALITY::EXTRA;
						continue;
				}
		}
	} catch (const std::exception &e) {
		const char *c = py::isinstance<py::str>(val)? "\"": ""; 
		_raise("{}={}{}{}: {}", py::str(key).c_str(), c,py::str(val).c_str(),c, e.what());
	}
	//py::print(opts);
	
	if (max_energy < 0.25f) {
		_raise("invalid max_energy ({:e} < 0.25)!", max_energy);
	} else {
		cfg->max_energy = max_energy;
	}
	
	#define PT_SIZE (cfg->pt_entries.size())
	#define BG_SIZE (cfg->db_groups.size())
	#define DB_SIZE (cfg->db_entries.size())
	
	/* process cfg entries */
	u32 k{0};
	for (auto _entry: entries) {
		logger::debug("process entry#{:03d}", k); ++k; 
		try {
			auto entry = py::cast<py::dict>(_entry);
			if (!entry.contains("TYPE")) {
				_raise("doesn't contain \"TYPE\"-field!");
			}
			
			switch (_hash(entry["TYPE"])) {
				case "PARTICLE"_hash: {
					pt_entry_t pt_entry(entry);
					/* check for duplicates */
					for (u32 j{0}; j < PT_SIZE; ++j) {
						if (pt_entry.name == cfg->pt_entries[j].name) {
							_raise("PARTICLE \"{}\" is duplicated!", pt_entry.name);
						}
					}
					
					cfg->pt_entries.push_back(std::move(pt_entry));
				} break;
				
				case "BACKGROUND"_hash: {
					if (PT_SIZE < 1) {
						_raise("\"PARTICLE\" isn't defined yet!");
					}
					db_group_t db_group(entry, cfg->pt_entries[PT_SIZE-1].name);
					if (bgflags.contains(db_group.name)) {
						db_group.flags = db_group.flags | bgflags[db_group.name];
					} else if (bgflags.contains("*")) {
						db_group.flags = db_group.flags | bgflags["*"];
					}
					cfg->db_groups.push_back(std::move(db_group));
					cfg->db_groups[BG_SIZE-1].index[0] = PT_SIZE-1;
					cfg->db_groups[BG_SIZE-1].index[1] = DB_SIZE;
					cfg->db_groups[BG_SIZE-1].index[2] = DB_SIZE;
				} break;
				
				default: {
					if (BG_SIZE < 1) {
						_raise("\"BACKGROUND\" isn't defined yet!");
					}
					db_entry_t db_entry(entry, opts);
					
					cfg->db_entries.push_back(std::move(db_entry));
					cfg->db_groups[BG_SIZE-1].index[2] = DB_SIZE;
				}
			}
			
		} catch (const std::exception& e) {
			_raise("invalid entry#{}: {}", k, e.what());
		}
	}
	
	/* build lookup table */
	build_table(cfg, opts);
	/* build search sequence */
	build_searchseq(cfg);
	
}


