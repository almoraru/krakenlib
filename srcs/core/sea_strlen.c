/* ************************************************************************** */
/*  sea_strlen.c — SSE2 baseline / AVX2 via target_clones, 4x unrolled         */
/* ************************************************************************** */

#include "sea_core.h"

#ifdef __AVX2__
# define SEA_VEC 32
#else
# define SEA_VEC 16
#endif

__attribute__((target_clones("avx2", "default")))
size_t	sea_strlen(const char *s)
{
	const char	*p = s;
	unsigned int m;

	while ((uintptr_t)p & (SEA_VEC - 1))
	{
		if (*p == '\0')
			return ((size_t)(p - s));
		p++;
	}
#ifdef __AVX2__
	{
		const __m256i	*v = (const __m256i *)p;
		__m256i			z = _mm256_setzero_si256();

		while (1)
		{
			m = (unsigned int)_mm256_movemask_epi8(
				_mm256_cmpeq_epi8(_mm256_load_si256(v + 0), z));
			if (m)
				return ((size_t)((const char *)(v + 0) - s + __builtin_ctz(m)));
			m = (unsigned int)_mm256_movemask_epi8(
				_mm256_cmpeq_epi8(_mm256_load_si256(v + 1), z));
			if (m)
				return ((size_t)((const char *)(v + 1) - s + __builtin_ctz(m)));
			m = (unsigned int)_mm256_movemask_epi8(
				_mm256_cmpeq_epi8(_mm256_load_si256(v + 2), z));
			if (m)
				return ((size_t)((const char *)(v + 2) - s + __builtin_ctz(m)));
			m = (unsigned int)_mm256_movemask_epi8(
				_mm256_cmpeq_epi8(_mm256_load_si256(v + 3), z));
			if (m)
				return ((size_t)((const char *)(v + 3) - s + __builtin_ctz(m)));
			v += 4;
		}
	}
#else
	{
		const __m128i	*v = (const __m128i *)p;
		__m128i			z = _mm_setzero_si128();

		while (1)
		{
			m = (unsigned int)_mm_movemask_epi8(
				_mm_cmpeq_epi8(_mm_load_si128(v + 0), z));
			if (m)
				return ((size_t)((const char *)(v + 0) - s + __builtin_ctz(m)));
			m = (unsigned int)_mm_movemask_epi8(
				_mm_cmpeq_epi8(_mm_load_si128(v + 1), z));
			if (m)
				return ((size_t)((const char *)(v + 1) - s + __builtin_ctz(m)));
			m = (unsigned int)_mm_movemask_epi8(
				_mm_cmpeq_epi8(_mm_load_si128(v + 2), z));
			if (m)
				return ((size_t)((const char *)(v + 2) - s + __builtin_ctz(m)));
			m = (unsigned int)_mm_movemask_epi8(
				_mm_cmpeq_epi8(_mm_load_si128(v + 3), z));
			if (m)
				return ((size_t)((const char *)(v + 3) - s + __builtin_ctz(m)));
			v += 4;
		}
	}
#endif
}
