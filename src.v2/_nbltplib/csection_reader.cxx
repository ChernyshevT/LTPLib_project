#include <tuple>
#include <fstream>
#include <filesystem>

/*******************************************************************************
 * Make cross-section function from the set of point pairs
 ******************************************************************************/
csfunc_t read_from_data
(std::vector<std::array<f32,2>>&& xydata, f32 enth, py::dict opts) {
	
	f32 exterp = py::cast<f32>(opts.get("exterp", py::float_(0.25f)));
	f32 scale  = py::cast<f32>(opts.get("scale", py::float_(1.0f)))
	           * py::cast<f32>(opts.get("rescale", py::float_(1.0f)));
	
	uSIZE j{0}, n{xydata.size()}, nex{0};
	f32 a{0.0}, b{0.0}, mx{0.0}, my{0.0}, mxx{0.0}, mxy{0.0};
	
	if (n < 3) {
		_raise("no enough data points");
	}
	for (const auto& [x, y]: xydata) {
		
		if (not (std::isfinite(x) or std::isfinite(y) or x >= 0)) {
			_raise("point#{} invalid data ({}, {})!", j, x, y);
		}
		
		if ((j ? xydata[j-1][0] : -INFINITY) >= x) {
			_raise("point#{} unsorted arguments!", j);
		}
		
		// collect  extrapolation coeffs.
		if (x > 0.0f and exterp >= log10f(xydata[n-1][0]) - log10f(x)) {
			mx  += logf(x);
			my  += logf(y);
			mxx += logf(x)*logf(x);
			mxy += logf(x)*logf(y);
			++nex;
		}
		++j;
	}
	// calculate extrapolation coeffs.
	if (exterp > 0.0f) {
		mx  = mx /f32(nex);
		my  = my /f32(nex);
		mxx = mxx/f32(nex);
		mxy = mxy/f32(nex);
		
		a = (mxy - mx*my)/(mxx - mx*mx);
		b = expf(my - a*mx);

		if (nex == 1) {
			_raise("can not extrapolate: no enough points!");
		}
		if (not (isfinite(a) or isfinite(b))) {
			_raise("can not extrapolate: invalid values!");
		}
		if (a > 0.0f) {
			_raise("can not extrapolate: growing function!");
		}

		logger::debug(
		"build extrapolation using {} points"
		" ({:8.2e}, {:8.2e} eV): a={:+9.2e}, b={:+9.2e}"
		, nex, xydata[n-nex][0], xydata[n-1][0], a, b);
	}
	
	return [=] (f32 x) -> f32 {
		
		if (x < enth) {
			return NAN;
		}
		
		uSIZE j{0}, j1{n};
		while (j < j1) {
			uSIZE md{(j+j1)/2};
			if (x < xydata[md][0]) {
				j1 = md;
			} else {
				j  = md+1;
			}
		}

		f32 v, c, lx, rx, ly, ry;
		if (j < n) {
			j1 = j? j : j+1; 
			
			lx = xydata[j1-1][0];
			ly = xydata[j1-1][1];
			rx = xydata[j1][0];
			ry = xydata[j1][1];

			if (j and x > 0.0f and lx > 0.0f and ly > 0.0f and ry > 0.0f) {
			// log-log interpolation
				lx = logf(lx);
				ly = logf(ly);
				rx = logf(rx);
				ry = logf(ry);
				c = (ry-ly)/(rx-lx);
				v = expf(c*logf(x) + (ry - c*rx));
			} else {
			// fallback linear interpolation
				c = (ry-ly)/(rx-lx);
				v = c*x + (ry - c*rx);
				if (v < 0.0f) v = 0.0f;
			}
		} else if (exterp > 0) {
			// log-log extrapolation
			v = expf(a*logf(x))*b;
		} else {
			v = NAN;
		}
		return v*scale;
	};
}

