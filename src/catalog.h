#ifndef NEXUS_CATALOG_H
#define NEXUS_CATALOG_H

typedef struct {
    const char *title, *description, *author, *version;
    int category;
} CatalogItem;

extern const char *const categories[];
extern const int category_count;
extern const CatalogItem items[];
extern const int item_count;
#endif
