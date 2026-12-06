/* ************************************************************************** */
/*  benchmark.c — core hot-path sweep vs libc: sizes 1B .. 4MB, GB/s + speedup */
/* ************************************************************************** */

#include "krakenlib.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <stdint.h>
#include <fcntl.h>
#include <unistd.h>

static inline double get_time(void)
{
	struct timespec ts;
	clock_gettime(CLOCK_MONOTONIC, &ts);
	return ts.tv_sec + ts.tv_nsec / 1e9;
}

#define COMPILER_BARRIER() __asm__ volatile("" ::: "memory")

static volatile size_t g_sink_sz;
static volatile const void *g_sink_ptr;
static volatile int g_sink_int;

static void fill_pattern(unsigned char *buf, size_t n)
{
	for (size_t i = 0; i < n; i++)
		buf[i] = (unsigned char)((i * 31 + 7) & 0xFF);
}

/* Adaptive iteration count: aim for a measurable but bounded run */
static int iters_for(size_t bytes)
{
	double it = 3.0e8 / (double)(bytes + 64);
	if (it > 2000000) it = 2000000;
	if (it < 30) it = 30;
	return (int)it;
}

typedef void *(*memop_t)(void *, const void *, size_t);

static int g_fill = 0x5A;
static void *w_sea_memset(void *d, const void *c, size_t n)
{
	(void)c;
	return sea_memset(d, g_fill, n);
}
static void *w_memset(void *d, const void *c, size_t n)
{
	(void)c;
	return memset(d, g_fill, n);
}

static void sweep_memop(const char *name, memop_t kfn, memop_t lfn)
{
	static const size_t sizes[] = {1, 8, 16, 32, 64, 256, 1024, 4096,
		65536, 1048576, 4194304};
	printf("\n%s\n", name);
	printf("  %10s | %12s | %12s | %9s | %10s\n", "size", "kraken ns",
		"libc ns", "speedup", "GB/s(k)");
	for (size_t si = 0; si < sizeof(sizes)/sizeof(sizes[0]); si++) {
		size_t n = sizes[si];
		unsigned char *src = malloc(n + 64);
		unsigned char *dst = malloc(n + 64);
		fill_pattern(src, n + 64);
		int it = iters_for(n);
		double t0, t1;
		/* warmup + kraken */
		for (int i = 0; i < it / 10 + 1; i++)
			g_sink_ptr = kfn(dst, src, n);
		t0 = get_time();
		for (int i = 0; i < it; i++) {
			g_sink_ptr = kfn(dst, src, n);
			COMPILER_BARRIER();
		}
		t1 = get_time();
		double kns = (t1 - t0) / it * 1e9;
		/* libc */
		for (int i = 0; i < it / 10 + 1; i++)
			g_sink_ptr = lfn(dst, src, n);
		t0 = get_time();
		for (int i = 0; i < it; i++) {
			g_sink_ptr = lfn(dst, src, n);
			COMPILER_BARRIER();
		}
		t1 = get_time();
		double lns = (t1 - t0) / it * 1e9;
		double gb = (double)n / (kns * 1e-9) / 1e9;
		printf("  %10zu | %12.2f | %12.2f | %8.2fx | %10.2f\n",
			n, kns, lns, lns / kns, gb);
		free(src);
		free(dst);
	}
}

static void sweep_memcmp(void)
{
	static const size_t sizes[] = {1, 8, 16, 32, 64, 256, 1024, 4096,
		65536, 1048576, 4194304};
	printf("\nsea_memcmp (equal buffers)\n");
	printf("  %10s | %12s | %12s | %9s | %10s\n", "size", "kraken ns",
		"libc ns", "speedup", "GB/s(k)");
	for (size_t si = 0; si < sizeof(sizes)/sizeof(sizes[0]); si++) {
		size_t n = sizes[si];
		unsigned char *a = malloc(n + 64);
		unsigned char *b = malloc(n + 64);
		fill_pattern(a, n + 64);
		memcpy(b, a, n + 64);
		int it = iters_for(n);
		double t0, t1;
		for (int i = 0; i < it / 10 + 1; i++)
			g_sink_int = sea_memcmp(a, b, n);
		t0 = get_time();
		for (int i = 0; i < it; i++) {
			g_sink_int = sea_memcmp(a, b, n);
			COMPILER_BARRIER();
		}
		t1 = get_time();
		double kns = (t1 - t0) / it * 1e9;
		for (int i = 0; i < it / 10 + 1; i++)
			g_sink_int = memcmp(a, b, n);
		t0 = get_time();
		for (int i = 0; i < it; i++) {
			g_sink_int = memcmp(a, b, n);
			COMPILER_BARRIER();
		}
		t1 = get_time();
		double lns = (t1 - t0) / it * 1e9;
		double gb = (double)n / (kns * 1e-9) / 1e9;
		printf("  %10zu | %12.2f | %12.2f | %8.2fx | %10.2f\n",
			n, kns, lns, lns / kns, gb);
		free(a);
		free(b);
	}
}

