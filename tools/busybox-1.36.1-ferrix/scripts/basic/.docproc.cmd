cmd_scripts/basic/docproc := /home/enexis/tools/bin/x86_64-linux-musl-gcc -static -Wp,-MD,scripts/basic/.docproc.d -O2 -static       -o scripts/basic/docproc scripts/basic/docproc.c  

deps_scripts/basic/docproc := \
  scripts/basic/docproc.c \
  /home/enexis/tools/x86_64-linux-musl-cross/x86_64-linux-musl/include/stdc-predef.h \
  /home/enexis/tools/x86_64-linux-musl-cross/x86_64-linux-musl/include/stdio.h \
  /home/enexis/tools/x86_64-linux-musl-cross/x86_64-linux-musl/include/features.h \
  /home/enexis/tools/x86_64-linux-musl-cross/x86_64-linux-musl/include/bits/alltypes.h \
  /home/enexis/tools/x86_64-linux-musl-cross/x86_64-linux-musl/include/stdlib.h \
  /home/enexis/tools/x86_64-linux-musl-cross/x86_64-linux-musl/include/alloca.h \
  /home/enexis/tools/x86_64-linux-musl-cross/x86_64-linux-musl/include/string.h \
  /home/enexis/tools/x86_64-linux-musl-cross/x86_64-linux-musl/include/strings.h \
  /home/enexis/tools/x86_64-linux-musl-cross/x86_64-linux-musl/include/ctype.h \
  /home/enexis/tools/x86_64-linux-musl-cross/x86_64-linux-musl/include/unistd.h \
  /home/enexis/tools/x86_64-linux-musl-cross/x86_64-linux-musl/include/bits/posix.h \
  /home/enexis/tools/x86_64-linux-musl-cross/x86_64-linux-musl/include/limits.h \
  /home/enexis/tools/x86_64-linux-musl-cross/x86_64-linux-musl/include/bits/limits.h \
  /home/enexis/tools/x86_64-linux-musl-cross/x86_64-linux-musl/include/sys/types.h \
  /home/enexis/tools/x86_64-linux-musl-cross/x86_64-linux-musl/include/endian.h \
  /home/enexis/tools/x86_64-linux-musl-cross/x86_64-linux-musl/include/sys/select.h \
  /home/enexis/tools/x86_64-linux-musl-cross/x86_64-linux-musl/include/sys/wait.h \
  /home/enexis/tools/x86_64-linux-musl-cross/x86_64-linux-musl/include/signal.h \
  /home/enexis/tools/x86_64-linux-musl-cross/x86_64-linux-musl/include/bits/signal.h \
  /home/enexis/tools/x86_64-linux-musl-cross/x86_64-linux-musl/include/sys/resource.h \
  /home/enexis/tools/x86_64-linux-musl-cross/x86_64-linux-musl/include/sys/time.h \
  /home/enexis/tools/x86_64-linux-musl-cross/x86_64-linux-musl/include/bits/resource.h \

scripts/basic/docproc: $(deps_scripts/basic/docproc)

$(deps_scripts/basic/docproc):
