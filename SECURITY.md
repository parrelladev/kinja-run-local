# Security and privacy

This page is for anyone who wants to check what the APK does before installing it. It says what we change in the original game, what goes over the network, and how to verify the file you downloaded.

## What goes over the network

| Connection | When | What for |
|---|---|---|
| `api.github.com` | each time the game opens | to ask which version is the latest. No account, no identifier: only the version you have, in the `User-Agent`. As with any site, GitHub sees your IP address |
| `github.com` | only if you tap **Download** or **What's new** | Android's download manager gets the new APK, or your browser opens the page |

Nothing else. Your progress stays in the private folder of the app and leaves only when you export a backup.

The original game carries about ten advertising and statistics tools (Facebook, AppLovin, Unity Ads, AppsFlyer, Firebase and others). Their code is still inside the APK, because the game was built around it, but since v3.2.0 they are kept off the network:

- [`NetGuard.java`](offline/java/local/kinja/NetGuard.java) runs before any of them and makes every connection from the Java side fail as if the phone had no internet, except the question to GitHub.
- The bridge does not let the game start its ads or the Google Play Games sign-in (`skip_ads_start` and `skip_play_games_sign_in`, in [`offline_bridge.cpp`](offline/native/offline_bridge.cpp)).
- Unity's own statistics and error reports are switched off ([`remove_splash_logos.py`](tools/assets/remove_splash_logos.py)).
- Firebase Analytics is deactivated and the advertising ID permission is gone ([`prepare_offline_lab.py`](tools/android/prepare_offline_lab.py)).

**How we checked:** on December 27, 2026, on an emulator, we listed the open connections of the app several times a second while it opened, and for 45 seconds after starting a run. A test copy made just before this protection reached 12 addresses in the first 12 seconds, GitHub included; the new one, only GitHub. This is an observation, not a proof: a tool with a network of its own could try something in a situation we did not see. If you find a connection that is not in the table, please tell us.

Versions up to v3.1.0 do not have this protection. Some tools hand their data to Google Play services, another app of the phone, which this list does not show; that is why Firebase Analytics and the sign-in are turned off at the source.

## What we change in the original APK

The starting point is Kinja Run 1.9.1, SHA-256 `7953eb369ba9b8c814c4736dac4a7e3aa116a5583837f6f12d795ea70c20595e`. The build refuses any other file. On top of it:

| What | Where to read |
|---|---|
| A native library that answers in place of the server | [`offline/native/`](offline/native/) |
| The Android side: start, backup, update notice, network guard | [`offline/java/`](offline/java/local/kinja/) |
| New screens, in HTML, stored in the APK | [`offline/assets/ui/`](offline/assets/ui/) |
| Changes to the app registration (name, permissions, what starts by itself) | [`prepare_offline_lab.py`](tools/android/prepare_offline_lab.py) |
| Packaging and signing | [`offline/build.ps1`](offline/build.ps1) |

The game's own code is not rewritten on disk; the library redirects some functions in memory while the game runs. The complete list is in the [maintenance guide](MAINTENANCE_GUIDE.md) (in Portuguese).

**Permissions:** we removed access to your files (`READ_EXTERNAL_STORAGE`) and to the advertising ID. We added one, `REQUEST_INSTALL_PACKAGES`, so Android can ask you whether to install an update you downloaded. The others are from the original game.

## Check the file you downloaded

1. **It is the file we published:** compare its SHA-256 with the one in the [release notes](https://github.com/parrelladev/kinja-run-local/releases/latest). In PowerShell: `Get-FileHash kinja-run-offline-v3.2.0.apk`.
2. **It was signed by us:** `apksigner verify --print-certs` must show the certificate SHA-256 `7508ca8dd3ad4914f42b7d6dbd537c564a78925fb8f41b76a905324220a75b3f`. The game makes both checks by itself on updates it downloads.

You cannot rebuild an identical file from this repository alone: the original APK and our signing key are not in it. With your own copy of the 1.9.1 APK you can build your version and compare the contents ([setup](docs/development/SETUP.md), in Portuguese).

## Report a problem

Use the [issues page](https://github.com/parrelladev/kinja-run-local/issues) or [Telegram](https://t.me/+qQOFTsU3Vyw0YWFh). Download the game only from the [releases page](https://github.com/parrelladev/kinja-run-local/releases): copies from elsewhere may have been changed.
