#ifndef _DEF_PSTORE_H
#define _DEF_PSTORE_H

#include "typedefs.h"
#include "util.hxx"

#include "api_frontend.hxx"
#include "api_grid.hxx"
#include "api_pstore.hxx"

#include "def_grid.hxx"

#define EXPORT_PSTORE_ARGS \
using grid_a = const grid_holder &; \
using info_a = py::typed<py::list, py::dict>; \
using pcap_a = const std::variant<u64, py::typed<py::list, u32>> &; \
using inject_a = const py::ndarray<f32, py::c_contig, py::ndim<2>> &;
using extract_rv = std::tuple<std::vector<u64>, py::ndarray<f32, py::numpy>>; \

struct pstore_cfg {
	EXPORT_PSTORE_ARGS
	
	const grid_holder       *gridp;
	
	std::vector<u32>         capacity;
	std::vector<py::str>     ptlist;
	
	pstore_cfg (grid_a, info_a, pcap_a, u8);
	
	u32                      nd;
	u32                      md;
	u32                      vsize;
	u32                      nsize;
	u32                      ntags;
	std::vector<u64>         pshift;
	std::vector<f32>         consts;
};

class pstore_holder : public pstore_h {
	EXPORT_PSTORE_ARGS
	
public:
	/* iface */
	std::unique_ptr<pstore_cfg> cfg;
	 pstore_holder (grid_a, info_a, pcap_a, u8);
	~pstore_holder (void) noexcept;

private:
	/* vtable */
	pstore_ctor_t  *ctor;
	pstore_dtor_t  *dtor;

public:
	/* vtable */
	resetpp_fn_t   *reset_fn;
	countpp_fn_t   *count_fn;
	injectpp_fn_t  *inject_fn;
	extractpp_fn_t *extract_fn;
};

#endif /* _DEF_PSTORE_H */
