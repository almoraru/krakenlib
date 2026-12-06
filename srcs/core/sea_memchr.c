/* ************************************************************************** */
/*  sea_memchr.c — SSE2 baseline / AVX2 via target_clones                      */
/* ************************************************************************** */

#include "sea_core.h"

#ifdef __AVX2__
# define SEA_VEC 32
#else
# define SEA_VEC 16
#endif

__attribute__((target_clones("avx2", "default")))
void	*sea_memchr(const void *s, int c, size_t n)
{
	const unsigned char	*src = (const unsigned char *)s;
	unsigned char		ch = (unsigned char)c;
	unsigned int		mask;

	while (n > 0 && ((uintptr_t)src & (SEA_VEC - 1)))
	{
		if (*src == ch)
			return ((void *)src);
		src++;
		n--;
	}
	if (n < SEA_VEC)
		goto tail;
#ifdef __AVX2__
	{
		const __m256i	*v = (const __m256i *)src;
		__m256i			target = _mm256_set1_epi8((char)ch);

		while (n >= 32)
		{
			mask = (unsigned int)_mm256_movemask_epi8(
				_mm256_cmpeq_epi8(_mm256_load_si256(v), target));
			if (mask)
				return ((void *)((const unsigned char *)v + __builtin_ctz(mask)));
			v++;
			n -= 32;
		}
		src = (const unsigned char *)v;
	}
#else
	{
		const __m128i	*v = (const __m128i *)src;
		__m128i			target = _mm_set1_epi8((char)ch);

		while (n >= 16)
		{
			mask = (unsigned int)_mm_movemask_epi8(
				_mm_cmpeq_epi8(_mm_load_si128(v), target));
			if (mask)
				return ((void *)((const unsigned char *)v + __builtin_ctz(mask)));
			v++;
			n -= 16;
		}
		src = (const unsigned char *)v;
	}
#endif
tail:
	while (n-- > 0)
	{
		if (*src == ch)
			return ((void *)src);
		src++;
	}
	return (NULL);
}
