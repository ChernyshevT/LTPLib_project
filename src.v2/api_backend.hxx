#ifndef _API_BACKEND_H
#define _API_BACKEND_H

#define API_V "API2026-TEST"

#if __BYTE_ORDER__ != __ORDER_LITTLE_ENDIAN__
#	error "This code requires little-endian architecture."
#endif

#if defined(_WIN32) || defined(_WIN64)
#	define LIB_EXPORT __declspec(dllexport)
#else
#	define LIB_EXPORT __attribute__ ((visibility ("default")))
#endif

#include "typedefs.h"

/* RETURN VALUES **************************************************************/
enum ERR_CODE : u32 {
	SUCCESS          = 0x0000,
	INVALID_SEQ      = 0x0001,
	INJECT_ERR       = 0x0002,
	PPOST_ERR        = 0x0004,
	PPUSH_ERR        = 0x0008,
	ORDER_ERR        = 0x0010,
	MCSIM_ERR        = 0x0020,
	PTOVERFLOW       = 0x0040,
	PTOUTOFRANGE     = 0x0080,
	PTMAXPROBABILITY = 0x0100,
	PTMAXENERGY      = 0x0200,
	PTINVALIDVALUE   = 0x0400,
	MEMORY_ERR       = 0x0800,
};

struct req_t {
	void *src;
	u64   size;
	
	template<typename tp>
	inline
	req_t (tp* _src, u64 _size) {
		src  = (void*)_src;
		size = _size*sizeof(tp);
	}
	
	inline
	req_t (void* _src, u64 _size) {
		src  = _src;
		size = _size;
	}
};

struct req_pair {
	void  **pptr;
	req_t   req;
};

u32 malloc_list(std::initializer_list<req_pair> list) noexcept;

void free_list(std::initializer_list<void**> list) noexcept;

#endif /* _API_BACKEND_H */
