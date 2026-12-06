/* ************************************************************************** */
/*  test_regression.c — assertion-based regression suite for krakenlib core  */
/*  Exits non-zero on any failure. Run via: make test-regression              */
/* ************************************************************************** */

#include "krakenlib.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <limits.h>
#include <unistd.h>

static int g_pass = 0;
static int g_fail = 0;

#define CHECK(cond, msg) do { \
	if (cond) { g_pass++; } \
	else { g_fail++; \
		printf("  FAIL %s:%d: %s\n", __FILE__, __LINE__, msg); } \
} while (0)

#define CHECK_INT(a, b, msg) do { \
	long long _va = (long long)(a), _vb = (long long)(b); \
	if (_va == _vb) { g_pass++; } \
	else { g_fail++; \
		printf("  FAIL %s:%d: %s (got %lld, want %lld)\n", \
			__FILE__, __LINE__, msg, _va, _vb); } \
} while (0)

#define CHECK_STR(a, b, msg) do { \
	const char *_sa = (a), *_sb = (b); \
	if ((_sa == NULL && _sb == NULL) || \
		(_sa && _sb && strcmp(_sa, _sb) == 0)) { g_pass++; } \
	else { g_fail++; \
		printf("  FAIL %s:%d: %s (got \"%s\", want \"%s\")\n", \
			__FILE__, __LINE__, msg, _sa ? _sa : "(null)", \
			_sb ? _sb : "(null)"); } \
} while (0)

#define CHECK_SIGN(a, b, msg) do { \
	int _sa = ((a) > 0) - ((a) < 0), _sb = ((b) > 0) - ((b) < 0); \
	if (_sa == _sb) { g_pass++; } \
	else { g_fail++; \
		printf("  FAIL %s:%d: %s (sign of %d vs %d)\n", \
			__FILE__, __LINE__, msg, (a), (b)); } \
} while (0)

#define CHECK_DBL(a, b, msg) do { \
	double _da = (a), _db = (b); \
	if (fabs(_da - _db) < 1e-9) { g_pass++; } \
	else { g_fail++; \
		printf("  FAIL %s:%d: %s (got %f, want %f)\n", \
			__FILE__, __LINE__, msg, _da, _db); } \
} while (0)

/* ------------------------------------------------------------------ */
/* Memory                                                              */
/* ------------------------------------------------------------------ */

static unsigned char g_src[70000];
static unsigned char g_dst[70000];
static unsigned char g_ref[70000];

static const size_t g_sizes[] = {0, 1, 2, 7, 8, 15, 16, 17, 31, 32, 33,
	63, 64, 65, 127, 128, 255, 256, 1000, 4096, 65536};
#define N_SIZES (sizeof(g_sizes) / sizeof(g_sizes[0]))
#define N_OFFSETS 18

static void fill_pattern(unsigned char *buf, size_t n)
{
	for (size_t i = 0; i < n; i++)
		buf[i] = (unsigned char)((i * 31 + 7) & 0xFF);
}

static void test_memcpy_family(void)
{
	fill_pattern(g_src, sizeof(g_src));
	for (size_t si = 0; si < N_SIZES; si++) {
		size_t n = g_sizes[si];
		for (size_t off = 0; off < N_OFFSETS; off++) {
			memset(g_dst, 0xAA, sizeof(g_dst));
			memset(g_ref, 0xAA, sizeof(g_ref));
			void *r1 = sea_memcpy(g_dst + off, g_src, n);
			void *r2 = memcpy(g_ref + off, g_src, n);
			CHECK(r1 == g_dst + off, "sea_memcpy returns dest");
			CHECK(r2 == g_ref + off, "libc memcpy returns dest");
			CHECK(memcmp(g_dst, g_ref, sizeof(g_dst)) == 0,
				"sea_memcpy content matches libc");

			memset(g_dst, 0xAA, sizeof(g_dst));
			memset(g_ref, 0xAA, sizeof(g_ref));
			r1 = sea_memcpy_fast(g_dst + off, g_src, n);
			r2 = memcpy(g_ref + off, g_src, n);
			CHECK(r1 == g_dst + off, "sea_memcpy_fast returns dest");
			CHECK(memcmp(g_dst, g_ref, sizeof(g_dst)) == 0,
				"sea_memcpy_fast content matches libc");
		}
	}
}

