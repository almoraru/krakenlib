/* ************************************************************************** */
/*  sea_strncmp.c — SSE2 baseline / AVX2 via target_clones, 4x unrolled,       */
/*  bitwise first-diff location                                               */
/* ************************************************************************** */

#include "sea_core.h"

#ifdef __AVX2__
# define SEA_VEC 32
# define SEA_ALL 0xFFFFFFFFu
# define SNCMP_BLOCK(k) do { \
	mask_eq = (unsigned int)_mm256_movemask_epi8(_mm256_cmpeq_epi8( \
		_mm256_load_si256(v1 + k), _mm256_load_si256(v2 + k))); \
	mask_zero = (unsigned int)_mm256_movemask_epi8( \
		_mm256_cmpeq_epi8(_mm256_load_si256(v1 + k), zero)); \
	m = (~mask_eq | mask_zero) & SEA_ALL; \
	if (m) { \
		i = __builtin_ctz(m); \
		if ((size_t)i >= n) return (0); \
		return (((const unsigned char *)(v1 + k))[i] \
			- ((const unsigned char *)(v2 + k))[i]); \
	} \
} while (0)
#else
# define SEA_VEC 16
# define SEA_ALL 0xFFFFu
# define SNCMP_BLOCK(k) do { \
	mask_eq = (unsigned int)_mm_movemask_epi8(_mm_cmpeq_epi8( \
		_mm_load_si128(v1 + k), _mm_load_si128(v2 + k))); \
	mask_zero = (unsigned int)_mm_movemask_epi8( \
		_mm_cmpeq_epi8(_mm_load_si128(v1 + k), zero)); \
	m = (~mask_eq | mask_zero) & SEA_ALL; \
	if (m) { \
		i = __builtin_ctz(m); \
		if ((size_t)i >= n) return (0); \
		return (((const unsigned char *)(v1 + k))[i] \
			- ((const unsigned char *)(v2 + k))[i]); \
	} \
} while (0)
#endif

__attribute__((target_clones("avx2", "default")))
int	sea_strncmp(const char *s1, const char *s2, size_t n)
{
	const unsigned char	*p1 = (const unsigned char *)s1;
	const unsigned char	*p2 = (const unsigned char *)s2;
	unsigned int		mask_eq;
	unsigned int		mask_zero;
	unsigned int		m;
	int					i;

	if (n == 0)
		return (0);
	while (n > 0 && (uintptr_t)p1 & (SEA_VEC - 1))
	{
		if (*p1 != *p2 || *p1 == '\0')
			return (*p1 - *p2);
		p1++;
		p2++;
		n--;
	}
#ifdef __AVX2__
	{
		const __m256i	*v1 = (const __m256i *)p1;
		const __m256i	*v2 = (const __m256i *)p2;
		__m256i			zero = _mm256_setzero_si256();

		while (n >= 128)
		{
			SNCMP_BLOCK(0);
			SNCMP_BLOCK(1);
			SNCMP_BLOCK(2);
			SNCMP_BLOCK(3);
			v1 += 4;
			v2 += 4;
			n -= 128;
		}
		while (n >= 32)
		{
			SNCMP_BLOCK(0);
			v1++;
			v2++;
			n -= 32;
		}
	}
#else
	{
		const __m128i	*v1 = (const __m128i *)p1;
		const __m128i	*v2 = (const __m128i *)p2;
		__m128i			zero = _mm_setzero_si128();

		while (n >= 64)
		{
			SNCMP_BLOCK(0);
			SNCMP_BLOCK(1);
			SNCMP_BLOCK(2);
			SNCMP_BLOCK(3);
			v1 += 4;
			v2 += 4;
			n -= 64;
		}
		while (n >= 16)
		{
			SNCMP_BLOCK(0);
			v1++;
			v2++;
			n -= 16;
		}
	}
#endif
	while (n-- > 0)
	{
		if (*p1 != *p2 || *p1 == '\0')
			return (*p1 - *p2);
		p1++;
		p2++;
	}
	return (0);
}
