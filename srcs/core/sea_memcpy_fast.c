/* ************************************************************************** */
/*  sea_memcpy_fast.c — SSE2 baseline / AVX2 via target_clones, 64-bit small   */
/*  path, overlap tail, non-temporal stores for very large buffers            */
/* ************************************************************************** */

#include "sea_core.h"

#define NT_THRESHOLD (32u << 20) /* 32 MB: beyond any L3 slice */
#define REP_THRESHOLD 2048       /* rep movsb wins in this band */
#define REP_MAX (256u * 1024)  /* above this the AVX2 loop wins again */

#ifdef __AVX2__
# define SEA_VEC 32
#else
# define SEA_VEC 16
#endif

__attribute__((target_clones("avx2", "default")))
void	*sea_memcpy_fast(void *dest, const void *src, size_t n)
{
	unsigned char		*d = (unsigned char *)dest;
	const unsigned char	*s = (const unsigned char *)src;
	unsigned char		*d0 = d;
	const unsigned char	*s0 = s;
	size_t		done;

	if (n < 8)
	{
		while (n--)
			*d++ = *s++;
		return (dest);
	}
	if (n < 16)
	{
		uint64_t a, b;
		memcpy(&a, s, 8);
		memcpy(&b, s + n - 8, 8);
		memcpy(d, &a, 8);
		memcpy(d + n - 8, &b, 8);
		return (dest);
	}
#ifdef __AVX2__
	if (n >= REP_THRESHOLD && n < REP_MAX)
	{
		/* rep movsb: fastest large-copy path on modern x86 (ERMS) */
		__asm__ volatile ("rep movsb"
			: "+D" (d), "+S" (s), "+c" (n)
			:
			: "memory");
		return (dest);
	}
	if (n >= NT_THRESHOLD && (((uintptr_t)d & 31) == 0))
	{
		__m256i *dv = (__m256i *)d;
		const __m256i *sv = (const __m256i *)s;
		while (n >= 128)
		{
			_mm256_stream_si256(dv + 0, _mm256_loadu_si256(sv + 0));
			_mm256_stream_si256(dv + 1, _mm256_loadu_si256(sv + 1));
			_mm256_stream_si256(dv + 2, _mm256_loadu_si256(sv + 2));
			_mm256_stream_si256(dv + 3, _mm256_loadu_si256(sv + 3));
			sv += 4;
			dv += 4;
			n -= 128;
		}
		_mm_sfence();
		d = (unsigned char *)dv;
		s = (const unsigned char *)sv;
	}
	else
	{
		__m256i *dv = (__m256i *)d;
		const __m256i *sv = (const __m256i *)s;
		while (n >= 128)
		{
			_mm256_storeu_si256(dv + 0, _mm256_loadu_si256(sv + 0));
			_mm256_storeu_si256(dv + 1, _mm256_loadu_si256(sv + 1));
			_mm256_storeu_si256(dv + 2, _mm256_loadu_si256(sv + 2));
			_mm256_storeu_si256(dv + 3, _mm256_loadu_si256(sv + 3));
			sv += 4;
			dv += 4;
			n -= 128;
		}
		d = (unsigned char *)dv;
		s = (const unsigned char *)sv;
		if (n >= 64)
		{
			_mm256_storeu_si256((__m256i *)d, _mm256_loadu_si256((const __m256i *)s));
			_mm256_storeu_si256((__m256i *)(d + 32),
				_mm256_loadu_si256((const __m256i *)(s + 32)));
			d += 64;
			s += 64;
			n -= 64;
		}
		if (n >= 32)
		{
			_mm256_storeu_si256((__m256i *)d, _mm256_loadu_si256((const __m256i *)s));
			d += 32;
			s += 32;
			n -= 32;
		}
		if (n >= 16)
		{
			_mm_storeu_si128((__m128i *)d, _mm_loadu_si128((const __m128i *)s));
			d += 16;
			s += 16;
			n -= 16;
		}
	}
	if (n)
	{
		done = (size_t)(d - d0);
		if (done + n >= 32)
			_mm256_storeu_si256((__m256i *)(d0 + done + n - 32),
				_mm256_loadu_si256((const __m256i *)(s0 + done + n - 32)));
		else
			_mm_storeu_si128((__m128i *)(d0 + done + n - 16),
				_mm_loadu_si128((const __m128i *)(s0 + done + n - 16)));
	}
#else
	if (n >= REP_THRESHOLD && n < REP_MAX)
	{
		__asm__ volatile ("rep movsb"
			: "+D" (d), "+S" (s), "+c" (n)
			:
			: "memory");
		return (dest);
	}
	if (n >= NT_THRESHOLD && (((uintptr_t)d & 15) == 0))
	{
		__m128i *dv = (__m128i *)d;
		const __m128i *sv = (const __m128i *)s;
		while (n >= 64)
		{
			_mm_stream_si128(dv + 0, _mm_loadu_si128(sv + 0));
			_mm_stream_si128(dv + 1, _mm_loadu_si128(sv + 1));
			_mm_stream_si128(dv + 2, _mm_loadu_si128(sv + 2));
			_mm_stream_si128(dv + 3, _mm_loadu_si128(sv + 3));
			sv += 4;
			dv += 4;
			n -= 64;
		}
		_mm_sfence();
		d = (unsigned char *)dv;
		s = (const unsigned char *)sv;
	}
	else
	{
		__m128i *dv = (__m128i *)d;
		const __m128i *sv = (const __m128i *)s;
		while (n >= 64)
		{
			_mm_storeu_si128(dv + 0, _mm_loadu_si128(sv + 0));
			_mm_storeu_si128(dv + 1, _mm_loadu_si128(sv + 1));
			_mm_storeu_si128(dv + 2, _mm_loadu_si128(sv + 2));
			_mm_storeu_si128(dv + 3, _mm_loadu_si128(sv + 3));
			sv += 4;
			dv += 4;
			n -= 64;
		}
		d = (unsigned char *)dv;
		s = (const unsigned char *)sv;
		if (n >= 32)
		{
			_mm_storeu_si128((__m128i *)d, _mm_loadu_si128((const __m128i *)s));
			_mm_storeu_si128((__m128i *)(d + 16),
				_mm_loadu_si128((const __m128i *)(s + 16)));
			d += 32;
			s += 32;
			n -= 32;
		}
		if (n >= 16)
		{
			_mm_storeu_si128((__m128i *)d, _mm_loadu_si128((const __m128i *)s));
			d += 16;
			s += 16;
			n -= 16;
		}
	}
	if (n)
	{
		done = (size_t)(d - d0);
		_mm_storeu_si128((__m128i *)(d0 + done + n - 16),
			_mm_loadu_si128((const __m128i *)(s0 + done + n - 16)));
	}
#endif
	return (dest);
}