static void test_memmove(void)
{
	static const size_t shifts[] = {1, 3, 8, 16, 33};
	fill_pattern(g_src, sizeof(g_src));
	for (size_t si = 0; si < N_SIZES; si++) {
		size_t n = g_sizes[si];
		for (size_t shi = 0; shi < sizeof(shifts)/sizeof(shifts[0]); shi++) {
			size_t shift = shifts[shi];
			if (n + shift >= sizeof(g_dst))
				continue;
			/* forward overlap: dst < src */
			memcpy(g_dst, g_src, sizeof(g_dst));
			memcpy(g_ref, g_src, sizeof(g_ref));
			void *r = sea_memmove(g_dst, g_dst + shift, n);
			memmove(g_ref, g_ref + shift, n);
			CHECK(r == g_dst, "sea_memmove fwd returns dest");
			CHECK(memcmp(g_dst, g_ref, sizeof(g_dst)) == 0,
				"sea_memmove forward overlap matches libc");
			/* backward overlap: dst > src */
			memcpy(g_dst, g_src, sizeof(g_dst));
			memcpy(g_ref, g_src, sizeof(g_ref));
			r = sea_memmove(g_dst + shift, g_dst, n);
			memmove(g_ref + shift, g_ref, n);
			CHECK(r == g_dst + shift, "sea_memmove bwd returns dest");
			CHECK(memcmp(g_dst, g_ref, sizeof(g_dst)) == 0,
				"sea_memmove backward overlap matches libc");
		}
	}
}

static void test_memset_bzero(void)
{
	for (size_t si = 0; si < N_SIZES; si++) {
		size_t n = g_sizes[si];
		for (size_t off = 0; off < N_OFFSETS; off++) {
			memset(g_dst, 0xAA, sizeof(g_dst));
			memset(g_ref, 0xAA, sizeof(g_ref));
			void *r1 = sea_memset(g_dst + off, 0x5A, n);
			void *r2 = memset(g_ref + off, 0x5A, n);
			CHECK(r1 == g_dst + off && r2 == g_ref + off,
				"sea_memset returns dest");
			CHECK(memcmp(g_dst, g_ref, sizeof(g_dst)) == 0,
				"sea_memset content matches libc");

			memset(g_dst, 0xAA, sizeof(g_dst));
			memset(g_ref, 0xAA, sizeof(g_ref));
			r1 = sea_bzero(g_dst + off, n);
			bzero(g_ref + off, n);
			CHECK(r1 == g_dst + off, "sea_bzero returns dest");
			CHECK(memcmp(g_dst, g_ref, sizeof(g_dst)) == 0,
				"sea_bzero content matches libc");
		}
	}
}

static void test_memcmp(void)
{
	fill_pattern(g_src, 4096);
	memcpy(g_ref, g_src, 4096);
	CHECK(sea_memcmp(g_src, g_ref, 4096) == 0, "sea_memcmp equal");
	CHECK(sea_memcmp(g_src, g_ref, 0) == 0, "sea_memcmp n=0");
	for (size_t pos = 0; pos < 64; pos++) {
		g_ref[pos] ^= 0x01;
		CHECK_SIGN(sea_memcmp(g_src, g_ref, 4096),
			memcmp(g_src, g_ref, 4096), "sea_memcmp diff sign");
		CHECK_SIGN(sea_memcmp(g_src, g_ref, pos + 1),
			memcmp(g_src, g_ref, pos + 1), "sea_memcmp diff within n");
		CHECK(sea_memcmp(g_src, g_ref, pos) == 0,
			"sea_memcmp diff beyond n ignored");
		g_ref[pos] ^= 0x01;
	}
}

