/* ************************************************************************** */
/*  sea_strstr.c — SIMD first-char skip via sea_strchr, bounded match check    */
/* ************************************************************************** */

#include "sea_core.h"

char	*sea_strstr(const char *haystack, const char *needle)
{
	const char	*cur = haystack;
	size_t		needle_len;

	if (*needle == '\0')
		return ((char *)haystack);
	needle_len = sea_strlen(needle);
	while (*cur)
	{
		cur = sea_strchr(cur, *needle);
		if (!cur)
			return (NULL);
		if (sea_strncmp(cur, needle, needle_len) == 0)
			return ((char *)cur);
		cur++;
	}
	return (NULL);
}
