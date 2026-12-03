/* Minimal stub acl.h for Ferrix cross-build (no ACL support). */
#ifndef _STUB_SYS_ACL_H
#define _STUB_SYS_ACL_H
#include <sys/types.h>
typedef struct __stub_acl *acl_t;
#define ACL_TYPE_ACCESS 0x0000
#define ACL_TYPE_DEFAULT 0x0001
int acl_extended_fd(int fd);
int acl_extended_file(const char *path);
int acl_free(void *p);
acl_t acl_get_fd(int fd);
acl_t acl_get_file(const char *path, int type);
int acl_set_fd(int fd, acl_t acl);
int acl_is_trivial_np(acl_t acl, int *is_trivial);
#endif
