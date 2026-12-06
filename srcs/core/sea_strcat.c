/* ************************************************************************** */
/*  sea_strcat.c — strcat / strncat                                              */
/* ************************************************************************** */

#include "sea_core.h"

char	*sea_strcat(char *dst, const char *src)
{
	char	*d = dst;

	while (*d)
		d++;
	while (*src)
		*d++ = *src++;
	*d = '\0';
	return (dst);
}

char	*sea_strncat(char *dst, const char *src, size_t n)
{
	char	*d = dst;

	while (*d)
		d++;
	while (n-- && *src)
		*d++ = *src++;
	*d = '\0';
	return (dst);
}
