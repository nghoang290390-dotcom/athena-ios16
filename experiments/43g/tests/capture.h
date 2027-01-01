// SPDX-License-Identifier: MIT
#include <stdarg.h>
static unsigned attempted, accepted;
extern void __real_ngl_logc(char, const char *, const char *, ...);
void __wrap_ngl_logc(char sev, const char *cat, const char *fmt, ...)
{
    char msg[640];
    va_list ap;
    va_start(ap, fmt);
    int n = vsnprintf(msg, sizeof(msg), fmt, ap);
    va_end(ap);
    REQUIRE(n >= 0 && (size_t)n < sizeof(msg));
    if (!strncmp(msg, "K2F UI writes=", 14)) {
        static const unsigned expected[] = {1,256,512,768};
        REQUIRE(attempted < 4 && sev=='I' && !strcmp(cat, "UI"));
        REQUIRE(!strcmp(fmt, "K2F UI writes=%u total_copy_KiB=%llu"));
        unsigned writes = expected[attempted++];
        char text[64];
        int m = snprintf(text,sizeof(text),"K2F UI writes=%u total_copy_KiB=%u",writes,writes);
        REQUIRE(m==n && !strcmp(text,msg) && n+8 <= 63);
        if (wants_row(sev,cat)) {
            ++accepted;
            fprintf(stderr,"RG %c %s %s\n",sev,cat,msg);
        }
    } else {
        __real_ngl_logc(sev,cat,"%s",msg);
    }
}
