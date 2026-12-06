/* ************************************************************************** */
/*  sea_memcpy.c — portable entry point, forwards to the SIMD implementation   */
/* ************************************************************************** */

#include "sea_core.h"

void	*sea_memcpy(void *dest, const void *src, size_t n)
{
	return (sea_memcpy_fast(dest, src, n));
}
