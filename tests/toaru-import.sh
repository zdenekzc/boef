# toaru-import.sh - the files from the web that the builds for ToaruOS need, kept in _import/
#
# Read by tests/build-toaru-cmm.sh, tests/build-toaru-qt4.sh and tests/run-toaru.sh:
#   TOP=...                         the top directory of the repository
#   . "$TOP/tests/toaru-import.sh"
#   import_iso; import_src; ...
#
#   import_iso       _import/toaruos-2.3.2.iso     the release ISO (7 MB, GitHub)
#   import_src       _import/toaruos-src           git clone of the tag v2.3.2 with the submodules kuroko, bim
#   import_gcc       _import/gcc_local             the cross gcc 10.3.0 for ToaruOS with its libstdc++ (80 MB):
#                    one layer of the image toaruos/build-tools:1.99.x of Docker Hub, read by curl
#                    (no docker or podman); sets and exports TOARU_GCC_LOCAL unless it is given
#   import_libstdcxx _import/libstdcxx-static/x    libstdc++.a of the g++ of the host (Fedora: the package
#                    libstdc++-static of the same version, 1 MB, koji), when it is not installed
#   import_qt        _import/qt-embedded-linux-opensource-src-4.4.3.tar.gz (119 MB, download.qt.io)
#   import_qt_tools  _build/qt4/ref/bin/moc, uic, rcc - not on the web: compiled from the sources of
#                    import_qt (sh qt4/build-ref.sh, TOOLS_ONLY=1)
#
# What is there already is not downloaded again. A file is written as NAME.part, its sha256 is
# checked and only then it gets its name - an interrupted download is not taken for a complete one.
# Works in sh and bash, also with set -e and set -u.

IMPORT_DIR=$TOP/_import
IMPORT_ISO=$IMPORT_DIR/toaruos-2.3.2.iso
IMPORT_SRC=$IMPORT_DIR/toaruos-src
IMPORT_GCC=$IMPORT_DIR/gcc_local
IMPORT_QT=$IMPORT_DIR/qt-embedded-linux-opensource-src-4.4.3.tar.gz

import_die () { echo "toaru-import.sh: $*" >&2; exit 2; }
import_need () { command -v "$1" > /dev/null 2>&1 || import_die "missing $1 (sudo dnf install $2)"; }

import_check ()   # FILE SHA256 - the right contents?
{
   [ "$(sha256sum "$1" | cut -d' ' -f1)" = "$2" ]
}

import_file ()   # FILE SHA256 URL [options of curl ...]
{
   if_file=$1; if_sum=$2; if_url=$3; shift 3
   [ -s "$if_file" ] && return 0
   import_need curl curl
   mkdir -p "$IMPORT_DIR"
   echo "== downloading $(basename "$if_file") ($if_url)"
   curl -fL --retry 3 --connect-timeout 30 "$@" -o "$if_file.part" "$if_url" || import_die "download failed: $if_url"
   import_check "$if_file.part" "$if_sum" || import_die "wrong sha256 of $if_file.part (expected $if_sum)"
   mv "$if_file.part" "$if_file"
}

import_iso ()
{
   import_file "$IMPORT_ISO" b1dc51bd48f2b4613237185c9acb1a9beb13ab6acdd2e01d9722f77343e4c9ea \
      https://github.com/klange/toaruos/releases/download/v2.3.2/image.iso
}

import_src ()
{
   if [ ! -d "$IMPORT_SRC" ]
   then
      import_need git git
      mkdir -p "$IMPORT_DIR"
      rm -rf "$IMPORT_DIR/toaruos-src.part"
      echo "== git clone of ToaruOS v2.3.2"
      git clone -q --depth 1 --branch v2.3.2 -c advice.detachedHead=false \
         https://github.com/klange/toaruos.git "$IMPORT_DIR/toaruos-src.part" || import_die "git clone of ToaruOS failed"
      mv "$IMPORT_DIR/toaruos-src.part" "$IMPORT_SRC"
   fi
   # kuroko, bim: toaru-compile/build-kuroko.sh
   if [ ! -f "$IMPORT_SRC/kuroko/README.md" ] || [ ! -f "$IMPORT_SRC/bim/README.md" ]
   then
      import_need git git
      echo "== the submodules kuroko and bim of ToaruOS"
      git -C "$IMPORT_SRC" submodule -q update --init --depth 1 kuroko bim || import_die "the submodules kuroko, bim of $IMPORT_SRC failed"
   fi
}

