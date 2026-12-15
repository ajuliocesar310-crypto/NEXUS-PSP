#include "version.h"

/* Strict stable semantic versions, optionally followed by one LF or CRLF. */
int version_parse(const char *s, size_t length, NexusVersion *out) {
    unsigned int values[3]; size_t i=0; int part;
    if (!s || !out || length==0 || length>32) return 0;
    for (part=0;part<3;++part) {
        unsigned int value=0; size_t start=i;
        while (i<length && s[i]>='0' && s[i]<='9') {
            if (i-start>=3) return 0;
            value=value*10+(unsigned int)(s[i++]-'0');
        }
        if (i==start || (i-start>1 && s[start]=='0')) return 0;
        values[part]=value;
        if (part<2 && (i>=length || s[i++]!='.')) return 0;
    }
    if (i<length && s[i]=='\r') {
        ++i;
        if (i>=length || s[i]!='\n') return 0;
        ++i;
    } else if (i<length && s[i]=='\n') ++i;
    if (i!=length) return 0;
    out->major=values[0]; out->minor=values[1]; out->patch=values[2];
    return 1;
}
int version_compare(NexusVersion a, NexusVersion b) {
    if (a.major!=b.major) return a.major>b.major?1:-1;
    if (a.minor!=b.minor) return a.minor>b.minor?1:-1;
    if (a.patch!=b.patch) return a.patch>b.patch?1:-1;
    return 0;
}
