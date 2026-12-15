#!/bin/sh
# Kontrola RPM zavislosti pro sestaveni a spusteni KDevelop pluginu klanguage.

set -eu

if test -r /etc/os-release; then
   . /etc/os-release
fi

if test "${ID:-}" != fedora; then
   printf '%s\n' 'SKIP: kontrola RPM zavislosti je urcena pro Fedoru.'
   exit 0
fi

packages='gcc-c++ make python3 pkgconf-pkg-config
kdevelop kdevelop-devel
kf6-ktexteditor-devel kf6-threadweaver-devel
qt6-qtbase-devel qt6-qttools-devel qt6-qt5compat-devel
shared-mime-info'

missing=
for package in $packages; do
   if ! rpm -q "$package" >/dev/null 2>&1; then
      missing="$missing $package"
   fi
done

if test -n "$missing"; then
   printf '%s\n' 'CHYBI Fedora balicky pro klanguage:' >&2
   for package in $missing; do
      printf '  %s\n' "$package" >&2
   done
   printf 'Nainstalujte je:\n  sudo dnf install%s\n' "$missing" >&2
   exit 1
fi

for module in Qt6Widgets Qt6Designer Qt6DBus Qt6Core5Compat; do
   if ! pkg-config --exists "$module"; then
      printf 'CHYBI pkg-config modul %s.\n' "$module" >&2
      exit 1
   fi
done

for command in g++ make python3 kdevelop update-mime-database; do
   if ! command -v "$command" >/dev/null 2>&1; then
      printf 'CHYBI program %s.\n' "$command" >&2
      exit 1
   fi
done

printf '%s\n' 'OK: Fedora balicky a nastroje pro klanguage jsou k dispozici.'
