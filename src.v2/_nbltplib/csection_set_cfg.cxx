#include <nanobind/stl/vector.h>
#include <nanobind/stl/string.h>
#include <nanobind/stl/function.h>

#include <map>
#include <ranges>

#include "util.hxx"

#include "typedefs.h"
#include "api_csections.hxx"

/* binding for cross-section function *****************************************/
using csfunc_t = std::function<f32(f32)>;

#include "csection_reader.cxx"

/* active particle entry (set) ************************************************/
struct pt_entry_t {
	std::string      name;  /* component's key */
	f32              cfft;  /* v^2 -> eV coeff */
	
	inline pt_entry_t (py::dict entry) {
		/* parse fields */
		for (auto [key, val]: entry) {
			if (!py::isinstance<py::str>(key)) {
				_raise("field isn't a string");
			}
			switch (_hash(key)) {
				default:
					_raise("has unknown field \"{}\"!", py::cast<std::string>(key));
				case "TYPE"_hash:
				case "KEY"_hash:
				case "ENCFFT"_hash:
					continue;
			}
		}
		
		if (!entry.contains("KEY") or !py::isinstance<py::str>(entry["KEY"])) {
			_raise("doesn't contain \"KEY\"-field or it isn't a string");
		}
		name = py::cast<std::string>(entry["KEY"]);
		
		if (!entry.contains("ENCFFT") or !py::isinstance<py::float_>(entry["ENCFFT"])) {
			_raise("doesn't contain \"ENCFFT\"-field or it isn't a number");
		}
		cfft = py::cast<f32>(entry["ENCFFT"]);
		
		logger::debug("add PARTICLE \"{}\"", name);
	}
};

/* background component entry (group) *****************************************/
enum DB_GROUPFLAG : u8 {
	BGKEY = 0x1,
	MRATE = 0x2,
	VTERM = 0x4,
	VFLUX = 0x8,
};

struct db_group_t {
	std::string name;
	std::string descr;
	f32         mrate;
	u8          flags;
	/* particle tag, first channel, finish */
	u16         index[3];
	
	inline db_group_t (py::dict entry, const std::string &pt_name) {
		/* parse fields */
		flags = 0;
		for (auto [key, val]: entry) switch (_hash(key)) {
			default:
				_raise("has unknown field \"{}\"!", py::cast<std::string>(key));
			case "TYPE"_hash:
				continue;
			case "KEY"_hash:
				name = py::cast<std::string>(val);
				descr = std::format("{} + {}", pt_name, name);
				flags = flags | BGKEY;
				continue;
			case "MASSRATE"_hash:
				mrate = py::cast<f32>(val);
				flags = flags | MRATE;
				continue;
		}
		
		if (not (flags & BGKEY)) {
			_raise("BACKGROUND doesn't contain \"KEY\" field!");
		}
		if (not (flags & MRATE)) {
			mrate = 0;
			logger::warning
			("BACKGROUND \"{}\" doesn't contain \"MASSRATE\" field, fallback to 0.", name);
		}
		
		logger::debug("add GROUP \"{}\" {:04b}", descr, flags);
	}
};

/* additional flags */
std::map<std::string, u8> parse_bgdescr (py::handle descr) {
	using std::views::split;
	using std::views::filter;
	using std::views::transform;
	using std::views::drop;
	
	auto to_string_view = [] (auto &&r) -> std::string_view {
		return std::string_view(r.begin(), std::ranges::distance(r));
	};
	auto not_empty = [] (const auto& x) -> bool {
		return not x.empty();
	};
	
	std::map<std::string, u8> bgflags;
	for (auto entry : py::cast<std::string_view>(descr) | split(' ') | filter(not_empty)) {
		/* loop over elements */
		auto tags = entry | split(':') | transform(to_string_view);
		
		std::string name(tags.front());
		if (name.empty()) {
			_raise("empty tag!");
		}
		u8 flags{0};
		for (auto tag : tags | drop(1) | transform(to_string_view)) switch (_hash(tag)) {
			default:
				_raise("invalid tag \"{}\"", tag);
			case "VTERM"_hash:
				if (flags & VTERM) {
					_raise("{}:VTERM is duplicated!", name );
				}
				flags = flags | VTERM;
				continue;
			case "VFLUX"_hash:
				if (flags & VTERM) {
					_raise("{}:VFLUX is duplicated!", name);
				}
				flags = flags | VFLUX;
				continue;
		}
		
		if (bgflags.contains(name)) {
			_raise("\"{}\" is duplicated!", name);
		} else {
			bgflags[name] = flags;
		}
	}
	return bgflags;
}

