/* Stub libacl helpers (Ferrix cross-build). */
#ifndef _STUB_ACL_LIBACL_H
#define _STUB_ACL_LIBACL_H
#include <sys/acl.h>
#include <sys/types.h>
acl_t acl_from_text(const char *text);
char *acl_to_text(acl_t acl, ssize_t *len);
int acl_delete_def_file(const char *path);
int acl_delete_fd(int fd);
int acl_delete_file(const char *path);
#endif
