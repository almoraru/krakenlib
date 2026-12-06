/* ************************************************************************** */
/*  sea_putstr.c — write string to stdout                                        */
/* ************************************************************************** */

#include "sea_core.h"

void	sea_putstr(const char *s)
{
	if (s)
		sea_putstr_fd(s, 1);
}
