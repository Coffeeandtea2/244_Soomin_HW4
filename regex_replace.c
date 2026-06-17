/*
 * regex_replace.c
 *
 * Computer Architecture and Operating Systems - Strings workshop homework.
 *
 * The program takes three command-line arguments:
 *   argv[1] - a regular expression
 *   argv[2] - the text to search in
 *   argv[3] - the replacement string
 *
 * It finds every occurrence of the regular expression in the text and
 * replaces all of them with the replacement string. The updated text is
 * built in a separate, dynamically grown buffer (using realloc) and
 * printed to the console at the end.
 *
 * Algorithm:
 *   1. Allocate a buffer for the new text.
 *   2. Find a regular expression match.
 *   3. Copy the text before the match into the buffer.
 *   4. Copy the replacement into the buffer.
 *   5. Continue from the end of the match and repeat.
 *   6. Copy any remaining text after the last match.
 *
 * Build:  gcc -Wall -Wextra -o regex_replace regex_replace.c
 * Usage:  ./regex_replace <regex> <text> <replacement>
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <regex.h>

/*
 * Append `len` bytes from `src` to the dynamically allocated buffer `*buf`.
 * `*cap` is the current capacity and `*used` is the number of bytes already
 * stored (excluding the terminating '\0'). The buffer is grown with realloc
 * when there is not enough room. Returns 0 on success, -1 on allocation error.
 */
static int append(char **buf, size_t *cap, size_t *used,
                  const char *src, size_t len)
{
    /* +1 leaves room for the terminating null byte. */
    if (*used + len + 1 > *cap) {
        size_t new_cap = (*cap == 0) ? 64 : *cap;
        while (*used + len + 1 > new_cap)
            new_cap *= 2;

        char *tmp = realloc(*buf, new_cap);
        if (tmp == NULL)
            return -1;

        *buf = tmp;
        *cap = new_cap;
    }

    memcpy(*buf + *used, src, len);
    *used += len;
    (*buf)[*used] = '\0';
    return 0;
}

int main(int argc, char *argv[])
{
    if (argc != 4) {
        fprintf(stderr, "Usage: %s <regex> <text> <replacement>\n", argv[0]);
        return EXIT_FAILURE;
    }

    const char *pattern     = argv[1];
    const char *text        = argv[2];
    const char *replacement = argv[3];
    size_t repl_len = strlen(replacement);

    /* Compile the regular expression (POSIX extended syntax). */
    regex_t regex;
    int rc = regcomp(&regex, pattern, REG_EXTENDED);
    if (rc != 0) {
        char err[256];
        regerror(rc, &regex, err, sizeof(err));
        fprintf(stderr, "Invalid regular expression: %s\n", err);
        return EXIT_FAILURE;
    }

    char  *out  = NULL;   /* output buffer            */
    size_t cap  = 0;      /* allocated capacity       */
    size_t used = 0;      /* bytes used (excl. '\0')  */

    const char *cursor = text;   /* current position in the input text */
    regmatch_t  m;               /* holds one match (start/end offsets) */

    /*
     * Repeatedly search the remaining text. REG_NOTBOL tells the engine that
     * `cursor` is not necessarily the beginning of a line for matches after
     * the first, so anchors like '^' behave sensibly.
     */
    int flags = 0;
    while (regexec(&regex, cursor, 1, &m, flags) == 0) {
        regoff_t start = m.rm_so;   /* match start, relative to cursor */
        regoff_t end   = m.rm_eo;   /* match end,   relative to cursor */

        /* Copy the text that precedes the match. */
        if (append(&out, &cap, &used, cursor, (size_t)start) != 0)
            goto oom;

        /* Copy the replacement in place of the match. */
        if (append(&out, &cap, &used, replacement, repl_len) != 0)
            goto oom;

        if (end > start) {
            /* Normal, non-empty match: advance past it. */
            cursor += end;
        } else {
            /*
             * Empty match (e.g. pattern "a*" on "bbb"). Copy one character
             * verbatim and advance by one to guarantee progress and avoid an
             * infinite loop. Stop if we are already at the end of the string.
             */
            if (*cursor == '\0')
                break;
            if (append(&out, &cap, &used, cursor, 1) != 0)
                goto oom;
            cursor += 1;
        }

        /* Subsequent searches start mid-string, not at the beginning. */
        flags = REG_NOTBOL;
    }

    /* Copy whatever text remains after the last match. */
    if (append(&out, &cap, &used, cursor, strlen(cursor)) != 0)
        goto oom;

    /* If the input and replacement were both empty, out may still be NULL. */
    printf("%s\n", out ? out : "");

    free(out);
    regfree(&regex);
    return EXIT_SUCCESS;

oom:
    fprintf(stderr, "Out of memory\n");
    free(out);
    regfree(&regex);
    return EXIT_FAILURE;
}
