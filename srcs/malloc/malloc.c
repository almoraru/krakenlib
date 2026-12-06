/* ************************************************************************** */
/*  malloc.c — slab allocator: tcache fast path, zone-aligned slabs, bitmap   */
/* ************************************************************************** */

#include "sea_malloc.h"

t_heap g_heap = {0};

pthread_mutex_t g_malloc_mutex = PTHREAD_MUTEX_INITIALIZER;

static inline int get_class_index(size_t size)
{
  if (size == 0)
    return (0);
  // Size 1-16 -> index 0 | size 17-32 -> index 1 etc.
  return ((size - 1) / MIN_ALIGNMENT);
}

static t_slab *init_new_slab(int type, int class_index, size_t block_size)
{
  t_slab *slab;
  t_slab *base;
  size_t zone_size;
  size_t available_bytes;
  t_slab **head;

  if (type == 0)// TINY
    {
      zone_size = TINY_ZONE_SIZE;
      head = &g_heap.tiny[class_index];
    }
 else // SMALL
   {
     zone_size = SMALL_ZONE_SIZE;
     head = &g_heap.small[class_index];
   }

  /* Over-allocate and align to ZONE_ALIGN so any block pointer can be
  ** mapped back to its slab with a single mask. Pages are lazy, the
  ** alignment slack costs nothing until touched. */
  base = mmap(NULL, zone_size + ZONE_ALIGN, PROT_READ | PROT_WRITE,
              MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
  if (base == MAP_FAILED)
    return (NULL);
  slab = (t_slab *)(((uintptr_t)base + ZONE_ALIGN - 1) & ~(uintptr_t)(ZONE_ALIGN - 1));

  slab->block_size = block_size;
  available_bytes = zone_size - sizeof(t_slab);
  slab->total_blocks = available_bytes / block_size;

  if (slab->total_blocks > 1024)
    slab->total_blocks = 1024;

  slab->free_count = slab->total_blocks;
  slab->prev = NULL;
  slab->magic = SLAB_MAGIC;
  slab->zone_size = zone_size;
  slab->map_base = base;
  slab->map_len = zone_size + ZONE_ALIGN;

  // Insert to the front of Global Heap
  slab->next = *head;
  if (*head)
    (*head)->prev = slab;
  *head = slab;

  return (slab);
}

static void *alloc_from_slab(t_slab *slab)
{
  int i;
  uint64_t inverted;
  int bit_pos;
  size_t global_pos;

  for (i = 0; i < 16; i++)
    {
      // UINT64_MAX -> ALL BITS ARE (1)
      if (slab->bitmap[i] != UINT64_MAX)
        {
          // Invert to find first (0)
          inverted = ~slab->bitmap[i];
          // __builtin_ffsll: Built-in CPU instruction to find index of first set bit
          bit_pos = __builtin_ffsll(inverted) - 1; // 0 - 63

          // Mark bit as used (1)
          slab->bitmap[i] |= (1ULL << bit_pos);
          slab->free_count--;

          //Adress = slab_start + header_size + (block_index * block_size)
          global_pos =  (i * 64) + bit_pos;

          return ((void *) ((char *)slab +
                            sizeof(t_slab) + (global_pos * slab->block_size)));
        }
    }
  return (NULL);
}

static void *allocate_tiny_small(size_t size, int type)
  {
    int class_idx;
    size_t aligned_size;
    t_slab *slab;

    class_idx = get_class_index(size);

    // get true block size. Example: 17 -> aligned to 32
    aligned_size = (class_idx + 1) * MIN_ALIGNMENT;

    if (type == 0)
      slab = g_heap.tiny[class_idx];
    else
      slab = g_heap.small[class_idx];

    while (slab)
      {
        if (slab->free_count > 0)
          return (alloc_from_slab(slab));
        slab = slab->next;
      }

    // in case of not enough space -> create new zone
    if (!(slab = init_new_slab(type, class_idx, aligned_size)))
      {
        sea_printf("Failed to allocate new zone\n");
        return (NULL);
      }

    return (alloc_from_slab(slab));
}

static void *allocate_large(size_t size)
{
  t_slab	*slab;
  t_slab	*cache;
  size_t	total_size;

  cache = g_heap.cache_large;
  while (cache)
    {
      if (cache->block_size >= size)
        {
          // Found a suitable cached block! Unlink it from cache
          if (cache->prev)
            cache->prev->next = cache->next;
          else
            g_heap.cache_large = cache->next;
          if (cache->next)
            cache->next->prev = cache->prev;
          g_heap.cache_count--;
          g_heap.cache_bytes -= cache->map_len;
          // Add to active large list
          cache->next = g_heap.large;
          cache->prev = NULL;
          if (g_heap.large)
            g_heap.large->prev = cache;
          g_heap.large = cache;
          return ((void *)(cache + 1));
        }
      cache = cache->next;
    }

  total_size = size + sizeof(t_slab);

  total_size = (total_size + (PAGE_SIZE - 1)) & ~(PAGE_SIZE - 1);

  /* Page-aligned exact-size mapping: the slab header sits right before
  ** the returned pointer, so free can find it with ptr - sizeof(t_slab). */
  slab = mmap(NULL, total_size, PROT_READ | PROT_WRITE,
              MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
  if (slab == MAP_FAILED)
    {
      sea_printf("Failed to allocate large block");
      return (NULL);
    }
  slab->map_base = slab;
  slab->map_len = total_size;

    slab->block_size = size;
    slab->total_blocks = 1;
    slab->free_count = 0;
    slab->magic = SLAB_MAGIC;
    slab->zone_size = 0;

    slab->next = g_heap.large;
    slab->prev = NULL;
    if (g_heap.large)
      g_heap.large->prev = slab;
    g_heap.large = slab;

    // return the pointer right after header
    return ((void *)(slab + 1));
}

__attribute__((visibility("default")))
void *sea_malloc(size_t size)
{
  void *ptr;
  int bin;

  if (size == 0)
    return (NULL);

  /* tcache fast path: no mutex, no slab walk (inlined) */
  if (size <= SMALL_BLOCK_MAX)
    {
      bin = (size <= TINY_BLOCK_MAX) ? (int)((size - 1) / MIN_ALIGNMENT)
                                     : (int)(MAX_TINY_CLASSES + (size - 1) / MIN_ALIGNMENT);
      if (g_tcache_counts[bin])
        {
          ptr = g_tcache_bins[bin];
          g_tcache_bins[bin] = *(void **)ptr;
          g_tcache_counts[bin]--;
          return (ptr);
        }
    }

  pthread_mutex_lock(&g_malloc_mutex);

  if (size <= TINY_BLOCK_MAX)
    ptr = allocate_tiny_small(size, 0); // 0 = TINY
  else if (size <= SMALL_BLOCK_MAX)
    ptr = allocate_tiny_small(size, 1); // 1 = SMALL
  else
    ptr = allocate_large(size); // LARGE

  pthread_mutex_unlock(&g_malloc_mutex);
  return (ptr);
}
