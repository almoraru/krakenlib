/* ************************************************************************** */
/*  sea_strcasecmp.c — case-insensitive compare (ASCII)                          */
/* ************************************************************************** */

#include "sea_core.h"

int	sea_strcasecmp(const char *s1, const char *s2)
{
	unsigned char	c1;
	unsigned char	c2;

	while (*s1 && *s2)
	{
		c1 = (unsigned char)sea_tolower(*s1);
		c2 = (unsigned char)sea_tolower(*s2);
		if (c1 != c2)
			return (c1 - c2);
		s1++;
		s2++;
	}
	return (sea_tolower(*s1) - sea_tolower(*s2));
}

int	sea_strncasecmp(const char *s1, const char *s2, size_t n)
{
	unsigned char	c1;
	unsigned char	c2;

	while (n--)
	{
		c1 = (unsigned char)sea_tolower(*s1);
		c2 = (unsigned char)sea_tolower(*s2);
		if (c1 != c2 || c1 == '\0')
			return (c1 - c2);
		s1++;
		s2++;
	}
	return (0);
}