import_gcc ()
{
   if [ -n "${TOARU_GCC_LOCAL:-}" ]
   then
      [ -d "$TOARU_GCC_LOCAL" ] || import_die "TOARU_GCC_LOCAL=$TOARU_GCC_LOCAL does not exist (without it: _import/gcc_local is downloaded)"
      export TOARU_GCC_LOCAL
      return 0
   fi
   if [ ! -d "$IMPORT_GCC" ]
   then
      # the name of the layer is its sha256; the registry wants a token, also for an anonymous reader
      ig_layer=450691d0bfee747881ec74965d2d5d5187c2e07295c52a3c567fefa8d0de1d8d
      ig_tgz=$IMPORT_DIR/gcc_local-layer.tar.gz
      if [ ! -s "$ig_tgz" ]
      then
         import_need curl curl
         import_need python3 python3
         ig_token=$(curl -fsSL --retry 3 "https://auth.docker.io/token?service=registry.docker.io&scope=repository:toaruos/build-tools:pull" |
                    python3 -Ic 'import json, sys; print (json.load (sys.stdin) ["token"])') || import_die "no token of Docker Hub (auth.docker.io)"
         import_file "$ig_tgz" $ig_layer "https://registry-1.docker.io/v2/toaruos/build-tools/blobs/sha256:$ig_layer" \
            -H "Authorization: Bearer $ig_token"
      fi
      echo "== unpacking the cross gcc for ToaruOS into $IMPORT_GCC"
      rm -rf "$IMPORT_DIR/gcc_local.part"
      mkdir -p "$IMPORT_DIR/gcc_local.part"
      tar -xzf "$ig_tgz" --no-same-owner -C "$IMPORT_DIR/gcc_local.part" --strip-components=2 root/gcc_local || import_die "cannot unpack $ig_tgz"
      [ -f "$IMPORT_DIR/gcc_local.part/x86_64-pc-toaru/include/c++/10.3.0/vector" ] &&
      [ -f "$IMPORT_DIR/gcc_local.part/x86_64-pc-toaru/lib/libstdc++.a" ] || import_die "no libstdc++ of gcc 10.3.0 in $ig_tgz"
      mv "$IMPORT_DIR/gcc_local.part" "$IMPORT_GCC"
   fi
   TOARU_GCC_LOCAL=$IMPORT_GCC
   export TOARU_GCC_LOCAL
}

import_libstdcxx ()
{
   [ -f "$(g++ -print-file-name=libstdc++.a)" ] && return 0
   is_dir=$IMPORT_DIR/libstdcxx-static
   is_hint="no libstdc++.a of g++: install it (sudo dnf install libstdc++-static)"
   command -v rpm > /dev/null 2>&1 && [ -f /etc/fedora-release ] || import_die "$is_hint"
   is_name=$(rpm -q --qf '%{VERSION}-%{RELEASE}.%{ARCH}' gcc-c++) || import_die "$is_hint"
   is_path=$(rpm -q --qf '%{VERSION}/%{RELEASE}/%{ARCH}' gcc-c++)
   is_rpm=$is_dir/libstdc++-static-$is_name.rpm
   [ -f "$is_rpm" ] && [ -d "$is_dir/x" ] && return 0
   import_need curl curl
   import_need rpm2cpio rpm
   import_need cpio cpio
   mkdir -p "$is_dir"
   echo "== downloading $(basename "$is_rpm")"
   curl -fL --retry 3 --connect-timeout 30 -o "$is_rpm.part" \
      "https://kojipkgs.fedoraproject.org/packages/gcc/$is_path/$(basename "$is_rpm")" || import_die "download failed; $is_hint"
   # (no fixed sha256, the version is the one of the host: the digests inside the package)
   rpm -K --nosignature "$is_rpm.part" > /dev/null || import_die "damaged package $is_rpm.part"
   rm -rf "$is_dir/x"   # (of an older g++)
   mkdir -p "$is_dir/x.part"
   (cd "$is_dir/x.part" && rpm2cpio "$is_rpm.part" | cpio -idm --quiet --no-absolute-filenames) || import_die "cannot unpack $is_rpm.part"
   ls "$is_dir"/x.part/usr/lib/gcc/*/*/libstdc++.a > /dev/null 2>&1 || import_die "no libstdc++.a in $is_rpm.part"
   mv "$is_dir/x.part" "$is_dir/x"
   mv "$is_rpm.part" "$is_rpm"
}

import_qt ()
{
   import_file "$IMPORT_QT" f405a616f84fe0abb06afe30b0b27283e5ac18e0e63c9c46a1c918a8204c4669 \
      https://download.qt.io/archive/qt/4.4/qt-embedded-linux-opensource-src-4.4.3.tar.gz
}

import_qt_tools ()
{
   it_bin=${BOEF:-$TOP}/_build/qt4/ref/bin
   [ -x "${MOC:-$it_bin/moc}" ] && [ -x "${UIC:-$it_bin/uic}" ] && [ -x "${RCC:-$it_bin/rcc}" ] && return 0
   [ "$it_bin" = "$TOP/_build/qt4/ref/bin" ] || import_die "missing moc, uic, rcc in $it_bin (BOEF)"
   import_qt
   echo "== moc, uic and rcc of Qt 4.4.3 (qt4/build-ref.sh, log in _build/qt4/ref)"
   TOOLS_ONLY=1 sh "$TOP/qt4/build-ref.sh" || import_die "the build of moc, uic, rcc failed"
}
