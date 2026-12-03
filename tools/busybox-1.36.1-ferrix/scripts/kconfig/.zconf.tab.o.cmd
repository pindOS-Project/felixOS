cmd_scripts/kconfig/zconf.tab.o := /home/enexis/tools/bin/x86_64-linux-musl-gcc -static -Wp,-MD,scripts/kconfig/.zconf.tab.o.d -O2 -static      -Iscripts/kconfig -c -o scripts/kconfig/zconf.tab.o scripts/kconfig/zconf.tab.c

deps_scripts/kconfig/zconf.tab.o := \
  scripts/kconfig/zconf.tab.c \
  /home/enexis/tools/x86_64-linux-musl-cross/x86_64-linux-musl/include/stdc-predef.h \
  /home/enexis/tools/x86_64-linux-musl-cross/x86_64-linux-musl/include/ctype.h \
  /home/enexis/tools/x86_64-linux-musl-cross/x86_64-linux-musl/include/features.h \
  /home/enexis/tools/x86_64-linux-musl-cross/x86_64-linux-musl/include/bits/alltypes.h \
  /home/enexis/tools/x86_64-linux-musl-cross/x86_64-linux-musl/include/stdarg.h \
  /home/enexis/tools/x86_64-linux-musl-cross/x86_64-linux-musl/include/stdio.h \
  /home/enexis/tools/x86_64-linux-musl-cross/x86_64-linux-musl/include/stdlib.h \
  /home/enexis/tools/x86_64-linux-musl-cross/x86_64-linux-musl/include/alloca.h \
  /home/enexis/tools/x86_64-linux-musl-cross/x86_64-linux-musl/include/string.h \
  /home/enexis/tools/x86_64-linux-musl-cross/x86_64-linux-musl/include/strings.h \
  /home/enexis/tools/x86_64-linux-musl-cross/x86_64-linux-musl/include/stdbool.h \
  scripts/kconfig/lkc.h \
  scripts/kconfig/expr.h \
  /home/enexis/tools/x86_64-linux-musl-cross/x86_64-linux-musl/include/libintl.h \
  scripts/kconfig/lkc_proto.h \
  scripts/kconfig/zconf.hash.c \
  scripts/kconfig/lex.zconf.c \
  /home/enexis/tools/x86_64-linux-musl-cross/x86_64-linux-musl/include/errno.h \
  /home/enexis/tools/x86_64-linux-musl-cross/x86_64-linux-musl/include/bits/errno.h \
  /home/enexis/tools/x86_64-linux-musl-cross/x86_64-linux-musl/include/inttypes.h \
  /home/enexis/tools/x86_64-linux-musl-cross/x86_64-linux-musl/include/stdint.h \
  /home/enexis/tools/x86_64-linux-musl-cross/x86_64-linux-musl/include/bits/stdint.h \
  /home/enexis/tools/x86_64-linux-musl-cross/x86_64-linux-musl/include/limits.h \
  /home/enexis/tools/x86_64-linux-musl-cross/x86_64-linux-musl/include/bits/limits.h \
  /home/enexis/tools/x86_64-linux-musl-cross/x86_64-linux-musl/include/unistd.h \
  /home/enexis/tools/x86_64-linux-musl-cross/x86_64-linux-musl/include/bits/posix.h \
  scripts/kconfig/util.c \
  scripts/kconfig/confdata.c \
  /home/enexis/tools/x86_64-linux-musl-cross/x86_64-linux-musl/include/sys/stat.h \
  /home/enexis/tools/x86_64-linux-musl-cross/x86_64-linux-musl/include/bits/stat.h \
  /home/enexis/tools/x86_64-linux-musl-cross/x86_64-linux-musl/include/time.h \
  scripts/kconfig/expr.c \
  scripts/kconfig/symbol.c \
  /home/enexis/tools/x86_64-linux-musl-cross/x86_64-linux-musl/include/regex.h \
  /home/enexis/tools/x86_64-linux-musl-cross/x86_64-linux-musl/include/sys/utsname.h \
  scripts/kconfig/menu.c \

scripts/kconfig/zconf.tab.o: $(deps_scripts/kconfig/zconf.tab.o)

$(deps_scripts/kconfig/zconf.tab.o):
