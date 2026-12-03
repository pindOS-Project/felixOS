/* Minimal stub libxo for Ferrix cross-build: all structured-output
 * functions degrade to no-ops; xo_emit prints the format's plain text
 * is NOT replicated — output is suppressed (JSON/XML modes unused). */
#ifndef _STUB_LIBXO_XO_H
#define _STUB_LIBXO_XO_H
#include <stdio.h>
typedef enum { XO_SUCCESS = 0 } xo_style_t;
#define XO_F_TEXT 0
#define XO_EMITTED 0
#define XO_STYLE_TEXT 0
#define XO_STYLE_JSON 1
#define XO_STYLE_XML 2
#define XO_STYLE_HTML 3
typedef struct { int dummy; } *xo_handle_t;
extern xo_handle_t *xo_default(void);
unsigned xo_version(void);
void xo_finish(void);
void xo_emit(const char *fmt, ...);
void xo_emit_h(xo_handle_t *h, const char *fmt, ...);
void xo_emit_hv(xo_handle_t *h, const char *fmt, va_list ap);
void xo_err(int eval, const char *fmt, ...);
void xo_errx(int eval, const char *fmt, ...);
void xo_error(const char *fmt, ...);
void xo_error_h(xo_handle_t *h, const char *fmt, ...);
void xo_open_container(const char *name);
void xo_close_container(const char *name);
void xo_open_instance(const char *name);
void xo_close_instance(const char *name);
void xo_open_list(const char *name);
void xo_close_list(const char *name);
void xo_attr(const char *k, const char *fmt, ...);
int xo_parse_args(int argc, char **argv);
void xo_set_version(const char *ver);
void xo_set_info(xo_handle_t *h, void *info, int count);
void xo_warn(const char *fmt, ...);
void xo_warnx(const char *fmt, ...);
void *xo_create(int style, unsigned flags);
void *xo_create_to_file(FILE *fp, int style, unsigned flags);
void xo_destroy(void *h);
int xo_flush(void);
int xo_flush_h(void *h);
/* Flag bits used by callers */
#define XOF_NONE 0
#define XOF_WARN 0x1
#define XOF_PRETTY 0x2
#define XOF_COLOR 0x4
#define XOF_KEYS 0x8
#define XOF_INFO 0x10
#define XOF_XPATH 0x20
#define XOF_LEDGER 0x40
#define XOF_UNDERSCORES 0x80
#define XOF_UNITS 0x100
#define XOF_NO_HUMANIZE 0x200
#define XOF_NO_TOP 0x400
#define XOF_RETAIN 0x800
#define XOF_COLUMNS 0x1000
#define XOF_FLUSH 0x2000
#define XOF_FLUSH_LINE 0x4000
#define XO_UNITS 0x8000
#endif