static void sweep_memchr(void)
{
	static const size_t sizes[] = {16, 64, 256, 1024, 4096, 65536,
		1048576, 4194304};
	printf("\nsea_memchr (hit at last byte)\n");
	printf("  %10s | %12s | %12s | %9s\n", "size", "kraken ns",
		"libc ns", "speedup");
	for (size_t si = 0; si < sizeof(sizes)/sizeof(sizes[0]); si++) {
		size_t n = sizes[si];
		unsigned char *a = malloc(n + 64);
		volatile unsigned char *va = a;
		memset(a, 'a', n + 64);
		a[n - 1] = 0x7E;
		int it = iters_for(n);
		double t0, t1;
		for (int i = 0; i < it / 10 + 1; i++)
			g_sink_ptr = sea_memchr(a, 0x7E, n);
		t0 = get_time();
		for (int i = 0; i < it; i++) {
			g_sink_ptr = sea_memchr(a, 0x7E, n);
			COMPILER_BARRIER();
		}
		t1 = get_time();
		double kns = (t1 - t0) / it * 1e9;
		for (int i = 0; i < it / 10 + 1; i++)
			g_sink_ptr = memchr((const unsigned char *)va, 0x7E, n);
		t0 = get_time();
		for (int i = 0; i < it; i++) {
			g_sink_ptr = memchr((const unsigned char *)va, 0x7E, n);
			COMPILER_BARRIER();
		}
		t1 = get_time();
		double lns = (t1 - t0) / it * 1e9;
		printf("  %10zu | %12.2f | %12.2f | %8.2fx\n",
			n, kns, lns, lns / kns);
		free(a);
	}
}

static void sweep_strlen(void)
{
	static const size_t sizes[] = {8, 16, 32, 64, 256, 1024, 4096,
		65536, 1048576};
	printf("\nsea_strlen\n");
	printf("  %10s | %12s | %12s | %9s | %10s\n", "len", "kraken ns",
		"libc ns", "speedup", "GB/s(k)");
	for (size_t si = 0; si < sizeof(sizes)/sizeof(sizes[0]); si++) {
		size_t n = sizes[si];
		char *s = malloc(n + 1);
		volatile char *vs = s;
		memset(s, 'a', n);
		s[n] = 0;
		int it = iters_for(n);
		double t0, t1;
		for (int i = 0; i < it / 10 + 1; i++)
			g_sink_sz = sea_strlen(s);
		t0 = get_time();
		for (int i = 0; i < it; i++) {
			g_sink_sz = sea_strlen(s);
			COMPILER_BARRIER();
		}
		t1 = get_time();
		double kns = (t1 - t0) / it * 1e9;
		for (int i = 0; i < it / 10 + 1; i++)
			g_sink_sz = strlen((const char *)vs);
		t0 = get_time();
		for (int i = 0; i < it; i++) {
			g_sink_sz = strlen((const char *)vs);
			COMPILER_BARRIER();
		}
		t1 = get_time();
		double lns = (t1 - t0) / it * 1e9;
		double gb = (double)n / (kns * 1e-9) / 1e9;
		printf("  %10zu | %12.2f | %12.2f | %8.2fx | %10.2f\n",
			n, kns, lns, lns / kns, gb);
		free(s);
	}
}

static void sweep_strcmp(void)
{
	static const size_t sizes[] = {8, 16, 32, 64, 256, 1024, 4096,
		65536, 1048576};
	printf("\nsea_strcmp (equal strings, worst case)\n");
	printf("  %10s | %12s | %12s | %9s\n", "len", "kraken ns",
		"libc ns", "speedup");
	for (size_t si = 0; si < sizeof(sizes)/sizeof(sizes[0]); si++) {
		size_t n = sizes[si];
		char *a = malloc(n + 1);
		char *b = malloc(n + 1);
		volatile char *va = a, *vb = b;
		memset(a, 'a', n); a[n] = 0;
		memset(b, 'a', n); b[n] = 0;
		int it = iters_for(n);
		double t0, t1;
		for (int i = 0; i < it / 10 + 1; i++)
			g_sink_int = sea_strcmp(a, b);
		t0 = get_time();
		for (int i = 0; i < it; i++) {
			g_sink_int = sea_strcmp(a, b);
			COMPILER_BARRIER();
		}
		t1 = get_time();
		double kns = (t1 - t0) / it * 1e9;
		for (int i = 0; i < it / 10 + 1; i++)
			g_sink_int = strcmp((const char *)va, (const char *)vb);
		t0 = get_time();
		for (int i = 0; i < it; i++) {
			g_sink_int = strcmp((const char *)va, (const char *)vb);
			COMPILER_BARRIER();
		}
		t1 = get_time();
		double lns = (t1 - t0) / it * 1e9;
		printf("  %10zu | %12.2f | %12.2f | %8.2fx\n",
			n, kns, lns, lns / kns);
		free(a);
		free(b);
	}
}

