# Project File Registry

This document records the responsibilities of the files currently present in the repository.

It must be updated whenever the project structure or file responsibilities change.

## Root Configuration

| File | Responsibility |
|---|---|
| `settings.gradle.kts` | Defines plugin and dependency repositories, the root project name, and included modules. |
| `gradle.properties` | Defines global Gradle, AndroidX, and Kotlin build properties. |
| `README.md` | Documents the library's purpose, intended architecture, usage examples, compatibility, and licensing. |
| `LICENSE` | Contains the project's license terms. |

## Gradle Wrapper

| File | Responsibility |
|---|---|
| `gradlew` | Unix Gradle Wrapper launcher used by local environments and CI. |
| `gradlew.bat` | Windows Gradle Wrapper launcher. |
| `gradle/wrapper/gradle-wrapper.jar` | Gradle Wrapper bootstrap implementation. |
| `gradle/wrapper/gradle-wrapper.properties` | Defines the Gradle distribution used by the Wrapper. |

## GitHub Actions

| File | Responsibility |
|---|---|
| `.github/workflows/android-ci.yml` | Builds the Android library and runs Android Lint on pushes and pull requests targeting `main`, with manual execution support. |

## Library Module

| File | Responsibility |
|---|---|
| `lib/build.gradle.kts` | Configures the Android library module, namespace, SDK levels, Java/Kotlin compiler targets, and dependencies. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/TagLib.kt` | Provides the public entry point for opening local files, filesystem paths, and supported Android URIs. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/TagSession.kt` | Owns the opened parcel descriptor, serializes internal descriptor access with closure, and provides idempotent cleanup. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/TagLibException.kt` | Defines the initial public exception hierarchy for source, permission, and cleanup failures. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/AudioProperties.kt` | Defines the public immutable snapshot of common technical audio properties, including duration, bitrate, sample rate, and channel count. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/AudioFormatInfo.kt` | Defines public audio format, capability, and tag-family identifiers, together with an immutable format information snapshot. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/internal/FileSourceResolver.kt` | Resolves `File`, filesystem paths represented as files, `file://`, and `content://` sources into parcel descriptors. |

## Architecture Documentation

| File | Responsibility |
|---|---|
| `docs/architecture/FILES.md` | Maintains this source-of-truth inventory of repository files and their responsibilities. |

## Planned Structure

The following areas remain planned or incomplete:

- Public audio metadata API integration with the opened session.
- Public common tag models and format-specific metadata APIs.
- Internal Java API for communication with the JNI bridge.
- Read and write operations backed by TagLib.
- Internal working-copy and safe-publication management.
- Resource identity and cross-session coordination.
- JNI bridge and native session registry.
- Native C++ implementation.
- `CheckedFdIOStream`.
- TagLib 2.3.2 integration.
- Native build configuration for `arm64-v8a` and `armeabi-v7a`.
- Automated unit, integration, concurrency, and format round-trip tests.

The public source-opening API and initial descriptor/session lifecycle foundation are implemented in Kotlin. The public technical audio property and format information models are also defined in Kotlin, but are not yet populated by a native parser.

The internal Java API and JNI integration remain planned. No audio metadata parsing or read/write operations are implemented yet.

Planned entries describe future work, not implemented files.