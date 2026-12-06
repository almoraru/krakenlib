/* ************************************************************************** */
/*  sea_hash.c — FNV-1a hash (32/64-bit), fast non-cryptographic                */
/* ************************************************************************** */

#include "sea_core.h"

uint32_t	sea_fnv1a_32(const void *data, size_t len)
{
	const unsigned char	*p = (const unsigned char *)data;
	uint32_t			hash = 2166136261u;

	while (len--)
	{
		hash ^= *p++;
		hash *= 16777619u;
	}
	return (hash);
}

uint64_t	sea_fnv1a_64(const void *data, size_t len)
{
	const unsigned char	*p = (const unsigned char *)data;
	uint64_t			hash = 14695981039346656037ULL;

	while (len--)
	{
		hash ^= *p++;
		hash *= 1099511628211ULL;
	}
	return (hash);
}
