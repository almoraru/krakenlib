/* ************************************************************************** */
/*  sea_strndup.c — duplicate at most n chars, always NUL-terminated             */
/* ************************************************************************** */

#include "sea_core.h"

char	*sea_strndup(const char *s, size_t n)
{
	size_t	len;
	char	*dup;

	if (!s)
		return (NULL);
	len = sea_strlen(s);
	if (len > n)
		len = n;
	dup = malloc(len + 1);
	if (!dup)
		return (NULL);
	sea_memcpy_fast(dup, s, len);
	dup[len] = '\0';
	return (dup);
}
