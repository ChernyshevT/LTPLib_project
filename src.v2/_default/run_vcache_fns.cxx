/* #01 ************************************************************************/
extern "C" LIB_EXPORT
void remap1u16_fn (vcache_h *vcachep, const grid_h* gridp, REMAP_MODE mode) {
	
	switch (mode) {
		case REMAP_MODE::TILES:
			return remap_to_tiles<1, u16> \
			(vcache_t<u16>(*vcachep), grid_t<1>(*gridp));
			
		case REMAP_MODE::NDBUFF:
			return remap_to_ndbuff<1, u16> \
			(vcache_t<u16>(*vcachep), grid_t<1>(*gridp));
	}
}
/* #02 ************************************************************************/
extern "C" LIB_EXPORT
void remap1f32_fn (vcache_h *vcachep, const grid_h* gridp, REMAP_MODE mode) {
	
	switch (mode) {
		case REMAP_MODE::TILES:
			return remap_to_tiles<1, f32> \
			(vcache_t<f32>(*vcachep), grid_t<1>(*gridp));
			
		case REMAP_MODE::NDBUFF:
			return remap_to_ndbuff<1, f32> \
			(vcache_t<f32>(*vcachep), grid_t<1>(*gridp));
	}
}
/* #03 ************************************************************************/
extern "C" LIB_EXPORT
void remap1f64_fn (vcache_h *vcachep, const grid_h* gridp, REMAP_MODE mode) {
	
	switch (mode) {
		case REMAP_MODE::TILES:
			return remap_to_tiles<1, f64> \
			(vcache_t<f64>(*vcachep), grid_t<1>(*gridp));
			
		case REMAP_MODE::NDBUFF:
			return remap_to_ndbuff<1, f64> \
			(vcache_t<f64>(*vcachep), grid_t<1>(*gridp));
	}
}
/* #04 ************************************************************************/
extern "C" LIB_EXPORT
void remap2u16_fn (vcache_h *vcachep, const grid_h* gridp, REMAP_MODE mode) {
	
	switch (mode) {
		case REMAP_MODE::TILES:
			return remap_to_tiles<2, u16> \
			(vcache_t<u16>(*vcachep), grid_t<2>(*gridp));
			
		case REMAP_MODE::NDBUFF:
			return remap_to_ndbuff<2, u16> \
			(vcache_t<u16>(*vcachep), grid_t<2>(*gridp));
	}
}
/* #05 ************************************************************************/
extern "C" LIB_EXPORT
void remap2f32_fn (vcache_h *vcachep, const grid_h* gridp, REMAP_MODE mode) {
	
	switch (mode) {
		case REMAP_MODE::TILES:
			return remap_to_tiles<2, f32> \
			(vcache_t<f32>(*vcachep), grid_t<2>(*gridp));
			
		case REMAP_MODE::NDBUFF:
			return remap_to_ndbuff<2, f32> \
			(vcache_t<f32>(*vcachep), grid_t<2>(*gridp));
	}
}
/* #06 ************************************************************************/
extern "C" LIB_EXPORT
void remap2f64_fn (vcache_h *vcachep, const grid_h* gridp, REMAP_MODE mode) {
	
	switch (mode) {
		case REMAP_MODE::TILES:
			return remap_to_tiles<2, f64> \
			(vcache_t<f64>(*vcachep), grid_t<2>(*gridp));
			
		case REMAP_MODE::NDBUFF:
			return remap_to_ndbuff<2, f64> \
			(vcache_t<f64>(*vcachep), grid_t<2>(*gridp));
	}
}
/* #07 ************************************************************************/
extern "C" LIB_EXPORT
void remap3u16_fn (vcache_h *vcachep, const grid_h* gridp, REMAP_MODE mode) {
	
	switch (mode) {
		case REMAP_MODE::TILES:
			return remap_to_tiles<3, u16> \
			(vcache_t<u16>(*vcachep), grid_t<3>(*gridp));
			
		case REMAP_MODE::NDBUFF:
			return remap_to_ndbuff<3, u16> \
			(vcache_t<u16>(*vcachep), grid_t<3>(*gridp));
	}
}
/* #08 ************************************************************************/
extern "C" LIB_EXPORT
void remap3f32_fn (vcache_h *vcachep, const grid_h* gridp, REMAP_MODE mode) {
	
	switch (mode) {
		case REMAP_MODE::TILES:
			return remap_to_tiles<3, f32> \
			(vcache_t<f32>(*vcachep), grid_t<3>(*gridp));
			
		case REMAP_MODE::NDBUFF:
			return remap_to_ndbuff<3, f32> \
			(vcache_t<f32>(*vcachep), grid_t<3>(*gridp));
	}
}
/* #09 ************************************************************************/
extern "C" LIB_EXPORT
void remap3f64_fn (vcache_h *vcachep, const grid_h* gridp, REMAP_MODE mode) {
	
	switch (mode) {
		case REMAP_MODE::TILES:
			return remap_to_tiles<3, f64> \
			(vcache_t<f64>(*vcachep), grid_t<3>(*gridp));
			
		case REMAP_MODE::NDBUFF:
			return remap_to_ndbuff<3, f64> \
			(vcache_t<f64>(*vcachep), grid_t<3>(*gridp));
	}
}