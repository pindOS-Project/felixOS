#!/bin/bash
# pkg-config wrapper: only serves stub libacl, everything else "not found"
export PKG_CONFIG_LIBDIR=/home/enexis/felixos/tools/stub-sysroot/lib/pkgconfig
exec /usr/bin/pkg-config "$@"
