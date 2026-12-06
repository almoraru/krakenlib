/* ************************************************************************** */
/*  sea_memcmp.c — SSE2 baseline / AVX2 via target_clones, 4x unrolled        */
/* ************************************************************************** */

#include "sea_core.h"

#ifdef __AVX2__
# define CMP_BLOCK(k) do { \
	mask = (unsigned int)_mm256_movemask_epi8(_mm256_cmpeq_epi8( \
		_mm256_loadu_si256(v1 + k), _mm256_loadu_si256(v2 + k))); \
	if (mask != 0xFFFFFFFFu) { \
		i = __builtin_ctz(~mask); \
		return (((const unsigned char *)(v1 + k))[i] \
			- ((const unsigned char *)(v2 + k))[i]); \
	} \
} while (0)
#else
# define CMP_BLOCK(k) do { \
	mask = (unsigned int)_mm_movemask_epi8(_mm_cmpeq_epi8( \
		_mm_loadu_si128(v1 + k), _mm_loadu_si128(v2 + k))); \
	if (mask != 0xFFFFu) { \
		i = __builtin_ctz(~mask & 0xFFFFu); \
		return (((const unsigned char *)(v1 + k))[i] \
			- ((const unsigned char *)(v2 + k))[i]); \
	} \
} while (0)
#endif

__attribute__((target_clones("avx2", "default")))
int	sea_memcmp(const void *s1, const void *s2, size_t n)
{
	const unsigned char	*p1 = (const unsigned char *)s1;
	const unsigned char	*p2 = (const unsigned char *)s2;
	unsigned int		mask;
	int					i;

	if (n < 16)
	{
		while (n--)
		{
			if (*p1 != *p2)
				return (*p1 - *p2);
			p1++;
			p2++;
		}
		return (0);
	}
#ifdef __AVX2__
	{
		const __m256i	*v1 = (const __m256i *)p1;
		const __m256i	*v2 = (const __m256i *)p2;

		while (n >= 128)
		{
			CMP_BLOCK(0);
			CMP_BLOCK(1);
			CMP_BLOCK(2);
			CMP_BLOCK(3);
			v1 += 4;
			v2 += 4;
			n -= 128;
		}
		while (n >= 32)
		{
			CMP_BLOCK(0);
			v1++;
			v2++;
			n -= 32;
		}
		p1 = (const unsigned char *)v1;
		p2 = (const unsigned char *)v2;
	}
#else
	{
		const __m128i	*v1 = (const __m128i *)p1;
		const __m128i	*v2 = (const __m128i *)p2;

		while (n >= 64)
		{
			CMP_BLOCK(0);
			CMP_BLOCK(1);
			CMP_BLOCK(2);
			CMP_BLOCK(3);
			v1 += 4;
			v2 += 4;
			n -= 64;
		}
		while (n >= 16)
		{
			CMP_BLOCK(0);
			v1++;
			v2++;
			n -= 16;
		}
		p1 = (const unsigned char *)v1;
		p2 = (const unsigned char *)v2;
	}
#endif
	while (n--)
	{
		if (*p1 != *p2)
			return (*p1 - *p2);
		p1++;
		p2++;
	}
	return (0);
}
