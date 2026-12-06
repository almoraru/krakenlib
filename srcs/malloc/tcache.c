/* ************************************************************************** */
/*  tcache.c — thread-local free-block cache: malloc/free hot path            */
/* ************************************************************************** */

#include "sea_malloc.h"

__thread void	*g_tcache_bins[TCACHE_BINS];
__thread unsigned char	g_tcache_counts[TCACHE_BINS];

void	*tcache_get(int bin)
{
	void	*ptr;

	if (bin < 0 || bin >= TCACHE_BINS || g_tcache_counts[bin] == 0)
		return (NULL);
	ptr = g_tcache_bins[bin];
	g_tcache_bins[bin] = *(void **)ptr;
	g_tcache_counts[bin]--;
	return (ptr);
}

int	tcache_put(int bin, void *ptr)
{
	if (bin < 0 || bin >= TCACHE_BINS || g_tcache_counts[bin] >= TCACHE_DEPTH)
		return (0);
	*(void **)ptr = g_tcache_bins[bin];
	g_tcache_bins[bin] = ptr;
	g_tcache_counts[bin]++;
	return (1);
}

/* Map an allocation size to its tcache bin, or -1 for large/out of range. */
int	tcache_bin_for(size_t size)
{
	int	class_idx;

	if (size == 0 || size > SMALL_BLOCK_MAX)
		return (-1);
	class_idx = ((size - 1) / MIN_ALIGNMENT);
	if (size <= TINY_BLOCK_MAX)
		return (class_idx);
	return (MAX_TINY_CLASSES + class_idx);
}