static void test_memchr(void)
{
	fill_pattern(g_src, 4096);
	g_src[100] = 0x77;
	g_src[4095] = 0x77;
	CHECK(sea_memchr(g_src, 0x77, 4096) == g_src + 100, "memchr first hit");
	CHECK(sea_memchr(g_src, 0x77, 100) == NULL, "memchr n too small");
	CHECK(sea_memchr(g_src, 0x77, 0) == NULL, "memchr n=0");
	unsigned char zeros[64];
	memset(zeros, 0, sizeof(zeros));
	CHECK(sea_memchr(zeros, 0x99, sizeof(zeros)) == NULL, "memchr not found");
	CHECK(sea_memchr(g_src, 0x77, 4096) == memchr(g_src, 0x77, 4096),
		"memchr matches libc");
	g_src[4095] = 0x00;
}

/* ------------------------------------------------------------------ */
/* Strings                                                             */
/* ------------------------------------------------------------------ */

static void test_strlen(void)
{
	static char big[10001];
	memset(big, 'a', 10000);
	big[10000] = 0;
	CHECK_INT(sea_strlen(""), 0, "strlen empty");
	CHECK_INT(sea_strlen("Hello"), 5, "strlen hello");
	CHECK_INT(sea_strlen(big), strlen(big), "strlen 10k matches libc");
	for (size_t off = 0; off < 17; off++)
		CHECK_INT(sea_strlen(big + off), strlen(big + off),
			"strlen aligned/unaligned");
}

static void test_strcpy_strncpy(void)
{
	char d[64], r[64];
	memset(d, 'x', sizeof(d));
	memset(r, 'x', sizeof(r));
	CHECK(sea_strcpy(d, "hello") == d, "sea_strcpy returns dest");
	strcpy(r, "hello");
	CHECK_STR(d, r, "sea_strcpy content");
	memset(d, 'x', sizeof(d));
	memset(r, 'x', sizeof(r));
	CHECK(sea_strncpy(d, "abcdef", 3) == d, "sea_strncpy returns dest");
	memcpy(r, "abcdef", 3); /* libc strncpy truncation semantics */
	CHECK(memcmp(d, r, sizeof(d)) == 0, "sea_strncpy truncates like libc");
	memset(d, 'x', sizeof(d));
	memset(r, 'x', sizeof(r));
	sea_strncpy(d, "ab", 6);
	memcpy(r, "ab", 2); /* libc strncpy zero-pads up to n, leaves tail */
	memset(r + 2, 0, 4);
	CHECK(memcmp(d, r, 6) == 0, "sea_strncpy zero-pads like libc");
	CHECK(d[6] == 'x' && r[6] == 'x', "sea_strncpy leaves tail beyond n");
}

static void test_strlcpy_strlcat(void)
{
	char d[16], r[16];
	const char *s = "hello world";
	for (size_t size = 0; size <= 12; size++) {
		memset(d, 'x', sizeof(d));
		memset(r, 'x', sizeof(r));
		size_t a = sea_strlcpy(d, s, size);
		size_t b = strlcpy(r, s, size);
		CHECK_INT(a, b, "sea_strlcpy return matches libc");
		CHECK(memcmp(d, r, sizeof(d)) == 0, "sea_strlcpy content");
	}
	memset(d, 0, sizeof(d));
	memset(r, 0, sizeof(r));
	strcpy(d, "foo");
	strcpy(r, "foo");
	for (size_t size = 0; size <= 12; size++) {
		size_t a = sea_strlcat(d, "bar", size);
		size_t b = strlcat(r, "bar", size);
		CHECK_INT(a, b, "sea_strlcat return matches libc");
		CHECK(memcmp(d, r, sizeof(d)) == 0, "sea_strlcat content");
	}
}

