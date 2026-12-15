#ifndef NEXUS_UPDATE_H
#define NEXUS_UPDATE_H
typedef enum { UPDATE_CHECKING, UPDATE_CURRENT, UPDATE_AVAILABLE, UPDATE_ERROR } UpdateState;
/* One startup check; result remains valid for the process lifetime. */
void update_start(void);
UpdateState update_state(void);
void update_version_text(char *buffer, unsigned int size);
#endif
