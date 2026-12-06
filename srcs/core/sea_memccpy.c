/* ************************************************************************** */
/*  sea_memccpy.c — copy until c, return pointer past c in dst                   */
/* ************************************************************************** */

#include "sea_core.h"

void	*sea_memccpy(void *dst, const void *src, int c, size_t n)
{
	unsigned char		*d = (unsigned char *)dst;
	const unsigned char	*s = (const unsigned char *)src;
	unsigned char		uc = (unsigned char)c;

	while (n--)
	{
		*d = *s;
		if (*s == uc)
			return ((void *)(d + 1));
		d++;
		s++;
	}
	return (NULL);
}
