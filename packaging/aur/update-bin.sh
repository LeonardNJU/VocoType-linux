#!/usr/bin/env bash
# Refresh the AUR recipe from a stable release; never push automatically.
set -euo pipefail
root=$(cd "$(dirname "$0")/../.." && pwd)
dest="$root/packaging/aur/vocotype-linux-bin"
repo=LeonardNJU/VocoType-linux
tag=${1:-$(gh release view --repo "$repo" --json tagName --jq .tagName)}
[[ "$tag" =~ ^v[0-9]+\.[0-9]+\.[0-9]+$ ]] || {
  echo "A stable version tag (vX.Y.Z) is required" >&2; exit 2;
}
version=${tag#v}
asset="vocotype-linux-${version}-1-x86_64.pkg.tar.zst"
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
gh release download "$tag" --repo "$repo" -p "$asset" -p SHA256SUMS -D "$work"
hash=$(awk -v asset="$asset" '$2==asset { print $1 }' "$work/SHA256SUMS")
[[ "$hash" =~ ^[0-9a-f]{64}$ ]]
printf '%s  %s\n' "$hash" "$work/$asset" | sha256sum -c -
bsdtar -xOf "$work/$asset" .PKGINFO > "$work/info"
grep -Fxq "pkgname = vocotype-linux" "$work/info"
grep -Fxq "pkgver = $version-1" "$work/info"
grep -Fxq "arch = x86_64" "$work/info"
if bsdtar -tf "$work/$asset" | grep -E '^(\./)?\.(INSTALL|CHANGELOG)$' > "$work/hooks"; then
  echo "Upstream now has install/changelog hooks; review recipe manually" >&2; exit 1
fi
mkdir -p "$dest"
{
  printf '%s\n' '# Maintainer: Leonard Li' 'pkgname=vocotype-linux-bin'
  printf 'pkgver=%s\npkgrel=1\n' "$version"
  printf '%s\n' "pkgdesc='Offline voice input for IBus and Fcitx 5 (official binary release)'" \
    "arch=('x86_64')" "url='https://github.com/LeonardNJU/VocoType-linux'"
  printf "license=("; awk -F' = ' '$1=="license" {printf "\x27%s\x27 ", $2}' "$work/info"; printf ')\n'
  printf "depends=("; awk -F' = ' '$1=="depend" {printf "\x27%s\x27 ", $2}' "$work/info"; printf ')\n'
  printf '%s\n' 'provides=("vocotype-linux=$pkgver" "vocotype-linux-runtime")' \
    "conflicts=('vocotype-linux' 'vocotype-linux-ibus' 'vocotype-linux-fcitx5')" \
    "options=('!strip' '!debug')" \
    'source=("https://github.com/LeonardNJU/VocoType-linux/releases/download/v${pkgver}/vocotype-linux-${pkgver}-1-x86_64.pkg.tar.zst")' \
    'noextract=("vocotype-linux-${pkgver}-1-x86_64.pkg.tar.zst")'
  printf "sha256sums=('%s')\n" "$hash"
  cat <<'PKG'

package() {
  bsdtar -xf "$srcdir/vocotype-linux-${pkgver}-1-x86_64.pkg.tar.zst" \
    -C "$pkgdir" --exclude .PKGINFO --exclude .BUILDINFO --exclude .MTREE
  (cd "$pkgdir/usr/lib/vocotype" && sha256sum -c .native-payload.sha256)
}
PKG
} > "$dest/PKGBUILD"
(cd "$dest" && makepkg --printsrcinfo > .SRCINFO)
