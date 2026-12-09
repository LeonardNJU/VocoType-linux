#!/usr/bin/env bash
set -euo pipefail
ROOT=$(cd "$(dirname "$0")/../.." && pwd)
OUTPUT="$ROOT/build/flatpak-vocotype-addon"
INSTALL=false
BRANCH=stable
while (( $# )); do
  case "$1" in
    --output) OUTPUT=$2; shift 2 ;;
    --install) INSTALL=true; shift ;;
    --branch) BRANCH=${2:?missing branch}; shift 2 ;;
    -h|--help) echo "Usage: $0 [--output DIR] [--branch stable|master] [--install]"; exit 0 ;;
    *) echo "Unknown argument: $1" >&2; exit 2 ;;
  esac
done
case "$BRANCH" in stable|master) ;; *) echo "Unsupported Fcitx5 branch: $BRANCH" >&2; exit 2 ;; esac
command -v flatpak >/dev/null || { echo "Install flatpak first." >&2; exit 78; }
command -v flatpak-builder >/dev/null || {
  echo "Install flatpak-builder first." >&2; exit 78;
}
mkdir -p "$OUTPUT"
OUTPUT=$(realpath "$OUTPUT")
STAGING=$(mktemp -d)
trap 'rm -rf "$STAGING"' EXIT
mkdir -p "$STAGING/source/src/integrations/fcitx5" "$STAGING/source/src/common"
mkdir -p "$STAGING/bridges"
cp "$ROOT/VERSION" "$STAGING/source/"
cp -a "$ROOT/src/integrations/fcitx5/module" "$STAGING/source/src/integrations/fcitx5/"
cp -a "$ROOT/src/integrations/fcitx5/common" "$STAGING/source/src/integrations/fcitx5/"
cp -a "$ROOT/src/common/include" "$STAGING/source/src/common/"
cp "$ROOT/packaging/flatpak/host-recorder.sh" "$STAGING/bridges/"
cp "$ROOT/packaging/flatpak/host-backend.sh" "$STAGING/bridges/"
cp "$ROOT/packaging/flatpak/host-settings.sh" "$STAGING/bridges/"
cp "$ROOT/src/integrations/fcitx5/data/vocotype.conf" "$STAGING/bridges/"
manifest="$STAGING/org.fcitx.Fcitx5.Addon.VocoType.yaml"
sed -e "s/^branch: stable$/branch: $BRANCH/" \
    -e "s/^runtime-version: stable$/runtime-version: $BRANCH/" \
    "$ROOT/packaging/flatpak/org.fcitx.Fcitx5.Addon.VocoType.yaml" > "$manifest"
if [[ "$INSTALL" == true ]]; then
  flatpak info --user "org.fcitx.Fcitx5//$BRANCH" >/dev/null || {
    echo "Install the matching Fcitx5 branch in your user Flatpak installation first." >&2
    exit 78
  }
fi
flatpak-builder --user --force-clean --repo="$OUTPUT/repo" "$OUTPUT/build" "$manifest"
bundle="$OUTPUT/org.fcitx.Fcitx5.Addon.VocoType-$BRANCH.flatpak"
flatpak build-bundle --runtime "$OUTPUT/repo" "$bundle" org.fcitx.Fcitx5.Addon.VocoType "$BRANCH"
if [[ "$INSTALL" == true ]]; then
  # A local bundle is explicitly trusted by the caller; do not create a
  # persistent unsigned remote or accidentally install a different branch.
  flatpak install --user --noninteractive --or-update --bundle "$bundle"
fi
echo "Addon bundle: $bundle"
echo "Addon repository: $OUTPUT/repo"
echo "Host setup and permissions: docs/integrations/flatpak-fcitx5.md"
