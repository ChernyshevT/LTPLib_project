#ifndef _DEF_POISSON_EQ_H
#define _DEF_POISSON_EQ_H
#include "typedefs.h"
#include "util.hxx"
#include "api_frontend.hxx"
#include "api_poisson_eq.hxx"

using umap_a = py::ndarray<u8, py::numpy, py::c_contig>;
using step_a = py::typed<py::list, f32>;

struct poisson_eq_cfg {
	
	u32              nd;
	DTYPE_T          tptag;
	std::vector<u32> shape;
	std::vector<f32> dstep;
	std::vector<u8>  umap;
	u64              fsize;
	u64              esize;

	poisson_eq_cfg (umap_a, step_a, py::kwargs);

};

class poisson_eq_holder : public poisson_eq_h {

public:
	/* iface */
	std::unique_ptr<poisson_eq_cfg> cfg;
	
	 poisson_eq_holder (umap_a, step_a, py::kwargs);
	~poisson_eq_holder (void) noexcept;
	
private:
	poisson_eq_ctor_t *ctor;
	poisson_eq_dtor_t *dtor;

public:
	py::ndarray<py::numpy> umap_buffer;
	py::ndarray<py::numpy> cmap_buffer;
	py::ndarray<py::numpy> vmap_buffer;
};

#endif
