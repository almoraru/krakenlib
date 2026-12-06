/* ************************************************************************** */
/*  utils.c — slab lookup: O(1) via zone-aligned mask, slow walk as fallback   */
/* ************************************************************************** */

#include "sea_malloc.h"

static int is_in_slab(t_slab *slab, void *ptr)
{
    void *start;
    void *end;

    start = (void *)((char *)slab + sizeof(t_slab));
    end = (void *)((char *)start + (slab->total_blocks * slab->block_size));

    return (ptr >= start && ptr < end);
}

/* Every zone (tiny/small/large) is ZONE_ALIGN-aligned, so masking a block
** pointer down to ZONE_ALIGN lands exactly on its slab header. */
t_slab *fast_find_slab(void *ptr, int *type_out, int *class_out)
{
  t_slab *slab;

  /* large blocks: header immediately precedes the data pointer */
  slab = (t_slab *)((char *)ptr - sizeof(t_slab));
  if (slab->magic == SLAB_MAGIC && slab->zone_size == 0
      && ptr == (char *)slab + sizeof(t_slab))
    {
      if (type_out)
        *type_out = 2;
      return (slab);
    }
  /* tiny/small zones: ZONE_ALIGN-aligned, single-mask lookup */
  slab = (t_slab *)((uintptr_t)ptr & ~(uintptr_t)(ZONE_ALIGN - 1));

  if (slab->magic != SLAB_MAGIC || !is_in_slab(slab, ptr))
    return (NULL);
  if (slab->zone_size == 0)
    {
      if (type_out)
        *type_out = 2; /* large */
      return (slab);
    }
  if (type_out)
    *type_out = (slab->zone_size == TINY_ZONE_SIZE) ? 0 : 1;
  if (class_out)
    *class_out = (int)(slab->block_size / MIN_ALIGNMENT) - 1;
  return (slab);
}

t_slab *find_slab_by_ptr(void *ptr, int *type_out)
{
  int i;
  t_slab *slab;

  slab = fast_find_slab(ptr, type_out, NULL);
  if (slab)
    return (slab);

  for (i = 0; i < MAX_TINY_CLASSES; i++)
    {
      slab = g_heap.tiny[i];
      while (slab)
        {
          if (is_in_slab(slab, ptr))
            {
              if (type_out) *type_out = 0;
              return (slab);
            }
          slab = slab->next;
        }
    }
  for (i = 0; i < MAX_SMALL_CLASSES; i++)
    {
      slab = g_heap.small[i];
      while (slab)
        {
          if (is_in_slab(slab, ptr))
            {
              if (type_out) *type_out = 1;
              return (slab);
            }
          slab = slab->next;
        }
    }
  return (NULL);
}
