/* ************************************************************************** */
/*  sea_strnstr.c — SIMD first-char skip via sea_strchr, bounded match         */
/* ************************************************************************** */

#include "sea_core.h"

char	*sea_strnstr(const char *haystack, const char *needle, size_t len)
{
	const char	*cur = haystack;
	const char	*hit;
	size_t		needle_len = sea_strlen(needle);
	size_t		pos = 0;

	if (*needle == '\0')
		return ((char *)haystack);
	if (needle_len > len)
		return (NULL);
	while (*cur && pos + needle_len <= len)
	{
		hit = sea_strchr(cur, *needle);
		if (!hit)
			return (NULL);
		pos = (size_t)(hit - haystack);
		if (pos + needle_len > len)
			return (NULL);
		if (sea_strncmp(hit, needle, needle_len) == 0)
			return ((char *)hit);
		cur = hit + 1;
		pos++;
	}
	return (NULL);
}
