/* ************************************************************************** */
/*  free.c — tcache fast path, O(1) slab find, large-block cache              */
/* ************************************************************************** */

#include "sea_malloc.h"

static void free_slab_block(t_slab *slab, void *ptr, int type, int class_idx)
{
  size_t      offset;
  int         block_idx;
  int         bitmap_idx;
  int         bit_pos;

  offset = (char *)ptr - ((char *)slab + sizeof(t_slab));
  block_idx = offset / slab->block_size;

  // which int and which bit in that int?
  bitmap_idx = block_idx / 64;
  bit_pos = block_idx % 64;

  slab->bitmap[bitmap_idx] &= ~(1ULL << bit_pos);
  slab->free_count++;

  if (slab->free_count == slab->total_blocks)
    {
      if (slab->prev)
        slab->prev->next = slab->next;
      else
        {
          if (type == 0) g_heap.tiny[class_idx] = slab->next;
          else           g_heap.small[class_idx] = slab->next;
        }
      if (slab->next)
        slab->next->prev = slab->prev;

      munmap(slab->map_base, slab->map_len);
    }
}

static bool free_large(t_slab *slab)
{
  // Unlink from active list
  if (slab->prev)
    slab->prev->next = slab->next;
  else
    g_heap.large = slab->next;
  if (slab->next)
    slab->next->prev = slab->prev;

  // CACHING LOGIC: keep hot large blocks mapped, bounded by count AND bytes
  if (g_heap.cache_count < CACHE_SIZE
      && g_heap.cache_bytes + slab->map_len <= LARGE_CACHE_MAX)
    {
      slab->prev = NULL;
      // Add to cache list head
      slab->next = g_heap.cache_large;
      if (g_heap.cache_large)
        g_heap.cache_large->prev = slab;
      g_heap.cache_large = slab;
      g_heap.cache_count++;
      g_heap.cache_bytes += slab->map_len;
    }
  else
    {
      munmap(slab->map_base, slab->map_len);
    }
  return (true);
}

__attribute__((visibility("default")))
void sea_free(void *ptr)
{
  t_slab  *slab;
  int     type = -1;
  int     class_idx = 0;
  int     bin;

  if (!ptr)
    return;

  /* O(1) slab lookup via zone-aligned mask (no list walk) */
  slab = fast_find_slab(ptr, &type, &class_idx);
  if (!slab)
    return;

  if (type == 2)
    {
      pthread_mutex_lock(&g_malloc_mutex);
      free_large(slab);
      pthread_mutex_unlock(&g_malloc_mutex);
      return;
    }

  /* tcache fast path: no mutex (inlined) */
  bin = (type == 0) ? class_idx : (MAX_TINY_CLASSES + class_idx);
  if (g_tcache_counts[bin] < TCACHE_DEPTH)
    {
      *(void **)ptr = g_tcache_bins[bin];
      g_tcache_bins[bin] = ptr;
      g_tcache_counts[bin]++;
      return;
    }

  pthread_mutex_lock(&g_malloc_mutex);
  free_slab_block(slab, ptr, type, class_idx);
  pthread_mutex_unlock(&g_malloc_mutex);
}
