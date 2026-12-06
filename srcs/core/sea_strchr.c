/* ************************************************************************** */
/*  sea_strchr.c — SSE2 baseline / AVX2 via target_clones                      */
/* ************************************************************************** */

#include "sea_core.h"

#ifdef __AVX2__
# define SEA_VEC 32
#else
# define SEA_VEC 16
#endif

__attribute__((target_clones("avx2", "default")))
char	*sea_strchr(const char *s, int c)
{
	const char		*p = s;
	unsigned int	mc;
	unsigned int	mz;
	int				i;
	unsigned char	uc = (unsigned char)c;

	while ((uintptr_t)p & (SEA_VEC - 1))
	{
		if (*p == uc)
			return ((char *)p);
		if (*p == '\0')
			return (NULL);
		p++;
	}
#ifdef __AVX2__
	{
		const __m256i	*v = (const __m256i *)p;
		__m256i			vc = _mm256_set1_epi8((char)uc);
		__m256i			z = _mm256_setzero_si256();

		while (1)
		{
			mc = (unsigned int)_mm256_movemask_epi8(
				_mm256_cmpeq_epi8(_mm256_load_si256(v), vc));
			mz = (unsigned int)_mm256_movemask_epi8(
				_mm256_cmpeq_epi8(_mm256_load_si256(v), z));
			if (mc | mz)
			{
				i = __builtin_ctz(mc | mz);
				if (((mz >> i) & 1) && !((mc >> i) & 1))
					return (uc == 0 ? (char *)v + i : NULL);
				return ((char *)v + i);
			}
			v++;
		}
	}
#else
	{
		const __m128i	*v = (const __m128i *)p;
		__m128i			vc = _mm_set1_epi8((char)uc);
		__m128i			z = _mm_setzero_si128();

		while (1)
		{
			mc = (unsigned int)_mm_movemask_epi8(
				_mm_cmpeq_epi8(_mm_load_si128(v), vc));
			mz = (unsigned int)_mm_movemask_epi8(
				_mm_cmpeq_epi8(_mm_load_si128(v), z));
			if (mc | mz)
			{
				i = __builtin_ctz(mc | mz);
				if (((mz >> i) & 1) && !((mc >> i) & 1))
					return (uc == 0 ? (char *)v + i : NULL);
				return ((char *)v + i);
			}
			v++;
		}
	}
#endif
}
