/* Low Temperature Plasma Library
 * _ltplib.cxx def_*.?xx  io_*.?xx
 * 
 * Copyright 2025 Timofey Chernyshev
 * <thunarux@protonmail.com, chernyshev.tv@ihed.ras.ru>
 * 
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU Lesser General Public License as published by
 * the Free Software Foundation; either version 3 of the License, or
 * (at your option) any later version.
 * 
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 * 
 * You should have received a copy of the GNU Lesser General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston,
 * MA 02110-1301, USA.
 *
 */
 
const char *_LTBLIB_DOC {
R"pbdoc(_ltplib: Low Temperature Plasma LIBrary (former Θ-Hall).

A middle-layer tool to construct PiC+MCC (Particles in Cells + Monte Carlo Collisions) codes. 
Check: https://github.com/ChernyshevT/LTPLib_project.

Copyright © 2025- Timofey Chernyshev aka GNU/Hurt
<thunarux@gmail.com, thunarux@protonmail.com>
[https://www.researchgate.net/profile/Timofey-Chernyshev]

«Получаю данные, 18/38.»
)pbdoc"};

#include "api_frontend.hxx"
#include "api_backend.hxx"
#include "typedefs.h"
#include "util.hxx"

namespace logger {
	py::handle logger_obj;
}

NB_MODULE(_nbltplib, m) {
	
	logger::logger_obj = \
	py::module_::import_("logging").attr("getLogger")("_ltplib");

	m.attr("__doc__")     = _LTBLIB_DOC;
	m.attr("__version__") = "v0.2, build: " __DATE__ " " __TIME__;
	m.attr("__license__") = "GNU LGPL-3.0";

	lib::handle = nullptr;
	m.def("load_backend", [] (py::str libname) {
		if (py::len(libname) == 0) {
			_raise<std::invalid_argument>("backend should be specified");
		}
		lib::load_lib(std::format("_nb{}", libname.c_str()));
	});

	def_csections(m);
	def_grid(m);
	def_pstore(m);
	def_vcache(m);
	def_poisson_eq(m);
	
	nanobind::module_::import_("atexit").attr("register")(py::cpp_function([](){
		/* TODO: FIX */
		lib::close_lib();
	}));
}

/******************************************************************************/
void check_errc (u32 errc) {
	std::string msg;
	
	if (not errc) [[likely]] {
		return;
	}
	if (errc & ERR_CODE::INVALID_SEQ) {
		msg = std::format("{}{}INVALID_SEQ",      msg, !msg.empty()? "|": "");
	}
	if (errc & ERR_CODE::INJECT_ERR) {
		msg = std::format("{}{}INJECT",           msg, !msg.empty()? "|": "");
	}
	if (errc & ERR_CODE::PPOST_ERR) {
		msg = std::format("{}{}PPOST",            msg, !msg.empty()? "|": "");
	}
	if (errc & ERR_CODE::PPUSH_ERR) {
		msg = std::format("{}{}PPUSH",            msg, !msg.empty()? "|": "");
	}
	if (errc & ERR_CODE::ORDER_ERR) {
		msg = std::format("{}{}ORDER",            msg, !msg.empty()? "|": "");
	}
	if (errc & ERR_CODE::MCSIM_ERR) {
		msg = std::format("{}{}MCSIM",            msg, !msg.empty()? "|": "");
	}
	if (errc & ERR_CODE::PTOVERFLOW) {
		msg = std::format("{}{}PTOVERFLOW",       msg, !msg.empty()? "|": "");
	}
	if (errc & ERR_CODE::PTOUTOFRANGE) {
		msg = std::format("{}{}PTOUTOFRANGE",     msg, !msg.empty()? "|": "");
	}
	if (errc & ERR_CODE::PTMAXENERGY) {
		msg = std::format("{}{}PTMAXENERGY",      msg, !msg.empty()? "|": "");
	}
	if (errc & ERR_CODE::PTMAXPROBABILITY) {
		msg = std::format("{}{}PTMAXPROBABILITY", msg, !msg.empty()? "|": "");
	}
	if (errc & ERR_CODE::PTINVALIDVALUE) {
		msg = std::format("{}{}PTINVALIDVALUE",   msg, !msg.empty()? "|": "");
	}
	if (errc & ERR_CODE::MEMORY_ERR) {
		msg = std::format("{}{}MEMORY_ERR",       msg, !msg.empty()? "|": "");
	}
	throw std::runtime_error(msg);
}
/******************************************************************************/