static void sweep_strchr(void)
{
	static const size_t sizes[] = {16, 64, 256, 1024, 4096, 65536,
		1048576};
	printf("\nsea_strchr (hit at last char)\n");
	printf("  %10s | %12s | %12s | %9s\n", "len", "kraken ns",
		"libc ns", "speedup");
	for (size_t si = 0; si < sizeof(sizes)/sizeof(sizes[0]); si++) {
		size_t n = sizes[si];
		char *s = malloc(n + 1);
		volatile char *vs = s;
		memset(s, 'a', n - 1);
		s[n - 1] = 'Z';
		s[n] = 0;
		int it = iters_for(n);
		double t0, t1;
		for (int i = 0; i < it / 10 + 1; i++)
			g_sink_ptr = sea_strchr(s, 'Z');
		t0 = get_time();
		for (int i = 0; i < it; i++) {
			g_sink_ptr = sea_strchr(s, 'Z');
			COMPILER_BARRIER();
		}
		t1 = get_time();
		double kns = (t1 - t0) / it * 1e9;
		for (int i = 0; i < it / 10 + 1; i++)
			g_sink_ptr = strchr((const char *)vs, 'Z');
		t0 = get_time();
		for (int i = 0; i < it; i++) {
			g_sink_ptr = strchr((const char *)vs, 'Z');
			COMPILER_BARRIER();
		}
		t1 = get_time();
		double lns = (t1 - t0) / it * 1e9;
		printf("  %10zu | %12.2f | %12.2f | %8.2fx\n",
			n, kns, lns, lns / kns);
		free(s);
	}
}

static void sweep_strstr(void)
{
	static const size_t sizes[] = {256, 1024, 4096, 65536, 1048576};
	printf("\nsea_strstr (needle at end of haystack)\n");
	printf("  %10s | %12s | %12s | %9s\n", "len", "kraken ns",
		"libc ns", "speedup");
	for (size_t si = 0; si < sizeof(sizes)/sizeof(sizes[0]); si++) {
		size_t n = sizes[si];
		char *h = malloc(n + 16);
		volatile char *vh = h;
		memset(h, 'a', n);
		memcpy(h + n - 8, "needle!!", 8);
		h[n + 8] = 0;
		/* h is n+9 chars + NUL; keep buffer n+16 */
		const char *nd = "needle!!";
		int it = iters_for(n);
		double t0, t1;
		for (int i = 0; i < it / 10 + 1; i++)
			g_sink_ptr = sea_strstr(h, nd);
		t0 = get_time();
		for (int i = 0; i < it; i++) {
			g_sink_ptr = sea_strstr(h, nd);
			COMPILER_BARRIER();
		}
		t1 = get_time();
		double kns = (t1 - t0) / it * 1e9;
		for (int i = 0; i < it / 10 + 1; i++)
			g_sink_ptr = strstr((const char *)vh, nd);
		t0 = get_time();
		for (int i = 0; i < it; i++) {
			g_sink_ptr = strstr((const char *)vh, nd);
			COMPILER_BARRIER();
		}
		t1 = get_time();
		double lns = (t1 - t0) / it * 1e9;
		printf("  %10zu | %12.2f | %12.2f | %8.2fx\n",
			n, kns, lns, lns / kns);
		free(h);
	}
}

/* ---------------- printf + malloc (module level, kept) ---------------- */

static void bench_printf(void)
{
	int fd_null = open("/dev/null", O_WRONLY);
	int it = 20000;
	double t0, t1;
	int out = dup(STDOUT_FILENO);
	for (int i = 0; i < 2000; i++)
		sea_printf("warm %d %s %x\n", i, "v", 0xDEADBEEF);
	dup2(fd_null, STDOUT_FILENO);
	t0 = get_time();
	for (int i = 0; i < it; i++) {
		sea_printf("Test %d: %s = %x\n", i, "value", 0xDEADBEEF);
		COMPILER_BARRIER();
	}
	t1 = get_time();
	dup2(out, STDOUT_FILENO);
	close(out);
	double kns = (t1 - t0) / it * 1e9;
	t0 = get_time();
	for (int i = 0; i < it; i++) {
		dprintf(fd_null, "Test %d: %s = %x\n", i, "value", 0xDEADBEEF);
		COMPILER_BARRIER();
	}
	t1 = get_time();
	close(fd_null);
	double lns = (t1 - t0) / it * 1e9;
	printf("\nsea_printf (to /dev/null)\n");
	printf("  kraken %8.2f ns | libc dprintf %8.2f ns | speedup %6.2fx\n",
		kns, lns, lns / kns);
}

