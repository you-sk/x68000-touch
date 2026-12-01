#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
cd work
device="${DEVICE_ID:?Set DEVICE_ID from xcrun devicectl list devices}"
team="${DEVELOPMENT_TEAM:?Set your Apple development team ID}"
bundle="${BUNDLE_ID:?Set a unique bundle identifier}"
make -C px68k-libretro -f Makefile.libretro -j8 platform=ios-arm64 MINVERSION=-miphoneos-version-min=15.0
cp px68k-libretro/px68k_libretro_ios.dylib RetroArch/pkg/apple/iOS/modules/
xcodebuild -project RetroArch/pkg/apple/RetroArch_iOS13.xcodeproj -scheme 'RetroArch iOS Debug' -configuration Debug -destination "id=$device" -derivedDataPath build -allowProvisioningUpdates DEVELOPMENT_TEAM="$team" IOS_BUNDLE_IDENTIFIER="$bundle" CODE_SIGN_STYLE=Automatic IPHONEOS_DEPLOYMENT_TARGET=17.0 build
app=$(find build/Build/Products/Debug-iphoneos -maxdepth 1 -name '*.app' -print -quit)
test -n "$app"
xcrun devicectl device install app --device "$device" "$app"
xcrun devicectl device process launch --device "$device" "$bundle"
