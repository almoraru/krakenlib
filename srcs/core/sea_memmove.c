/* ************************************************************************** */
/*  sea_memmove.c — non-overlapping ranges go to the SIMD copy; overlapping    */
/*  ranges copy in 64-bit chunks in the safe direction                         */
/* ************************************************************************** */

#include "sea_core.h"

void	*sea_memmove(void *dest, const void *src, size_t n)
{
	unsigned char		*d = (unsigned char *)dest;
	const unsigned char	*s = (const unsigned char *)src;

	if (d == s || n == 0)
		return (dest);
	if ((uintptr_t)d + n <= (uintptr_t)s ||
		(uintptr_t)s + n <= (uintptr_t)d)
		return (sea_memcpy_fast(dest, src, n));
	if (d > s)
	{
		while (n >= 8)
		{
			n -= 8;
			memcpy(d + n, s + n, 8);
		}
		while (n--)
			d[n] = s[n];
	}
	else
	{
		while (n >= 8)
		{
			memcpy(d, s, 8);
			d += 8;
			s += 8;
			n -= 8;
		}
		while (n--)
			*d++ = *s++;
	}
	return (dest);
}
