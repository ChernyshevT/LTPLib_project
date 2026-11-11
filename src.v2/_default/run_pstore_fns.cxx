/* #01 ************************************************************************/
extern "C" LIB_EXPORT
void resetpp1_fn (pstore_h *pstorep, const grid_h* gridp) {
	return reset_fn
	(pstore_a<1>(*pstorep), grid_a<1>(*gridp));
}

extern "C" LIB_EXPORT
void countpp1_fn (pstore_h *pstorep, const grid_h* gridp) {
	return count_fn
	(pstore_a<1>(*pstorep), grid_a<1>(*gridp));
}

extern "C" LIB_EXPORT
u32 injectpp1_fn (pstore_h *pstorep, const grid_h* gridp, u32 tag, input_a inp) {
	u32 errc = inject_fn
	(pstore_a<1>(*pstorep), grid_a<1>(*gridp), tag, inp);
	if (errc) {
		return errc | ERR_CODE::INJECT_ERR;
	} else {
		return ERR_CODE::SUCCESS;
	}
}

extern "C" LIB_EXPORT
void extractpp1_fn (pstore_h *pstorep, const grid_h* gridp, f32 pts[]) {
	return extract_fn
	(pstore_a<1>(*pstorep), grid_a<1>(*gridp), pts);
}
/* #02 ************************************************************************/
extern "C" LIB_EXPORT
void resetpp2_fn (pstore_h *pstorep, const grid_h* gridp) {
	return reset_fn
	(pstore_a<2>(*pstorep), grid_a<2>(*gridp));
}

extern "C" LIB_EXPORT
void countpp2_fn (pstore_h *pstorep, const grid_h* gridp) {
	return count_fn
	(pstore_a<2>(*pstorep), grid_a<2>(*gridp));
}

extern "C" LIB_EXPORT
u32 injectpp2_fn (pstore_h *pstorep, const grid_h* gridp, u32 tag, input_a inp) {
	u32 errc = inject_fn
	(pstore_a<2>(*pstorep), grid_a<2>(*gridp), tag, inp);
	if (errc) {
		return errc | ERR_CODE::INJECT_ERR;
	} else {
		return ERR_CODE::SUCCESS;
	}
}

extern "C" LIB_EXPORT
void extractpp2_fn (pstore_h *pstorep, const grid_h* gridp, f32 pts[]) {
	return extract_fn
	(pstore_a<2>(*pstorep), grid_a<2>(*gridp), pts);
}
/* #03 ************************************************************************/
extern "C" LIB_EXPORT
void resetpp3_fn (pstore_h *pstorep, const grid_h* gridp) {
	return reset_fn
	(pstore_a<3>(*pstorep), grid_a<3>(*gridp));
}

extern "C" LIB_EXPORT
void countpp3_fn (pstore_h *pstorep, const grid_h* gridp) {
	return count_fn
	(pstore_a<3>(*pstorep), grid_a<3>(*gridp));
}

extern "C" LIB_EXPORT
u32 injectpp3_fn (pstore_h *pstorep, const grid_h* gridp, u32 tag, input_a inp) {
	u32 errc = inject_fn
	(pstore_a<3>(*pstorep), grid_a<3>(*gridp), tag, inp);
	if (errc) {
		return errc | ERR_CODE::INJECT_ERR;
	} else {
		return ERR_CODE::SUCCESS;
	}
}

extern "C" LIB_EXPORT
void extractpp3_fn (pstore_h *pstorep, const grid_h* gridp, f32 pts[]) {
	return extract_fn
	(pstore_a<3>(*pstorep), grid_a<3>(*gridp), pts);
}