/* ************************************************************************** */
/*  sea_bits.c — bit twiddling helpers built on compiler intrinsics              */
/* ************************************************************************** */

#include "sea_core.h"

int	sea_popcount(uint64_t v)
{
	return (__builtin_popcountll(v));
}

int	sea_clz64(uint64_t v)
{
	return (v ? __builtin_clzll(v) : 64);
}

int	sea_ctz64(uint64_t v)
{
	return (v ? __builtin_ctzll(v) : 64);
}

uint16_t	sea_bswap16(uint16_t v)
{
	return (__builtin_bswap16(v));
}

uint32_t	sea_bswap32(uint32_t v)
{
	return (__builtin_bswap32(v));
}

uint64_t	sea_bswap64(uint64_t v)
{
	return (__builtin_bswap64(v));
}
