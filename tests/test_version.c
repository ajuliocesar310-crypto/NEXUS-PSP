#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "version.h"
static int parse(const char *s,NexusVersion *v) { return version_parse(s,strlen(s),v); }
int main(void) {
    NexusVersion a,b;
    assert(parse("0.4.0\n",&a)); assert(a.major==0 && a.minor==4 && a.patch==0);
    assert(parse("0.4.0\r\n",&b)); assert(version_compare(a,b)==0);
    assert(parse("0.10.0",&b)); assert(version_compare(b,a)>0);
    assert(parse("1.0.0",&b)); assert(version_compare(b,a)>0);
    assert(!parse("0.04.0",&b)); assert(!parse("-1.0.0",&b));
    assert(!parse("0.4.0-beta",&b)); assert(!parse("0.4",&b));
    assert(!parse("0.4.0\r",&b)); assert(!parse("0.4.0\nextra",&b)); assert(!parse("1000.0.0",&b));
    assert(!version_parse("1.2.3\0x",7,&b));
    puts("version parser tests passed"); return 0;
}
