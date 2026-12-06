/* ************************************************************************** */
/*  sea_minmax.c — scalar min/max/abs                                            */
/* ************************************************************************** */

#include "sea_core.h"

long	sea_max(long a, long b)
{
	return (a > b ? a : b);
}

long	sea_min(long a, long b)
{
	return (a < b ? a : b);
}

long	sea_abs(long v)
{
	return (v < 0 ? -v : v);
}
