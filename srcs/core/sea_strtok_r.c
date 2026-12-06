/* ************************************************************************** */
/*  sea_strtok_r.c — reentrant strtok                                             */
/* ************************************************************************** */

#include "sea_core.h"

char	*sea_strtok_r(char *str, const char *delim, char **saveptr)
{
	char	*token_start;

	if (str)
		*saveptr = str;
	if (!*saveptr)
		return (NULL);
	while (**saveptr && sea_strchr(delim, **saveptr))
		(*saveptr)++;
	if (!**saveptr)
	{
		*saveptr = NULL;
		return (NULL);
	}
	token_start = *saveptr;
	while (**saveptr && !sea_strchr(delim, **saveptr))
		(*saveptr)++;
	if (**saveptr)
		*(*saveptr)++ = '\0';
	else
		*saveptr = NULL;
	return (token_start);
}
