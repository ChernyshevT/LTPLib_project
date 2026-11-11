#include <cstdio>
#include <cstring>
#include "typedefs.h"
#include "api_backend.hxx"

u32 malloc_list(std::initializer_list<req_pair> list) noexcept {
	for (auto &[pptr, req] : list) {
		if (req.size) {
			*pptr = malloc(req.size);
			if (pptr == nullptr) {
				return ERR_CODE::MEMORY_ERR;
			}
		} else {
			*pptr = nullptr;
			continue;
		}
		if (req.src) {
			memcpy(*pptr, req.src, req.size);
		} else {
			memset(*pptr, 0, req.size);
		}
	}
	return 0;
}

void free_list(std::initializer_list<void**> list) noexcept {
	for (auto &pptr : list) {
		if (*pptr) {
			free(*pptr); *pptr = nullptr;
		}
	}
}
