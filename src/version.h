#ifndef NEXUS_VERSION_H
#define NEXUS_VERSION_H
#include <stddef.h>
#define NEXUS_VERSION "0.4.0"
typedef struct { unsigned int major, minor, patch; } NexusVersion;
int version_parse(const char *input, size_t length, NexusVersion *out);
int version_compare(NexusVersion a, NexusVersion b);
#endif
