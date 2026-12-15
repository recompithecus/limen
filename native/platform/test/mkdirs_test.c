/* platform.c plat_mkdirs (ALBW_MKDIRS_BLOCK, extracted by tools/run_host_tests.sh): mkdir -p without a shell.
 * The screenshot folder used system("mkdir -p '<dir>'"), which a quote in the path broke (and the rest of such
 * a path ran as a command). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#include "mkdirs_block.inc"

static int failures;
#define CHECK(c) do { if (!(c)) { fprintf(stderr, "mkdirs_test: %s:%d: %s\n", __FILE__, __LINE__, #c); failures++; } } while (0)

static int is_dir(const char *p) { struct stat st; return stat(p, &st) == 0 && S_ISDIR(st.st_mode); }

int main(void) {
    char base[] = "/tmp/albw_mkdirs_XXXXXX";
    if (!mkdtemp(base)) { perror("mkdtemp"); return 1; }
    char p[600], q[600];
    /* nested, none there yet */
    snprintf(p, sizeof p, "%s/a/b/c", base);
    CHECK(plat_mkdirs(p) == 0 && is_dir(p));
    /* already there: still fine */
    CHECK(plat_mkdirs(p) == 0);
    /* a quote and a command substitution in the name: made literally, nothing run */
    snprintf(p, sizeof p, "%s/it's $(touch %s/ran)/shots", base, base);
    CHECK(plat_mkdirs(p) == 0 && is_dir(p));
    snprintf(q, sizeof q, "%s/ran", base);
    CHECK(access(q, F_OK) != 0);
    /* a trailing slash */
    snprintf(p, sizeof p, "%s/d/e/", base);
    CHECK(plat_mkdirs(p) == 0 && is_dir(p));
    /* a file in the way: an error, not success */
    snprintf(p, sizeof p, "%s/file", base);
    FILE *f = fopen(p, "w");
    if (f) fclose(f);
    snprintf(q, sizeof q, "%s/file/sub", base);
    CHECK(plat_mkdirs(q) != 0);
    CHECK(plat_mkdirs(p) != 0);
    /* empty and too long */
    CHECK(plat_mkdirs("") != 0);
    char lng[700];
    memset(lng, 'x', sizeof lng - 1);
    lng[0] = '/';
    lng[sizeof lng - 1] = 0;
    CHECK(plat_mkdirs(lng) != 0);
    char cmd[700];
    snprintf(cmd, sizeof cmd, "rm -rf '%s'", base);   /* base is mkdtemp's: no quote in it */
    if (system(cmd)) fprintf(stderr, "mkdirs_test: could not remove %s\n", base);
    if (failures) { fprintf(stderr, "mkdirs_test: %d failed\n", failures); return 1; }
    puts("mkdirs_test: ok");
    return 0;
}