static void test_strchr_strrchr(void)
{
	const char *s = "hello world, hello";
	CHECK(sea_strchr(s, 'w') == strchr(s, 'w'), "strchr matches libc");
	CHECK(sea_strchr(s, 'z') == NULL, "strchr not found");
	CHECK(sea_strchr(s, '\0') == strchr(s, '\0'), "strchr NUL");
	CHECK(sea_strrchr(s, 'l') == strrchr(s, 'l'), "strrchr matches libc");
	CHECK(sea_strrchr(s, 'z') == NULL, "strrchr not found");
	CHECK(sea_strrchr(s, '\0') == strrchr(s, '\0'), "strrchr NUL");
	CHECK(sea_strchr("", 'a') == NULL, "strchr empty");
}

static void test_strcmp_strncmp(void)
{
	static const char *pairs[][2] = {
		{"", ""}, {"a", "a"}, {"a", "b"}, {"b", "a"},
		{"abc", "abd"}, {"abc", "abcd"}, {"abcd", "abc"},
		{"hello world", "hello world"}, {"Hello", "hello"},
	};
	for (size_t i = 0; i < sizeof(pairs)/sizeof(pairs[0]); i++) {
		CHECK_SIGN(sea_strcmp(pairs[i][0], pairs[i][1]),
			strcmp(pairs[i][0], pairs[i][1]), "sea_strcmp sign");
		for (size_t n = 0; n <= 12; n++)
			CHECK_SIGN(sea_strncmp(pairs[i][0], pairs[i][1], n),
				strncmp(pairs[i][0], pairs[i][1], n),
				"sea_strncmp sign");
	}
}

static void test_strstr_strnstr(void)
{
	const char *h = "xxfoobarxxbarfoobar";
	CHECK(sea_strstr(h, "bar") == strstr(h, "bar"), "strstr matches libc");
	CHECK(sea_strstr(h, "") == h, "strstr empty needle");
	CHECK(sea_strstr(h, "zzz") == NULL, "strstr not found");
	CHECK(sea_strstr("", "a") == NULL, "strstr empty haystack");
	CHECK(sea_strnstr(h, "bar", 6) == strnstr(h, "bar", 6),
		"strnstr matches libc");
	CHECK(sea_strnstr(h, "foobar", 18) == strnstr(h, "foobar", 18),
		"strnstr at end");
	CHECK(sea_strnstr(h, "bar", 5) == NULL, "strnstr len too small");
	CHECK(sea_strnstr(h, "", 3) == h, "strnstr empty needle");
}

static void test_strdup_join_sub_trim(void)
{
	char *d = sea_strdup("kraken");
	CHECK_STR(d, "kraken", "sea_strdup content");
	free(d);
	CHECK(sea_strdup(NULL) == NULL, "sea_strdup NULL");

	char *j = sea_strjoin("foo", "bar");
	CHECK_STR(j, "foobar", "sea_strjoin content");
	free(j);
	CHECK(sea_strjoin(NULL, "x") == NULL, "sea_strjoin NULL");

	char *s = sea_strsub("hello", 1, 3);
	CHECK_STR(s, "ell", "sea_strsub basic");
	free(s);
	s = sea_strsub("hello", 3, 100);
	CHECK_STR(s, "lo", "sea_strsub clamps len");
	free(s);
	s = sea_strsub("hello", 10, 3);
	CHECK_STR(s, "", "sea_strsub start past end");
	free(s);

	char *t = sea_strtrim("  hello  ", " ");
	CHECK_STR(t, "hello", "sea_strtrim spaces");
	free(t);
	t = sea_strtrim("\t\nx\n\t", " \t\n");
	CHECK_STR(t, "x", "sea_strtrim mixed set");
	free(t);
	t = sea_strtrim("aaa", "a");
	CHECK_STR(t, "", "sea_strtrim all trimmed");
	free(t);
}

static int split_matches(char **got, const char **want, size_t n)
{
	for (size_t i = 0; i < n; i++)
		if (!got[i] || strcmp(got[i], want[i]) != 0)
			return 0;
	return (got[n] == NULL);
}

