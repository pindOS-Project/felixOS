cmd_scripts/kconfig/mconf.o := /home/enexis/tools/bin/x86_64-linux-musl-gcc -static -Wp,-MD,scripts/kconfig/.mconf.o.d -O2 -static       -c -o scripts/kconfig/mconf.o scripts/kconfig/mconf.c

deps_scripts/kconfig/mconf.o := \
  scripts/kconfig/mconf.c \
  /home/enexis/tools/x86_64-linux-musl-cross/x86_64-linux-musl/include/stdc-predef.h \
  /home/enexis/tools/x86_64-linux-musl-cross/x86_64-linux-musl/include/sys/ioctl.h \
  /home/enexis/tools/x86_64-linux-musl-cross/x86_64-linux-musl/include/bits/alltypes.h \
  /home/enexis/tools/x86_64-linux-musl-cross/x86_64-linux-musl/include/bits/ioctl.h \
  /home/enexis/tools/x86_64-linux-musl-cross/x86_64-linux-musl/include/bits/ioctl_fix.h \
  /home/enexis/tools/x86_64-linux-musl-cross/x86_64-linux-musl/include/sys/wait.h \
  /home/enexis/tools/x86_64-linux-musl-cross/x86_64-linux-musl/include/features.h \
  /home/enexis/tools/x86_64-linux-musl-cross/x86_64-linux-musl/include/signal.h \
  /home/enexis/tools/x86_64-linux-musl-cross/x86_64-linux-musl/include/bits/signal.h \
  /home/enexis/tools/x86_64-linux-musl-cross/x86_64-linux-musl/include/ctype.h \
  /home/enexis/tools/x86_64-linux-musl-cross/x86_64-linux-musl/include/errno.h \
  /home/enexis/tools/x86_64-linux-musl-cross/x86_64-linux-musl/include/bits/errno.h \
  /home/enexis/tools/x86_64-linux-musl-cross/x86_64-linux-musl/include/fcntl.h \
  /home/enexis/tools/x86_64-linux-musl-cross/x86_64-linux-musl/include/bits/fcntl.h \
  /home/enexis/tools/x86_64-linux-musl-cross/x86_64-linux-musl/include/limits.h \
  /home/enexis/tools/x86_64-linux-musl-cross/x86_64-linux-musl/include/bits/limits.h \
  /home/enexis/tools/x86_64-linux-musl-cross/x86_64-linux-musl/include/stdarg.h \
  /home/enexis/tools/x86_64-linux-musl-cross/x86_64-linux-musl/include/stdlib.h \
  /home/enexis/tools/x86_64-linux-musl-cross/x86_64-linux-musl/include/string.h \
  /home/enexis/tools/x86_64-linux-musl-cross/x86_64-linux-musl/include/strings.h \
  /home/enexis/tools/x86_64-linux-musl-cross/x86_64-linux-musl/include/termios.h \
  /home/enexis/tools/x86_64-linux-musl-cross/x86_64-linux-musl/include/bits/termios.h \
  /home/enexis/tools/x86_64-linux-musl-cross/x86_64-linux-musl/include/unistd.h \
  /home/enexis/tools/x86_64-linux-musl-cross/x86_64-linux-musl/include/bits/posix.h \
  /home/enexis/tools/x86_64-linux-musl-cross/x86_64-linux-musl/include/locale.h \
  scripts/kconfig/lkc.h \
  scripts/kconfig/expr.h \
  /home/enexis/tools/x86_64-linux-musl-cross/x86_64-linux-musl/include/stdio.h \
  /home/enexis/tools/x86_64-linux-musl-cross/x86_64-linux-musl/include/stdbool.h \
  /home/enexis/tools/x86_64-linux-musl-cross/x86_64-linux-musl/include/libintl.h \
  scripts/kconfig/lkc_proto.h \

scripts/kconfig/mconf.o: $(deps_scripts/kconfig/mconf.o)

$(deps_scripts/kconfig/mconf.o):