/* csection database entry ****************************************************/
enum DB_ENTRYFLAG : u8 {
	ENTH     = 0x01,
	CSEC     = 0x02,
	MTCS     = 0x04,
	DCSFN    = 0x08,
	OPBPARAM = 0x10,
	PRODUCTS = 0x20,
};

struct db_entry_t {
	std::string descr; 
	f32         enth;
	f32         rmax;
	u8          flags;
	u8          cstype;
	/* 0 = CSEC(σ), 1 = MTCS(σₘ), 2 = DCSFN(ξ), 4 = RATE */
	csfunc_t    fns[4]{nullptr};
	py::dict    extra;
	
	inline db_entry_t (py::dict entry, py::dict opts) {
		flags = 0;
		/* parse fields *********************************/
		for (auto [key, val]: entry) switch (_hash(key)) {
			default:
				_raise("unknown field \"{}\"!", py::cast<std::string>(key));
			case "TYPE"_hash:
				switch (_hash(val)) {
					default:
						_raise("invalid \"TYPE\" field: \"{}\"!", py::cast<std::string>(val));
					case "EFFECTIVE"_hash:
						_raise("\"EFFECTIVE\" cross-sections aren't supported, yet!");
					case "EXCHANGE"_hash:
						_raise("\"EXCHANGE\" cross-sectionns aren't supported, yet!");
					case "ELASTIC"_hash:
						cstype = ELASTIC;
						break;
					case "EXCITATION"_hash:
						cstype = EXCITATION;
						break;
					case "VIBRATIONAL"_hash:
						cstype = VIBRATIONAL;
						break;
					case "ROTATIONAL"_hash:
						cstype = ROTATIONAL;
						break;
					case "DISSOCIATION"_hash:
						cstype = DISSOCIATION;
						break;
					case "IONIZATION"_hash:
						cstype = IONIZATION;
						break;
					case "ATTACHMENT"_hash:
						cstype = ATTACHMENT;
						break;
				}
				descr = CSX_TYPE_DESCR[cstype];
				continue;
			case "THRESHOLD"_hash:
				enth = py::cast<f32>(entry["THRESHOLD"]);
				flags = flags | ENTH;
				continue; 
			case "CSEC"_hash:
				flags = flags | CSEC;
				continue; 
			case "MTCS"_hash:
				flags = flags | MTCS;
				continue; 
			case "DCSFN"_hash:
				flags = flags | DCSFN;
				continue; 
			case "OPBPARAM"_hash:
				extra["OPBPARAM"] = py::cast<f32>(entry["OPBPARAM"]);
				flags = flags | OPBPARAM;
				continue;
			case "PRODUCTS"_hash:
				extra["products"] = py::cast<std::string>(entry["PRODUCTS"]);
				flags = flags | PRODUCTS;
				continue;
			case "TRANSFORM"_hash:
				_raise("\"TRANSFORM\" is not implemented yet!");
			case "COMMENT"_hash: try {
					extra["comment"] = py::cast<std::string>(entry["COMMENT"]);
				} catch (const std::exception &e) {
					logger::warning("{}", e.what());
				}
				continue;
			case "REF"_hash: try {
					extra["ref"] = py::cast<std::string>(entry["REF"]);
				} catch (const std::exception &e) {
					logger::warning("{}", e.what());
				}
				continue;
		} /* end parse */
		
		/* set energy threshold if not */
		if (not (ENTH & flags)) {
			enth = 0.0f;
		}
		
		/* check integrity */
		if (enth < 0.0f or not isfinite(enth) \
		or (enth != 0.0f and cstype == ELASTIC) \
		or (enth == 0.0f and cstype != ELASTIC and cstype != ATTACHMENT)) {
			_raise("{}/THRESHOLD = {} makes no sense!"
			, CSX_TYPE_DESCR[cstype], enth);
		}
		if (cstype >= IONIZATION and (flags & MTCS)) {
			_raise("{}/MTCS makes no sense!"
			, CSX_TYPE_DESCR[cstype]);
		}
		if (cstype >= IONIZATION and (flags & DCSFN)) {
			_raise("{}/DCSFN makes no sense!"
			, CSX_TYPE_DESCR[cstype]);
		}
		if (cstype != IONIZATION and (flags & OPBPARAM)) {
			_raise("{}/OPBPARAM makes no sense!"
			, CSX_TYPE_DESCR[cstype]);
		}
		
		/* read functions ****/
		if (flags & CSEC) try {
			fns[0] = read_csect(entry["CSEC"], enth, opts);
		} catch (const std::exception &e) {
			_raise("{}/CSEC: {}", CSX_TYPE_DESCR[cstype], e.what());
		}
		
		if (flags & MTCS) try {
			if (not ANY_FLAG(flags, CSEC|DCSFN)) {
				_raise("\"CSEC\" or \"DCSFN\" fields should be defined!");
			}
			fns[1] = read_csect(entry["MTCS"], enth, opts);
		} catch (const std::exception &e) {
			_raise("{}/MTCS: {}", CSX_TYPE_DESCR[cstype], e.what());
		}
		
		if (flags & DCSFN) try {
			if (ALL_FLAGS(flags, CSEC|MTCS)) {
				_raise("can not use both \"CSEC\" & \"MTCS\" fields!");
			}
			fns[2] = \
			[enth=enth, fn=py::cast<py::callable>(entry["DCSFN"])] (f32 enel) -> f32 {
				return enel >= enth ? py::cast<f32>(fn(enel-enth)) : NAN;
			};
		} catch (const std::exception &e) {
			_raise("{}/DCSFN: {}", CSX_TYPE_DESCR[cstype], e.what());
		}
		
		if (not ANY_FLAG(flags, CSEC|MTCS|DCSFN)) {
			_raise("cross-section is not defined!");
		}
		
		/* build additional functions *****/
		if (ALL_FLAGS(flags, CSEC | MTCS)) {
			fns[2] = [enth=enth, fn0=fns[0], fn1=fns[1]] (f32 enel) -> f32 {
				if (enel >= enth) {
					f32 s0{fn0(enel)};
					f32 s1{fn1(enel)};
					f32 ef{enth > 0 ? enel/enth : 0.0f};
					return DCS_from_MTCS(s1, s0, ef);
				} else return NAN;
			};
		}
		
		if (ALL_FLAGS(flags, CSEC | DCSFN)) {
			fns[1] = [enth=enth, fn0=fns[0], fnX=fns[2]] (f32 enel) -> f32 {
				if (enel >= enth) {
					f32 s0{fn0(enel)};
					f32 xi{fnX(enel)};
					f32 ef{enth > 0 ? enel/enth : 0.0f};
					return s0*MTCS_from_DCS(xi, ef);
				} else return NAN;
			};
		}
		
		if (ALL_FLAGS(flags, MTCS | DCSFN)) {
			fns[0] = [enth=enth, fn1=fns[1], fnX=fns[2]] (f32 enel) -> f32 {
				if (enel >= enth) {
					f32 s1{fn1(enel)};
					f32 xi{fnX(enel)};
					f32 ef{enth > 0 ? enel/enth : 0.0f};
					return s1/MTCS_from_DCS(xi, ef);
				} else return NAN;
			};
		}

		logger::debug("add {}{} {:06b}"
		, CSX_TYPE_DESCR[cstype], fns[2]? "+DCS": "", flags);
	}
};

