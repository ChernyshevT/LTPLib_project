#ifndef _DEF_GRID_H
#define _DEF_GRID_H
#include "typedefs.h"
#include "util.hxx"
#include "api_frontend.hxx"
#include "api_grid.hxx"

#define EXPORT_GRID_ARGS \
using step_a  = py::typed<py::list, f32>; \
using axes_a  = py::typed<py::list, py::typed<py::list, u32>>; \
using flags_a = py::str; \
using mask_a  = py::ndarray<u8>; \

/******************************************************************************/
struct grid_cfg {
	EXPORT_GRID_ARGS
	
	grid_cfg (u8, step_a, axes_a, flags_a, mask_a);
	
	std::vector<u32>              shape;
	std::vector<f32>              dstep;
	std::vector<std::vector<f32>> edges;
	std::vector<std::vector<u32>> axes;
	std::vector<u32>              units;
	std::vector<std::vector<u32>> nodes;
	py::ndarray<u8>               mask;
	
	u32                           nd;
	u32                           flags;
	std::vector<f32>              stepinfo;
	std::vector<u32>              axesinfo;
	std::vector<u32>              nodeinfo;
	std::vector<u32>              locator;
	std::vector<u64>              mainfo;
	std::vector<u8>               madata;
};
/******************************************************************************/

class grid_holder : public grid_h {
	EXPORT_GRID_ARGS

public:
	/* iface */
	std::unique_ptr<grid_cfg> cfg;
	 grid_holder (u8, step_a, axes_a, py::str, mask_a);
	~grid_holder (void) noexcept;

private:
	/* vtable */
	grid_ctor_t *ctor;
	grid_dtor_t *dtor;
};

#endif /* _DEF_GRID_H */
