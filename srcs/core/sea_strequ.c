/* ************************************************************************** */
/*  sea_strequ.c — string equality helpers                                       */
/* ************************************************************************** */

#include "sea_core.h"

int	sea_strequ(const char *s1, const char *s2)
{
	if (!s1 || !s2)
		return (s1 == s2);
	return (sea_strcmp(s1, s2) == 0);
}

int	sea_strnequ(const char *s1, const char *s2, size_t n)
{
	if (!s1 || !s2)
		return (s1 == s2);
	return (sea_strncmp(s1, s2, n) == 0);
}
