cmd_scripts/basic/fixdep := /home/enexis/tools/bin/x86_64-linux-musl-gcc -static -Wp,-MD,scripts/basic/.fixdep.d -O2 -static       -o scripts/basic/fixdep scripts/basic/fixdep.c  

deps_scripts/basic/fixdep := \
  scripts/basic/fixdep.c \
    $(wildcard include/config/his/driver.h) \
    $(wildcard include/config/my/option.h) \
    $(wildcard include/config/foo.h) \
    $(wildcard include/config/boom.h) \
    $(wildcard include/config/not.h) \
  /home/enexis/tools/x86_64-linux-musl-cross/x86_64-linux-musl/include/stdc-predef.h \
  /home/enexis/tools/x86_64-linux-musl-cross/x86_64-linux-musl/include/sys/types.h \
  /home/enexis/tools/x86_64-linux-musl-cross/x86_64-linux-musl/include/features.h \
  /home/enexis/tools/x86_64-linux-musl-cross/x86_64-linux-musl/include/bits/alltypes.h \
  /home/enexis/tools/x86_64-linux-musl-cross/x86_64-linux-musl/include/endian.h \
  /home/enexis/tools/x86_64-linux-musl-cross/x86_64-linux-musl/include/sys/select.h \
  /home/enexis/tools/x86_64-linux-musl-cross/x86_64-linux-musl/include/sys/stat.h \
  /home/enexis/tools/x86_64-linux-musl-cross/x86_64-linux-musl/include/bits/stat.h \
  /home/enexis/tools/x86_64-linux-musl-cross/x86_64-linux-musl/include/sys/mman.h \
  /home/enexis/tools/x86_64-linux-musl-cross/x86_64-linux-musl/include/bits/mman.h \
  /home/enexis/tools/x86_64-linux-musl-cross/x86_64-linux-musl/include/unistd.h \
  /home/enexis/tools/x86_64-linux-musl-cross/x86_64-linux-musl/include/bits/posix.h \
  /home/enexis/tools/x86_64-linux-musl-cross/x86_64-linux-musl/include/fcntl.h \
  /home/enexis/tools/x86_64-linux-musl-cross/x86_64-linux-musl/include/bits/fcntl.h \
  /home/enexis/tools/x86_64-linux-musl-cross/x86_64-linux-musl/include/string.h \
  /home/enexis/tools/x86_64-linux-musl-cross/x86_64-linux-musl/include/strings.h \
  /home/enexis/tools/x86_64-linux-musl-cross/x86_64-linux-musl/include/stdlib.h \
  /home/enexis/tools/x86_64-linux-musl-cross/x86_64-linux-musl/include/alloca.h \
  /home/enexis/tools/x86_64-linux-musl-cross/x86_64-linux-musl/include/stdio.h \
  /home/enexis/tools/x86_64-linux-musl-cross/x86_64-linux-musl/include/limits.h \
  /home/enexis/tools/x86_64-linux-musl-cross/x86_64-linux-musl/include/bits/limits.h \
  /home/enexis/tools/x86_64-linux-musl-cross/x86_64-linux-musl/include/ctype.h \
  /home/enexis/tools/x86_64-linux-musl-cross/x86_64-linux-musl/include/arpa/inet.h \
  /home/enexis/tools/x86_64-linux-musl-cross/x86_64-linux-musl/include/netinet/in.h \
  /home/enexis/tools/x86_64-linux-musl-cross/x86_64-linux-musl/include/inttypes.h \
  /home/enexis/tools/x86_64-linux-musl-cross/x86_64-linux-musl/include/stdint.h \
  /home/enexis/tools/x86_64-linux-musl-cross/x86_64-linux-musl/include/bits/stdint.h \
  /home/enexis/tools/x86_64-linux-musl-cross/x86_64-linux-musl/include/sys/socket.h \
  /home/enexis/tools/x86_64-linux-musl-cross/x86_64-linux-musl/include/bits/socket.h \

scripts/basic/fixdep: $(deps_scripts/basic/fixdep)

$(deps_scripts/basic/fixdep):
