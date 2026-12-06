/* ************************************************************************** */
/*  sea_strdel.c — strclr / strdel                                               */
/* ************************************************************************** */

#include "sea_core.h"

void	sea_strclr(char *s)
{
	if (s)
		while (*s)
			*s++ = '\0';
}

void	sea_strdel(char **as)
{
	if (as && *as)
	{
		free(*as);
		*as = NULL;
	}
}
