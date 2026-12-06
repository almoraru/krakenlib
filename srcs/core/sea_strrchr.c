/* ************************************************************************** */
/*  sea_strrchr.c — SIMD backward scan: tail bytes, then vectors from end,     */
/*  SSE2 baseline / AVX2 via target_clones                                    */
/* ************************************************************************** */

#include "sea_core.h"

#ifdef __AVX2__
# define SEA_VEC 32
#else
# define SEA_VEC 16
#endif

__attribute__((target_clones("avx2", "default")))
char	*sea_strrchr(const char *s, int c)
{
	const unsigned char	*p = (const unsigned char *)s;
	size_t				i;
	unsigned int		m;
	unsigned char		uc = (unsigned char)c;

	i = sea_strlen(s);
	if (uc == 0)
		return ((char *)(s + i));
	while (i & (SEA_VEC - 1))
	{
		i--;
		if (p[i] == uc)
			return ((char *)(p + i));
	}
#ifdef __AVX2__
	{
		const __m256i	*v = (const __m256i *)(p + i);
		__m256i			vc = _mm256_set1_epi8((char)uc);

		while (i)
		{
			v--;
			i -= 32;
			m = (unsigned int)_mm256_movemask_epi8(
				_mm256_cmpeq_epi8(_mm256_load_si256(v), vc));
			if (m)
				return ((char *)v + (31 - __builtin_clz(m)));
		}
	}
#else
	{
		const __m128i	*v = (const __m128i *)(p + i);
		__m128i			vc = _mm_set1_epi8((char)uc);

		while (i)
		{
			v--;
			i -= 16;
			m = (unsigned int)_mm_movemask_epi8(
				_mm_cmpeq_epi8(_mm_load_si128(v), vc));
			if (m)
				return ((char *)v + (31 - __builtin_clz(m)));
		}
	}
#endif
	return (NULL);
}
