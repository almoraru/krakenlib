/* ************************************************************************** */
/*  sea_memset.c — SSE2 baseline / AVX2 via target_clones, aligned stores,     */
/*  64-bit small path, overlap tail                                           */
/* ************************************************************************** */

#include "sea_core.h"

#ifdef __AVX2__
# define SEA_VEC 32
#else
# define SEA_VEC 16
#endif

__attribute__((target_clones("avx2", "default")))
void	*sea_memset(void *s, int c, size_t n)
{
	unsigned char	*p = (unsigned char *)s;
	unsigned char	b = (unsigned char)c;
	size_t			total = n;
	uint64_t		w;

	if (n < 16)
	{
		while (n--)
			*p++ = b;
		return (s);
	}
	if (n < 32)
	{
		w = (uint64_t)b * 0x0101010101010101ULL;
		memcpy(p, &w, 8);
		memcpy(p + 8, &w, 8);
		memcpy(p + n - 16, &w, 8);
		memcpy(p + n - 8, &w, 8);
		return (s);
	}
	while (n && ((uintptr_t)p & (SEA_VEC - 1)))
	{
		*p++ = b;
		n--;
	}
#ifdef __AVX2__
	{
		__m256i			v = _mm256_set1_epi8((char)b);
		__m256i			*vp = (__m256i *)p;

		while (n >= 128)
		{
			_mm256_store_si256(vp + 0, v);
			_mm256_store_si256(vp + 1, v);
			_mm256_store_si256(vp + 2, v);
			_mm256_store_si256(vp + 3, v);
			vp += 4;
			n -= 128;
		}
		while (n >= 32)
		{
			_mm256_store_si256(vp++, v);
			n -= 32;
		}
		if (n)
			_mm256_storeu_si256((__m256i *)((unsigned char *)s + total - 32), v);
	}
#else
	{
		__m128i			v = _mm_set1_epi8((char)b);
		__m128i			*vp = (__m128i *)p;

		while (n >= 64)
		{
			_mm_store_si128(vp + 0, v);
			_mm_store_si128(vp + 1, v);
			_mm_store_si128(vp + 2, v);
			_mm_store_si128(vp + 3, v);
			vp += 4;
			n -= 64;
		}
		while (n >= 16)
		{
			_mm_store_si128(vp++, v);
			n -= 16;
		}
		if (n)
			_mm_storeu_si128((__m128i *)((unsigned char *)s + total - 16), v);
	}
#endif
	return (s);
}
