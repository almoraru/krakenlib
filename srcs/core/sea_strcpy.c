/* ************************************************************************** */
/*  sea_strcpy.c — SIMD strlen + SIMD copy                                     */
/* ************************************************************************** */

#include "sea_core.h"

char	*sea_strcpy(char *dest, const char *src)
{
	size_t len = sea_strlen(src) + 1;

	return (sea_memcpy_fast(dest, src, len));
}
