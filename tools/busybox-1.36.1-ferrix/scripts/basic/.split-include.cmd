cmd_scripts/basic/split-include := /home/enexis/tools/bin/x86_64-linux-musl-gcc -static -Wp,-MD,scripts/basic/.split-include.d -O2 -static       -o scripts/basic/split-include scripts/basic/split-include.c  

deps_scripts/basic/split-include := \
  scripts/basic/split-include.c \
    $(wildcard include/config/foo.h) \
  /home/enexis/tools/x86_64-linux-musl-cross/x86_64-linux-musl/include/stdc-predef.h \
  /home/enexis/tools/x86_64-linux-musl-cross/x86_64-linux-musl/include/sys/stat.h \
  /home/enexis/tools/x86_64-linux-musl-cross/x86_64-linux-musl/include/features.h \
  /home/enexis/tools/x86_64-linux-musl-cross/x86_64-linux-musl/include/bits/alltypes.h \
  /home/enexis/tools/x86_64-linux-musl-cross/x86_64-linux-musl/include/bits/stat.h \
  /home/enexis/tools/x86_64-linux-musl-cross/x86_64-linux-musl/include/sys/types.h \
  /home/enexis/tools/x86_64-linux-musl-cross/x86_64-linux-musl/include/endian.h \
  /home/enexis/tools/x86_64-linux-musl-cross/x86_64-linux-musl/include/sys/select.h \
  /home/enexis/tools/x86_64-linux-musl-cross/x86_64-linux-musl/include/ctype.h \
  /home/enexis/tools/x86_64-linux-musl-cross/x86_64-linux-musl/include/errno.h \
  /home/enexis/tools/x86_64-linux-musl-cross/x86_64-linux-musl/include/bits/errno.h \
  /home/enexis/tools/x86_64-linux-musl-cross/x86_64-linux-musl/include/fcntl.h \
  /home/enexis/tools/x86_64-linux-musl-cross/x86_64-linux-musl/include/bits/fcntl.h \
  /home/enexis/tools/x86_64-linux-musl-cross/x86_64-linux-musl/include/stdio.h \
  /home/enexis/tools/x86_64-linux-musl-cross/x86_64-linux-musl/include/stdlib.h \
  /home/enexis/tools/x86_64-linux-musl-cross/x86_64-linux-musl/include/alloca.h \
  /home/enexis/tools/x86_64-linux-musl-cross/x86_64-linux-musl/include/string.h \
  /home/enexis/tools/x86_64-linux-musl-cross/x86_64-linux-musl/include/strings.h \
  /home/enexis/tools/x86_64-linux-musl-cross/x86_64-linux-musl/include/unistd.h \
  /home/enexis/tools/x86_64-linux-musl-cross/x86_64-linux-musl/include/bits/posix.h \

scripts/basic/split-include: $(deps_scripts/basic/split-include)

$(deps_scripts/basic/split-include):