/******************************************************************************/
csfunc_t read_csect (py::handle obj, f32 enth, py::dict opts) {
	/* unpack the tuple form */
	if (py::isinstance<py::tuple>(obj)) {
		if (py::len(obj) != 2) {
			_raise("invalid tuple form: {}", py::cast<std::string>(py::str(obj)));
		}
		for (auto [key, val]: py::cast<py::dict>(obj[1])) switch (_hash(key)) {
			default:
				_raise("unknown extra parameter \"\"", py::cast<std::string>(key));
			case "exterp"_hash:
				opts["exterp"] = val;
				continue;
			case "rescale"_hash:
				opts["rescale"] = val;
				continue;
			case "lineno"_hash:
				opts["lineno"] = val;
				continue;
			case "search"_hash:
				opts["search"] = val;
				continue;
		}
		obj = obj[0];
	}
	
	/* transform from function */
	if (py::isinstance<py::callable>(obj)) {
		f32 scale = py::cast<f32>(opts.get("scale", py::float_(1.0f)))
		          * py::cast<f32>(opts.get("rescale", py::float_(1.0f)));
	
		return [scale, enth, fn=py::cast<py::callable>(obj)] (f32 x) -> f32 {
			f32 val{py::cast<f32>(fn(x>0.0f? x : FLT_EPSILON, enth))};
			return scale*(val>=0? val : NAN);
		};
	}

	/* read from file */
	if (py::isinstance<py::str>(obj)) {
		std::string line, fname{py::cast<std::string>(obj)};
		
		auto fp = std::ifstream(std::filesystem::path(fname));
		if (not fp.is_open()) {
			_raise("error opening file \"{}\"", fname);
		} else {
			logger::debug("reading \"{}\"", fname);
		}
		
		std::vector<std::array<f32, 2>> xydata;
		auto pattern = py::cast<std::string>(opts.get("search", py::str("")));
		auto lineno  = py::cast<u32>(opts.get("lineno", py::int_(0)));
		bool foundPattern = pattern.empty();
		bool startScan    = pattern.empty();
		u32  n0=0, n1=0;
		// scan lines
		for (u32 n{1u}; std::getline(fp, line); n++) try {
			// skip
			if (n < lineno or trim(line).empty()) {
				continue;
			}
			
			// if pattern is founded in lxcat-file
			if (not (foundPattern or startScan)
			    and (line.find(pattern) != std::string::npos)) {
				foundPattern = true;
				continue;
			}
			
			// start/stop scan lines in lxcat-file
			if (foundPattern and line.starts_with("-----")) {
				if (not startScan) {
					n0 = n;
					startScan = true;
					continue;
				} else {
					n1 = n;
				}
				break; // stop scan
			}
			
			// skip if comment
			if (startScan and (line.starts_with("!")
			 or line.starts_with("#")
			 or line.starts_with("%")
			 or line.starts_with("//")
			)) {
				continue;
			}
			
			//parse lines
			if (startScan) {
				auto [x, y] = parse_vals<f32, f32>(line);
				// check values
				if (not (std::isfinite(x) or std::isfinite(y) or x <= 0)) {
					_raise("invalid data-point ({}, {})!", x, y);
				}
				// check sorted
				if (xydata.size() > 0 and xydata[xydata.size()-1][0] >= x) {
					_raise("unsorted values in energy-column, ({} >= {})!"\
					, xydata[xydata.size()-1][0], x);
				}
				xydata.push_back({x, y});
				continue;
			}

		} catch (std::exception& e) {
			_raise("{} LINE#{}: {}", fname, n, e.what());
		}
		
		if (not foundPattern and not pattern.empty()) {
			_raise("didn't find pattern \"{}\" in file \"{}\""\
			, pattern, fname);
		}
		
		try {
			return read_from_data(std::move(xydata), enth, opts);
		} catch (std::exception& e) {
			_raise("{} LINES#{}--{}: {}", fname, n0, n1, e.what());
		}
	}

	// read from list of pairs, numpy array , etc.
	if (py::isinstance<py::iterable>(obj)) {
		logger::debug("transform from points");
		std::vector<std::array<f32, 2>> xydata;
		for (auto xy: obj) {
			xydata.push_back(py::cast<std::array<f32, 2>>(xy));
		}
		return read_from_data(std::move(xydata), enth, opts);
	}
	
	_raise("invalid entry type {}"
	, py::cast<std::string>(obj.attr("__name__")));
	throw;
}

/******************************************************************************* 
 * Method to obtain anosotropic parameter $\xi$ from MTCS/TCS ratio, see
 * [M Flynn et al 2024 J. Phys. D: Appl. Phys. 57 255204.
 * Benchmark calculations for anisotropic scattering in  kinetic models for low
 * temperature plasma. doi: 10.1088/1361-6463/ad3477, cite: flynn2024]
 ******************************************************************************/
f32 DCS_from_MTCS (f32 sm, f32 s0, f32 ef) {
	/* sm{σₘ}, s0{σ}, ef{ε/εₜ or 0} -> ξ */
	if (s0 == 0.0f or fabsf(ef-1.0f) <= FLT_EPSILON) {
		return 0.0f;
	}
	
	f64 x, xs[]{0.0, 1.0}, vm, v0{fabs(1.0-sm/s0)}, f0{1.0};
	
	if (ef != 0) {
		f0 = sqrtf(1.0-1.0/ef);
	}
	
	if (v0 >= f0) {
		_raise("invalid MTCS/ICS ratio: |1-σₘ/σ| >= √(1-ε/εₜₕ), "
		"(|1 - {:5.2e}/{:5.2e}| = {:f} >= {:f})!", sm, s0, v0, f0);
	}
	
	do {
		x = 0.5*(xs[0]+xs[1]);
		if (x >= FLT_EPSILON) {
			// (x -> 1, vm -> 1)
			vm = f0*(1.0 - (0.5*(1.0+x) * (log(1.0+x)-log(1.0-x)) - x) * (1.0-x)/x/x);
		} else {
			// (x -> 0, vm -> 0)
			vm  = 0.0;
		}
		xs[v0 < vm] = x;
	} while (fabs(vm-v0) > FLT_EPSILON);
	
	return copysignf(x, s0-sm);
}

/*******************************************************************************
 * An inverse, MTCS/TCS from $\xi$
 ******************************************************************************/
f32 MTCS_from_DCS (f32 x, f32 ef) {
	/* x{ξ}, ef{ε/εₜ or 0} -> σₘ/σ */
	if (fabsf(x) >= 1.0f) {
		_raise("invalid DCS value: |{}| >= 1!", fabsf(x));
	}
	
	f32 f0, v0;
	if (fabsf(x) >= FLT_EPSILON) {
		f0 = (ef != 0) ? sqrtf(1.0-1.0/ef) : 1.0;
		v0 = f0*(1.0 - (0.5*(1.0+x) * (log(1.0+x)-log(1.0-x)) - x) * (1.0-x)/x/x);
	} else {
		v0 = 0.0f;
	};
	return 1.0f - v0;
}