static void free_split(char **s)
{
	if (!s)
		return;
	for (size_t i = 0; s[i]; i++)
		free(s[i]);
	free(s);
}

static void test_split(void)
{
	const char *w1[] = {"hello", "world", "foo"};
	char **r = sea_split("hello world  foo", ' ');
	CHECK(r && split_matches(r, w1, 3), "split basic");
	free_split(r);

	const char *w2[] = {"a", "b"};
	r = sea_split(",,a,,b,,", ',');
	CHECK(r && split_matches(r, w2, 2), "split repeated delims");
	free_split(r);

	r = sea_split("", 'x');
	CHECK(r && r[0] == NULL, "split empty string");
	free_split(r);

	r = sea_split(",,,", ',');
	CHECK(r && r[0] == NULL, "split only delims");
	free_split(r);

	const char *w3[] = {"abc"};
	r = sea_split("abc", ',');
	CHECK(r && split_matches(r, w3, 1), "split single word");
	free_split(r);

	CHECK(sea_split(NULL, 'x') == NULL, "split NULL");
}

static void test_strtok(void)
{
	char buf[] = "::a::b::c::";
	char *t = sea_strtok(buf, ":");
	CHECK_STR(t, "a", "strtok 1");
	t = sea_strtok(NULL, ":");
	CHECK_STR(t, "b", "strtok 2");
	t = sea_strtok(NULL, ":");
	CHECK_STR(t, "c", "strtok 3");
	t = sea_strtok(NULL, ":");
	CHECK(t == NULL, "strtok exhausted");

	char buf2[] = "one two  three";
	t = sea_strtok(buf2, " ");
	CHECK_STR(t, "one", "strtok space 1");
	t = sea_strtok(NULL, " ");
	CHECK_STR(t, "two", "strtok space 2");
	t = sea_strtok(NULL, " ");
	CHECK_STR(t, "three", "strtok space 3");
	CHECK(sea_strtok(NULL, " ") == NULL, "strtok space done");
}

static void test_itoa_atoi(void)
{
	char *s = sea_itoa(0);     CHECK_STR(s, "0", "itoa 0"); free(s);
	s = sea_itoa(7);           CHECK_STR(s, "7", "itoa 7"); free(s);
	s = sea_itoa(-7);          CHECK_STR(s, "-7", "itoa -7"); free(s);
	s = sea_itoa(INT_MAX);     CHECK_STR(s, "2147483647", "itoa INT_MAX"); free(s);
	s = sea_itoa(INT_MIN);     CHECK_STR(s, "-2147483648", "itoa INT_MIN"); free(s);
	s = sea_itoa(1000000);     CHECK_STR(s, "1000000", "itoa 1M"); free(s);

	CHECK_INT(sea_atoi("0"), 0, "atoi 0");
	CHECK_INT(sea_atoi("42"), 42, "atoi 42");
	CHECK_INT(sea_atoi("-42"), -42, "atoi -42");
	CHECK_INT(sea_atoi("+17"), 17, "atoi +17");
	CHECK_INT(sea_atoi("   42"), 42, "atoi spaces");
	CHECK_INT(sea_atoi("\t\n 7"), 7, "atoi whitespace");
	CHECK_INT(sea_atoi("12abc"), 12, "atoi stops at non-digit");
	CHECK_INT(sea_atoi(""), 0, "atoi empty");
	CHECK_INT(sea_atoi("-"), 0, "atoi lone sign");

	CHECK_INT(sea_atoi_base("1010", 2), 10, "atoi_base bin");
	CHECK_INT(sea_atoi_base("FF", 16), 255, "atoi_base hex upper");
	CHECK_INT(sea_atoi_base("-ff", 16), -255, "atoi_base hex neg");
	CHECK_INT(sea_atoi_base("777", 8), 511, "atoi_base oct");
	CHECK_INT(sea_atoi_base("101", 2), 5, "atoi_base 5");
	CHECK_INT(sea_atoi_base("10", 1), 0, "atoi_base invalid low");
	CHECK_INT(sea_atoi_base("10", 17), 0, "atoi_base invalid high");
	CHECK_INT(sea_atoi_base("z", 16), 0, "atoi_base invalid digit");

	CHECK_DBL(sea_atof("3.14"), 3.14, "atof 3.14");
	CHECK_DBL(sea_atof("-0.5"), -0.5, "atof -0.5");
	CHECK_DBL(sea_atof("42"), 42.0, "atof int");
	CHECK_DBL(sea_atof("  1.5"), 1.5, "atof spaces");
	CHECK_DBL(sea_atof("0.001"), 0.001, "atof small");
}

