/* ************************************************************************** */
/*  sea_strncpy.c — SIMD copy + SIMD zero pad, libc semantics                  */
/* ************************************************************************** */

#include "sea_core.h"

char	*sea_strncpy(char *dest, const char *src, size_t dsize)
{
	size_t len = sea_strlen(src);
	size_t copy = (len < dsize) ? len : dsize;

	if (copy)
		sea_memcpy_fast(dest, src, copy);
	if (copy < dsize)
		sea_memset(dest + copy, 0, dsize - copy);
	return (dest);
}
