# AUR binary package

This recipe repackages the verified official universal x86_64 Arch release.
It does not bundle ASR models or modify the user's configuration. Install only
one of the native package flavors at a time.

Regenerate the recipe and .SRCINFO on Arch Linux after a **stable** release:

    packaging/aur/update-bin.sh vX.Y.Z
    cd packaging/aur/vocotype-linux-bin
    makepkg --verifysource
    makepkg --cleanbuild --syncdeps

The recipe pins the release asset's SHA-256 from the upstream SHA256SUMS and
checks the private native runtime's original checksums during packaging.
It refuses release packages with install hooks that would need manual review.

To publish, the maintainer must have an AUR account with a registered SSH key,
verify the AUR server host key, and have permission for vocotype-linux-bin.
Clone the AUR Git repository, copy PKGBUILD and .SRCINFO into it, review the
diff, commit and push. Do not publish beta tags as stable updates.

Until the initial AUR upload succeeds, users can build the recipe locally
or continue installing the official release with pacman -U.