/* ------------------------------------------------------------------ */
/* Char classes                                                        */
/* ------------------------------------------------------------------ */

static void test_char_classes(void)
{
	CHECK(sea_isalpha('a') && sea_isalpha('Z') && !sea_isalpha('5'), "isalpha");
	CHECK(sea_isdigit('0') && sea_isdigit('9') && !sea_isdigit('a'), "isdigit");
	CHECK(sea_isalnum('a') && sea_isalnum('5') && !sea_isalnum(' '), "isalnum");
	CHECK(sea_isascii(0) && sea_isascii(127) && !sea_isascii(128), "isascii");
	CHECK(sea_isprint('A') && !sea_isprint('\n'), "isprint");
	CHECK(sea_iswhitespace(' ') && sea_iswhitespace('\t') &&
		sea_iswhitespace('\n') && sea_iswhitespace('\r') &&
		sea_iswhitespace('\v') && sea_iswhitespace('\f') &&
		!sea_iswhitespace('a'), "iswhitespace");
	CHECK_INT(sea_toupper('a'), 'A', "toupper");
	CHECK_INT(sea_toupper('A'), 'A', "toupper already upper");
	CHECK_INT(sea_toupper('5'), '5', "toupper non-alpha");
	CHECK_INT(sea_tolower('Z'), 'z', "tolower");
	CHECK_INT(sea_tolower('z'), 'z', "tolower already lower");
}

/* ------------------------------------------------------------------ */
/* I/O                                                                 */
/* ------------------------------------------------------------------ */

static void test_put_fd(void)
{
	int p[2];
	if (pipe(p) != 0)
		return;
	sea_putstr_fd("hi", p[1]);
	sea_putendl_fd("yo", p[1]);
	sea_putnbr_fd(INT_MIN, p[1]);
	sea_putchar_fd('!', p[1]);
	close(p[1]);
	char buf[64];
	ssize_t n = read(p[0], buf, sizeof(buf) - 1);
	close(p[0]);
	if (n < 0)
		n = 0;
	buf[n] = 0;
	CHECK_STR(buf, "hiyo\n-2147483648!", "put*_fd output");
}

/* ------------------------------------------------------------------ */
/* Lists                                                               */
/* ------------------------------------------------------------------ */

static void *dup_int(void *p)
{
	int *v = malloc(sizeof(int));
	if (v)
		*v = *(int *)p * 2;
	return (v);
}

static int g_iter_sum = 0;
static void sum_iter(void *p)
{
	g_iter_sum += *(int *)p;
}

static void test_lists(void)
{
	int a = 1, b = 2, c = 3;
	t_list *lst = sea_lstnew(&a);
	CHECK(lst && lst->content == &a && lst->next == NULL, "lstnew");
	sea_lstadd_back(&lst, sea_lstnew(&b));
	sea_lstadd_front(&lst, sea_lstnew(&c));
	CHECK_INT(sea_lstsize(lst), 3, "lstsize 3");
	CHECK(sea_lstlast(lst)->content == &b, "lstlast");
	g_iter_sum = 0;
	sea_lstiter(lst, sum_iter);
	CHECK_INT(g_iter_sum, 6, "lstiter sum");
	t_list *mapped = sea_lstmap(lst, dup_int, free);
	CHECK(mapped && sea_lstsize(mapped) == 3, "lstmap size");
	CHECK_INT(*(int *)mapped->content, 6, "lstmap doubled first");
	CHECK_INT(*(int *)sea_lstlast(mapped)->content, 4, "lstmap doubled last");
	sea_lstclear(&mapped, free);
	CHECK(mapped == NULL, "lstclear nulls head after map");
	sea_lstclear(&lst, NULL);
	CHECK(lst == NULL, "lstclear nulls head");
}