/* configuration **************************************************************/
struct csection_set_cfg {
	
	/* energy grid */
	f32                     max_energy;
	u8                      quality=CSX_QUALITY::MEDIUM;
	std::vector<f32>        points;
	
	/* database entries */
	std::vector<pt_entry_t> pt_entries; 
	std::vector<db_group_t> db_groups; 
	std::vector<db_entry_t> db_entries; 
	/* lookup table */
	std::vector<f32>        table; /* lookup + consts */
};

#define NPOINTS (cfg->points.size())
#define PT_SIZE (cfg->pt_entries.size())
#define BG_SIZE (cfg->db_groups.size())
#define DB_SIZE (cfg->db_entries.size())

#define D2P (1.0f/pow(2., 1./2))
#define D3P (1.0f/pow(2., 1./3))
#define D4P (1.0f/pow(2., 1./4))

inline
f32 from_table(f32 arg, const f32 tab[], i32 size, i32 quality) {
	i32 k, sh{4}; f32 m;
	
	arg = arg + 0.0625f;
	switch (quality) {
		break; case 1: sh = 4;  arg = arg;
		break; case 2: sh = 8;  arg = arg*arg;
		break; case 3: sh = 12; arg = arg*arg*arg;
		break; case 4: sh = 16; arg = arg*arg*arg*arg;
	}

	m = 2*frexpf(FLT_EPSILON+arg, &k); k = k + sh;
	if (k > 0 and k < size) {
		return tab[k-1]*(2.0f-m) + tab[k]*(m-1.0f);
	} else {
		return NAN;
	}
}

