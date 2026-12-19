# TagLib-Android

An Android audio metadata library in Kotlin and C++ built on **TagLib 2.3.2**, designed around **data safety, automatic lifecycle management, and zero manual file-descriptor or `Context` leaks**.

## Design Principles

* **No manual `FileDescriptor` handling:** The public API accepts `File`, `String` (file path), or `Uri` (`file://` and `content://`). Resolution, duplication, usage, and closing are handled internally.
* **Safe writes (never mutating the original directly):** Edits operate on a persistent local working copy inside `noBackupFilesDir`.
  * For local paths (`File` / `String`), `save()` publishes via a new file in the target parent directory followed by an atomic `rename()` on the same filesystem.
  * For `content://` Uris, `save()` writes back using `"rw"` mode with explicit `ftruncate()` and post-write size verification.
* **Checked native I/O (`CheckedFdIOStream`):** Instead of relying solely on TagLib's default `FileStream`, the native layer uses a custom POSIX-backed stream (`pread` / `pwrite` / `ftruncate`) with sticky error state tracking to distinguish EOF from real I/O errors.
* **Session serialization & in-process coordination:** Each session serializes calls with a session mutex, and resource coordination helps detect concurrent modifications (`TagLibSourceChangedException`).
* **No `Context` retention:** The `Context` passed to `open(context, uri)` is only used during resolution at open time and is not retained by the returned session object.

## Quick Start

```kotlin
TagLib.open(file).use { audio ->
    // Audio technical properties
    val props = audio.audioProperties
    println("Duration: ${props.durationSeconds}s, Bitrate: ${props.bitrateKbps} kbps")

    // Tier 1: Common metadata (PropertyMap)
    audio.tag.title = "New Title"
    audio.tag.artist = "New Artist"

    // Tier 2: Embedded pictures
    val covers = audio.pictures

    // Tier 3: Format-specific metadata (e.g., MP3 ID3v2 / SYLT / POPM)
    val syncedLyrics = audio.asMp3()?.id3v2?.synchronizedLyrics

    // Persist changes (unsaved edits are discarded on close)
    audio.save()
}
```

> **Performance note:** Write operations involve full-file copies. Run `open()`, `save()`, and `close()` off the main thread (for example, on `Dispatchers.IO`).

## Layered API

1. **Common tags (`audio.tag`):** Backed by `PropertyMap` (multi-value lists, explicit reporting of unhandled properties, and convenience fields such as `title`, `artist`, `album`, `year`, and `track`).
2. **Complex structures (`audio.pictures`):** Embedded artwork (`EmbeddedPicture`) guarded by configurable resource limits.
3. **Format-specific APIs (`audio.asMp3()`, `audio.asFlac()`, `audio.asMp4()`, etc.):** Typed access to `ID3v1` / `ID3v2` (`USLT`, `SYLT`, `POPM`, `UFID`), `XiphComment`, `MP4` items and chapters (Nero and QuickTime), `APE` items, and more.

## Android `content://` Write Permissions

* **API 24–28:** Standard permission model (`WRITE_EXTERNAL_STORAGE` or system picker `Uri` access).
* **API 29+:** Throws `TagLibWritePermissionException` carrying the `IntentSender` when recoverable user permission is needed so your `Activity`/`Fragment` can launch it.
* **API 30+:** Supports batch permission requests via `requestWritePermission(uris)` backed by `MediaStore.createWriteRequest()`.

## Compatibility & Tooling

| Component | Version |
|---|---|
| `minSdk` | **24** |
| `compileSdk` / `targetSdk` | **37.2** |
| JDK | **17** |
| Kotlin | **2.4.21** |
| Android Gradle Plugin (AGP) | **9.5.3** |
| Gradle | **9.9.4** |
| NDK | **28.2.13676358 (r28)** |
| CMake | **3.22.1** |

## Licenses

* **Library code (Kotlin API + JNI/C++ bridge):** [Apache License 2.0](LICENSE).
* **TagLib 2.3.2:** Used under the **MPL 1.1** option of its dual license (MPL 1.1 / LGPL 2.1). TagLib sources are not modified or vendored in the repo; the build fetches tag `v2.3.2` from the upstream repository.

> Apache 2.0 applies to TagLib-Android's own JNI and API code, not to TagLib itself. See `NOTICE` / `THIRD-PARTY-LICENSES` for attribution details.