static void bench_malloc(size_t size)
{
	void *ptrs[256];
	int it = 200000;
	int batch = 256;
	double t0, t1;
	for (int i = 0; i < 1000; i++) {
		void *p = sea_malloc(size);
		sea_free(p);
	}
	t0 = get_time();
	for (int i = 0; i < it; i++) {
		ptrs[i % batch] = sea_malloc(size);
		COMPILER_BARRIER();
		if (i % batch == batch - 1)
			for (int j = 0; j < batch; j++)
				sea_free(ptrs[j]);
	}
	t1 = get_time();
	double kns = (t1 - t0) / it * 1e9;
	for (int i = 0; i < 1000; i++) {
		void *p = malloc(size);
		free(p);
	}
	t0 = get_time();
	for (int i = 0; i < it; i++) {
		ptrs[i % batch] = malloc(size);
		COMPILER_BARRIER();
		if (i % batch == batch - 1)
			for (int j = 0; j < batch; j++)
				free(ptrs[j]);
	}
	t1 = get_time();
	double lns = (t1 - t0) / it * 1e9;
	printf("  sea_malloc(%6zu) | kraken %8.2f ns | libc %8.2f ns | %6.2fx\n",
		size, kns, lns, lns / kns);
}

static void bench_gnl(void)
{
	const char *path = "/tmp/kraken_gnl_bench.txt";
	int fd = open(path, O_WRONLY | O_CREAT | O_TRUNC, 0644);
	char line[256];
	unsigned int seed = 42;
	for (int i = 0; i < 200000; i++) {
		int len = 10 + rand_r(&seed) % 190;
		for (int j = 0; j < len; j++)
			line[j] = 'a' + rand_r(&seed) % 26;
		line[len] = '\n';
		if (write(fd, line, len + 1) < 0)
			break;
	}
	close(fd);

	double t0, t1;
	size_t total_lines = 0, total_bytes = 0;
	/* kraken */
	fd = open(path, O_RDONLY);
	t0 = get_time();
	char *l;
	while ((l = sea_get_line(fd)) != NULL) {
		total_lines++;
		total_bytes += strlen(l) + 1;
		free(l);
	}
	t1 = get_time();
	close(fd);
	double kns = (t1 - t0) / total_lines * 1e9;
	/* libc getline */
	fd = open(path, O_RDONLY);
	t0 = get_time();
	FILE *f = fdopen(fd, "r");
	char *gbuf = NULL;
	size_t gcap = 0;
	ssize_t glen;
	size_t glines = 0;
	while ((glen = getline(&gbuf, &gcap, f)) > 0)
		glines++;
	free(gbuf);
	fclose(f);
	t1 = get_time();
	double lns = (t1 - t0) / glines * 1e9;
	printf("\nsea_get_line (%zu lines, %.1f MB)\n", total_lines,
		total_bytes / 1e6);
	printf("  kraken %8.2f ns/line | libc getline %8.2f ns/line | speedup %6.2fx\n",
		kns, lns, lns / kns);
	unlink(path);
}

int main(void)
{
	printf("\n🐙 ============================================== 🐙\n");
	printf("       KRAKENLIB CORE BENCHMARK (vs libc)\n");
	printf("🐙 ============================================== 🐙\n");

	sweep_memop("sea_memcpy (byte loop)", sea_memcpy, memcpy);
	sweep_memop("sea_memcpy_fast (SSE2)", sea_memcpy_fast, memcpy);
	sweep_memop("sea_memmove", sea_memmove, memmove);
	sweep_memop("sea_memset", w_sea_memset, w_memset);
	sweep_memcmp();
	sweep_memchr();
	sweep_strlen();
	sweep_strcmp();
	sweep_strchr();
	sweep_strstr();

	printf("\nModules:\n");
	bench_printf();
	bench_gnl();
	bench_malloc(16);
	bench_malloc(512);
	bench_malloc(4096);
	bench_malloc(65536);
	bench_malloc(1048576);

	printf("\n🐙 Benchmark complete! 🐙\n\n");
	(void)g_sink_sz;
	return 0;
}