/* helper functions ***********************************************************/
void build_table(csection_set_cfg *cfg, py::dict opts) {
	int _debug = py::cast<int>(opts.get("debug", py::int_(0)));
	
	{
		cfg->points.reserve(256);

		const f32  Q1[]{0.5};
		const f32  Q2[]{0.5, D2P};
		const f32  Q3[]{0.5, D3P*D3P, D3P};
		const f32  Q4[]{0.5, D4P*D4P*D4P, D4P*D4P, D4P};
		const f32 *QS[]{Q1, Q2, Q3, Q4};
		
		f32 e0;
		int k{0}, q{cfg->quality}; do {
			e0 = ldexpf(QS[q-1][k%q], k/q-3) - 0.0625f; k += 1;
			cfg->points.push_back(e0);
		} while (e0 <= cfg->max_energy);
		
		logger::debug("energy grid {} points (quality={}, {:e} max)", k, q, e0);
	}
	
	/* prepare table */
	uSIZE EXTRA = 0;
	for (db_entry_t& entry: cfg->db_entries) {
		if (entry.fns[1]) EXTRA += 1;
	}
	cfg->table.resize(DB_SIZE*2 + (DB_SIZE+EXTRA)*NPOINTS, NAN);
	
	f32 *rates{&cfg->table[0]};
	f32 *enths{&cfg->table[DB_SIZE]};
	f32 *vtabs{&cfg->table[DB_SIZE*2]};
	
	uSIZE j1{DB_SIZE}; /* MTCS-counter */
	/* loop over groups ********************/
	for (db_group_t& group: cfg->db_groups) {
		f64 r0, rmx{0.0f}, rsh{0.0f};
		f32 s0, s1, xi, enel, enth, cfft;
		
		/* loop over channels ***************************************/
		for (uSIZE j{group.index[1]}, n{group.index[2]}; j < n; ++j) {
			auto& entry{cfg->db_entries[j]};
			
			cfft = cfg->pt_entries[group.index[0]].cfft;
			enth = entry.enth; 

			if (_debug) {
				_println("#{:03d} for {} {}{}"
				, j, group.descr, CSX_TYPE_DESCR[entry.cstype]
				, enth>0? std::format(" ({:.3f} eV)", enth): ""s);
			}
			if (_debug and entry.fns[1]) {
				_println("|{:>10}|{:>10}|{:>10}|{:>10}|{:>8}|"
				, "ENERGY", "RATE", "CSEC", "MTCS", "DCSFN");
				_println("{}", 54*"-"s);
			}
			if (_debug and not entry.fns[1]) {
				_println("|{:>10}|{:>10}|{:>10}|"
				, "ENERGY", "RATE", "CSEC");
				_println("{}", 34*"-"s);
			}
			/* loop over energies */
			for (u8 k{0}; k < NPOINTS; ++k) {
				enel = cfg->points[k] + enth;
				
				/* fix zero/infinity */
				if (enel == 0) {
					enel = 0.5f*cfg->points[1];
				}
				
				/* calculate CSEC */
				s0 = entry.fns[0](enel);
				if (isfinite(s0) and s0 > 0.0f) {
					r0  = rsh + f64(s0 * sqrtf(enel/cfft));
					if (r0 > rmx) {
						rmx = r0;
					}
				} else {
					r0 = rsh; /* no-collision fallback */
				}
				vtabs[NPOINTS*j + k] = (f32)r0;
				
				/* calculate MTCS+DCS */
				if (entry.fns[1]) {
					s1 = entry.fns[1](enel);
					xi = entry.fns[2](enel);
					if (fabsf(xi) <= 1.0) {
						// ok;
					} else if (r0 == rsh) {
						xi = 0.0f; /* no-collision fallback */
					} else {
						throw std::logic_error \
						(std::format("invalid DCS value ({}) at {} eV", xi, enel));
					}
					vtabs[NPOINTS*j1 + k] = xi;
				}
				
				if (_debug and entry.fns[1]) {
					_println("|{:>10.3f}|{:>10.3e}|{:>10.3e}|{:>10.3e}|{:>8.4f}|"
					, enel, r0, s0, s1, xi);
					//, enel, r0-rsh, s0, s1, xi);
				}
				if (_debug and not entry.fns[1]) {
					_println("|{:>10.3f}|{:>10.3e}|{:>10.3e}|"
					, enel, r0, s0);
					//, enel, r0-rsh, s0);
				}
			}
			/* end loop over energies */
			
			if (_debug) {
				_println("{}", (entry.fns[1] ? 54 : 34)*"-"s);
			}
			/* final check */
			if (rmx == rsh) {
				_raise("CHANNEL#{:03d}: collision with zero effect!", j);
			} else {
				rsh = rmx;
			}
			if (_debug) {
				if (entry.fns[1]) {
					_println("{:04d}, {:04d}", NPOINTS*j, NPOINTS*j1);
				} else {
					_println("{:4d}", NPOINTS*j);
				}
				_println("RATEMAX = {:e}\n{}", rmx, (entry.fns[1] ? 54 : 34)*"-"s);
			}
			rates[j] = entry.rmax = rmx;
			enths[j] = entry.enth;
			/* increment MTCS counter */
			if (entry.fns[1]) {
				++j1; 
			}
			/* write entry.rate_fn */
			entry.fns[3] = [
			 tab = std::vector(&vtabs[NPOINTS*j], &vtabs[NPOINTS*(j+1)]),
			 size = NPOINTS,
			 enth,
			 q = cfg->quality
			] (f32 arg) -> f32 {
				return from_table(arg-enth, &tab[0], size, q);
			};
		}
		/* loop over channels */
	}
}



/******************************************************************************/
struct JUMP_T {
};
struct SEARCH_T {
};

void build_searchseq (csection_set_cfg *cfg) {
	
	int pt{-1}, j0{-1}, j1{-1};
	
	std::vector<JUMP_T> jumps;
	std::vector<SEARCH_T> searchs;
	
	for (db_group_t& group: cfg->db_groups) {
		if (pt != group.index[0]) {
			pt = group.index[0];
			j0 = group.index[1];
			_println("SELECT #{:02d}  FROM#{:02d}, cfft={:e}", pt, j0, cfg->pt_entries[pt].cfft);
		}
		j1 = group.index[2];
		_println("SEARCH {:<4} {:04b} TILL#{:02}, mrate={:e}", group.name, group.flags, j1, group.mrate);
		j0 = j1;
	}
	
}


