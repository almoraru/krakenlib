#ifndef MALLOC_H
#define MALLOC_H

#include <fcntl.h>
#include "sea_core.h"
#include "sea_printf.h"
#include <unistd.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <stdlib.h>
#include <stdbool.h>
#include <stddef.h>
#include <limits.h>
#include <sys/mman.h>
#include <stdint.h>
#include <pthread.h>

# define PAGE_SIZE       4096

# define TINY_BLOCK_MAX  128
# define TINY_ZONE_SIZE  16384

# define SMALL_BLOCK_MAX 8192
# define SMALL_ZONE_SIZE (4 * 1024 * 1024)

/* Zones are aligned to SMALL_ZONE_SIZE so a pointer can be mapped back to
** its slab with a single mask — O(1) free instead of a list walk. */
# define ZONE_ALIGN      SMALL_ZONE_SIZE

# define MIN_ALIGNMENT   16

# define MAX_TINY_CLASSES (TINY_BLOCK_MAX / MIN_ALIGNMENT)
# define MAX_SMALL_CLASSES (SMALL_BLOCK_MAX / MIN_ALIGNMENT)

# define CACHE_SIZE 256
# define LARGE_CACHE_MAX (64u * 1024 * 1024) /* byte budget for cached large blocks */

# define SLAB_MAGIC 0x4B52414B454E5A01ULL /* "KRAKENZ" */

/* Per-thread free-block cache (tcache): absorbs the common
** alloc/free-same-size pattern without touching the global mutex. */
# define TCACHE_BINS  (MAX_TINY_CLASSES + MAX_SMALL_CLASSES)
# define TCACHE_DEPTH 8

//This structure sits at the VERY BEGINNING of every mmap'd zone (N or M bytes).
typedef struct	s_slab
{
    struct s_slab *next;
    struct s_slab *prev;

    size_t block_size;
    size_t total_blocks;
    size_t free_count;

    uint64_t bitmap[16];

    uint64_t magic;        /* SLAB_MAGIC when initialized            */
    size_t   zone_size;    /* TINY_ZONE_SIZE / SMALL_ZONE_SIZE       */
    void     *map_base;    /* original mmap base (for munmap)        */
    size_t   map_len;      /* original mmap length                   */
}	t_slab;


typedef struct s_heap
{
    t_slab *tiny[MAX_TINY_CLASSES];
    t_slab *small[MAX_SMALL_CLASSES];
    t_slab *large;
    t_slab *cache_large;
    size_t cache_count;
    size_t cache_bytes;
}	t_heap;


extern t_heap g_heap;
extern pthread_mutex_t g_malloc_mutex;


void	*sea_malloc(size_t size);
void	sea_free(void *ptr);
void	*sea_realloc(void *ptr, size_t size);
void	*sea_calloc(size_t count, size_t size);

void	show_alloc_mem(void);
void	show_alloc_mem_ex(void *ptr);
t_slab	*find_slab_by_ptr(void *ptr, int *type_out);

/* tcache (thread-local) — internal, used by sea_malloc/sea_free */
void	*tcache_get(int bin);
int	tcache_put(int bin, void *ptr); /* returns 1 if cached */
t_slab	*fast_find_slab(void *ptr, int *type_out, int *class_out);
int	tcache_bin_for(size_t size);

extern __thread void	*g_tcache_bins[TCACHE_BINS];
extern __thread unsigned char	g_tcache_counts[TCACHE_BINS];

#endif
