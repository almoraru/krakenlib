/* ************************************************************************** */
/*  sea_itoa.c — single pass: fill a stack buffer backwards, then copy         */
/* ************************************************************************** */

#include "sea_core.h"

char	*sea_itoa(int n)
{
	char		buf[12];
	char		*p = buf + sizeof(buf);
	char		*out;
	unsigned int num = (n < 0) ? (unsigned int)(-(long)n) : (unsigned int)n;

	*--p = '\0';
	if (num == 0)
		*--p = '0';
	while (num > 0)
	{
		*--p = (char)('0' + (num % 10));
		num /= 10;
	}
	if (n < 0)
		*--p = '-';
	out = malloc((size_t)(buf + sizeof(buf) - 1 - p) + 1);
	if (!out)
		return (NULL);
	return (sea_memcpy_fast(out, p, (size_t)(buf + sizeof(buf) - 1 - p) + 1));
}
