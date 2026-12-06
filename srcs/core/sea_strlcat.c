/* ************************************************************************** */
/*  sea_strlcat.c — bounded strlen + SIMD copy, libc semantics                 */
/* ************************************************************************** */

#include "sea_core.h"

size_t	sea_strlcat(char *dst, const char *src, size_t size)
{
	size_t dst_len = 0;
	size_t src_len = sea_strlen(src);

	while (dst[dst_len] && dst_len < size)
		dst_len++;
	if (dst_len >= size)
		return (size + src_len);
	{
		size_t room = size - dst_len - 1;
		size_t copy = (src_len < room) ? src_len : room;

		sea_memcpy_fast(dst + dst_len, src, copy);
		dst[dst_len + copy] = '\0';
	}
	return (dst_len + src_len);
}
