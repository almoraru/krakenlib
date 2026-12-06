/* ************************************************************************** */
/*  demo.c — show off krakenlib's functions working. Run via: make demo       */
/* ************************************************************************** */

#include "krakenlib.h"
#include <stdio.h>
#include <fcntl.h>

static void section(const char *title)
{
	sea_printf("\n🐙 ---- %s ----\n", title);
}

int main(void)
{
	printf("\n");
	printf("🐙 ============================================== 🐙\n");
	printf("        KRAKENLIB DEMO — RELEASE THE KRAKEN!\n");
	printf("🐙 ============================================== 🐙\n");

	section("⚓ Strings");
	sea_printf("  sea_strlen(\"Kraken!\")      = %zu\n", sea_strlen("Kraken!"));
	char buf[64];
	sea_strcpy(buf, "Hello");
	sea_strcat(buf, ", pirate");
	sea_printf("  sea_strcpy + sea_strcat      = \"%s\"\n", buf);
	sea_printf("  sea_strjoin(\"foo\", \"bar\")   = \"%s\"\n", sea_strjoin("foo", "bar"));
	sea_printf("  sea_strsub(\"krakenlib\",2,5) = \"%s\"\n", sea_strsub("krakenlib", 2, 5));
	sea_printf("  sea_strtrim(\"  yo  \", \" \")   = \"%s\"\n", sea_strtrim("  yo  ", " "));
	sea_printf("  sea_strchr(\"abcdef\", 'd')   = %s\n", sea_strchr("abcdef", 'd'));
	sea_printf("  sea_strstr(\"the kraken\",\"kraken\") = %s\n",
		sea_strstr("the kraken", "kraken"));
	sea_printf("  sea_strcmp(\"abc\",\"abd\")    = %d (sign)\n", sea_strcmp("abc", "abd"));
	sea_printf("  sea_strcasecmp(\"HeLLo\",\"hello\") = %d\n",
		sea_strcasecmp("HeLLo", "hello"));

	section("✂️ Split & strtok");
	char **words = sea_split("  one two  three ", ' ');
	for (int i = 0; words[i]; i++)
		sea_printf("  split[%d] = \"%s\"\n", i, words[i]);
	for (int i = 0; words[i]; i++)
		free(words[i]);
	free(words);
	char tokbuf[] = "a::b::c";
	char *sp = NULL;
	char *tok = sea_strtok_r(tokbuf, ":", &sp);
	while (tok)
	{
		sea_printf("  strtok_r -> \"%s\"\n", tok);
		tok = sea_strtok_r(NULL, ":", &sp);
	}

	section("🔢 Numbers & bits");
	sea_printf("  sea_atoi(\"  -42abc\") = %d\n", sea_atoi("  -42abc"));
	sea_printf("  sea_atoi_base(\"ff\", 16) = %d\n", sea_atoi_base("ff", 16));
	sea_printf("  sea_atof(\"3.14\")     = %.2f\n", sea_atof("3.14"));
	sea_printf("  sea_itoa(-2147483648)  = %s\n", sea_itoa(-2147483648));
	sea_printf("  sea_popcount(0xFF)     = %d\n", sea_popcount(0xFF));
	sea_printf("  sea_bswap32(0x12345678)= 0x%08x\n", sea_bswap32(0x12345678));
	sea_printf("  sea_fnv1a_32(\"kraken\") = 0x%08x\n",
		sea_fnv1a_32("kraken", 6));

	section("💾 Memory");
	char mem[16];
	sea_memset(mem, 'X', 10);
	mem[10] = 0;
	sea_printf("  sea_memset 10x'X'      = \"%s\"\n", mem);
	sea_memcpy_fast(mem, "abcdef", 7);
	sea_printf("  sea_memcpy_fast        = \"%s\"\n", mem);
	sea_printf("  sea_memcmp(\"abc\",\"abc\",3) = %d\n", sea_memcmp("abc", "abc", 3));
	sea_printf("  sea_memchr(\"abc\",'c',3)     = %s\n",
		(char *)sea_memchr("abc", 'c', 3));

	section("📜 Lists & arena");
	t_mem *arena = sea_arena_init(4096);
	int a = 1, b = 2, c = 3;
	t_list *lst = sea_lstnew(&a);
	sea_lstadd_back(&lst, sea_lstnew(&b));
	sea_lstadd_back(&lst, sea_lstnew(&c));
	sea_printf("  list size = %d, last = %d\n", sea_lstsize(lst),
		*(int *)sea_lstlast(lst)->content);
	char *dup = sea_arena_strdup(arena, "from the arena");
	sea_printf("  arena_strdup = \"%s\"\n", dup);
	sea_lstclear(&lst, NULL);
	sea_arena_free(arena);

	section("💾 sea_malloc");
	char *p = sea_malloc(100);
	sea_strcpy(p, "Kraken!");
	sea_printf("  sea_malloc(100) wrote: \"%s\"\n", p);
	sea_free(p);

	section("📖 Get Next Line");
	int fd = open("/tmp/kraken_demo.txt", O_WRONLY | O_CREAT | O_TRUNC, 0644);
	write(fd, "first line\nsecond line\nthird line\n", 34);
	close(fd);
	fd = open("/tmp/kraken_demo.txt", O_RDONLY);
	char *line;
	while ((line = sea_get_line(fd)) != NULL)
	{
		sea_printf("  gnl: %s", line);
		free(line);
	}
	close(fd);
	unlink("/tmp/kraken_demo.txt");

	printf("\n🐙 ============================================== 🐙\n");
	printf("       🎉 THE KRAKEN WORKS! 🎉\n");
	printf("🐙 ============================================== 🐙\n\n");
	return (0);
}