/* ------------------------------------------------------------------ */
/* Arena                                                               */
/* ------------------------------------------------------------------ */

static void test_arena(void)
{
	t_mem *a = sea_arena_init(4096);
	CHECK(a != NULL, "arena_init");
	void *p = sea_arena_alloc(a, 100);
	CHECK(p != NULL, "arena_alloc");
	int all_zero = 1;
	for (int i = 0; i < 100; i++)
		if (((unsigned char *)p)[i] != 0)
			all_zero = 0;
	CHECK(all_zero, "arena_alloc zeroed");

	char *d = sea_arena_strdup(a, "arr");
	CHECK_STR(d, "arr", "arena_strdup");
	char *j = sea_arena_strjoin(a, "ab", "cd");
	CHECK_STR(j, "abcd", "arena_strjoin");
	char *s = sea_arena_strsub(a, "hello", 1, 3);
	CHECK_STR(s, "ell", "arena_strsub");

	const char *w[] = {"x", "y", "z"};
	char **sp = sea_arena_split(a, "x,y,,z", ',');
	CHECK(sp && split_matches(sp, w, 3), "arena_split");

	t_list *al = sea_arena_lstnew(a, j);
	CHECK(al && al->content == j, "arena_lstnew");
	int one = 1;
	t_list *src = sea_lstnew(&one);
	t_list *am = sea_arena_lstmap(a, src, dup_int, free);
	CHECK(am && *(int *)am->content == 2, "arena_lstmap");
	free(src); /* content was a stack int, only the node is heap */

	sea_arena_free(a);
	CHECK(sea_arena_alloc(NULL, 10) == NULL, "arena_alloc NULL arena");
	CHECK(sea_arena_init(0) != NULL, "arena_init default size");
}

/* ------------------------------------------------------------------ */
/* New utility functions                                               */
/* ------------------------------------------------------------------ */

static void test_new_utils(void)
{
	char buf[] = "::a::b::c::";
	char *sp = NULL;
	char *t = sea_strtok_r(buf, ":", &sp);
	CHECK_STR(t, "a", "strtok_r 1");
	CHECK_STR(sea_strtok_r(NULL, ":", &sp), "b", "strtok_r 2");
	CHECK_STR(sea_strtok_r(NULL, ":", &sp), "c", "strtok_r 3");
	CHECK(sea_strtok_r(NULL, ":", &sp) == NULL, "strtok_r done");

	char *nd = sea_strndup("hello world", 5);
	CHECK_STR(nd, "hello", "strndup truncates");
	free(nd);
	nd = sea_strndup("hi", 100);
	CHECK_STR(nd, "hi", "strndup shorter than n");
	free(nd);
	CHECK(sea_strndup(NULL, 3) == NULL, "strndup NULL");

	char cat[32] = "foo";
	CHECK(sea_strcat(cat, "bar") == cat && strcmp(cat, "foobar") == 0,
		"strcat");
	char ncat[32] = "foo";
	CHECK(sea_strncat(ncat, "barbaz", 3) == ncat && strcmp(ncat, "foobar") == 0,
		"strncat");

	CHECK(sea_strcasecmp("HeLLo", "hello") == 0, "strcasecmp equal");
	CHECK_SIGN(sea_strcasecmp("abc", "abd"), -1, "strcasecmp less");
	CHECK(sea_strncasecmp("HeLLo", "hello", 5) == 0, "strncasecmp equal");
	CHECK(sea_strncasecmp("HeLLo", "help", 3) == 0, "strncasecmp prefix");
	CHECK(sea_strncasecmp("abc", "abd", 2) == 0, "strncasecmp within n");

	char mc[16];
	memset(mc, 0, sizeof(mc));
	void *r = sea_memccpy(mc, "ab,cd", ',', 5);
	CHECK(r == mc + 3 && memcmp(mc, "ab,", 3) == 0, "memccpy stops after c");
	CHECK(sea_memccpy(mc, "abcd", ',', 4) == NULL, "memccpy not found");

	CHECK(sea_strequ("abc", "abc"), "strequ true");
	CHECK(!sea_strequ("abc", "abd"), "strequ false");
	CHECK(sea_strequ(NULL, NULL), "strequ NULL==NULL");
	CHECK(!sea_strequ(NULL, "x"), "strequ NULL vs str");
	CHECK(sea_strnequ("abcdef", "abcxyz", 3), "strnequ prefix");
	CHECK(!sea_strnequ("abcdef", "abcxyz", 4), "strnequ full");

	char clr[] = "hello";
	sea_strclr(clr);
	CHECK_STR(clr, "", "strclr");
	char *heap = sea_strdup("x");
	sea_strdel(&heap);
	CHECK(heap == NULL, "strdel nulls pointer");

	CHECK_INT(sea_popcount(0xFF), 8, "popcount 0xFF");
	CHECK_INT(sea_popcount(0), 0, "popcount 0");
	CHECK_INT(sea_popcount(0xFFFFFFFFFFFFFFFFULL), 64, "popcount all");
	CHECK_INT(sea_clz64(1), 63, "clz64(1)");
	CHECK_INT(sea_clz64(0), 64, "clz64(0)");
	CHECK_INT(sea_ctz64(0x40), 6, "ctz64(0x40)");
	CHECK_INT(sea_ctz64(0), 64, "ctz64(0)");
	CHECK_INT(sea_bswap16(0x1234), 0x3412, "bswap16");
	CHECK_INT(sea_bswap32(0x12345678), 0x78563412, "bswap32");
	CHECK_INT(sea_bswap64(0x0123456789ABCDEFULL), 0xEFCDAB8967452301ULL,
		"bswap64");

	CHECK_INT(sea_max(3, 7), 7, "max");
	CHECK_INT(sea_min(3, 7), 3, "min");
	CHECK_INT(sea_abs(-9), 9, "abs");
	CHECK_INT(sea_abs(9), 9, "abs pos");

	/* FNV-1a 32 of "a" is 0xE40C292C; 64 of "a" is 0xAF63DC4C8601EC8C */
	CHECK_INT(sea_fnv1a_32("a", 1), 0xE40C292C, "fnv1a_32(\"a\")");
	CHECK_INT((long long)sea_fnv1a_64("a", 1), (long long)0xAF63DC4C8601EC8CULL,
		"fnv1a_64(\"a\")");
	CHECK(sea_fnv1a_32("abc", 3) != sea_fnv1a_32("abd", 3), "fnv differs");
}

/* ------------------------------------------------------------------ */

int main(void)
{
	printf("🐙 krakenlib regression suite\n");
	test_memcpy_family();
	test_memmove();
	test_memset_bzero();
	test_memcmp();
	test_memchr();
	test_strlen();
	test_strcpy_strncpy();
	test_strlcpy_strlcat();
	test_strchr_strrchr();
	test_strcmp_strncmp();
	test_strstr_strnstr();
	test_strdup_join_sub_trim();
	test_split();
	test_strtok();
	test_itoa_atoi();
	test_char_classes();
	test_put_fd();
	test_lists();
	test_arena();
	test_new_utils();
	printf("🐙 %d passed, %d failed\n", g_pass, g_fail);
	return (g_fail ? 1 : 0);
}
