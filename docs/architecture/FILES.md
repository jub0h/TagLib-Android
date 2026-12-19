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
| `lib/build.gradle.kts` | Configures the Android library module, namespace, SDK levels, Java/Kotlin compiler targets, dependencies, and consumer R8 rules. |
| `lib/consumer-rules.pro` | Preserves the package-private JNI bridge, native method names, exception metadata, and transport DTO members from consumer-side R8 transformations. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/TagLib.kt` | Provides the public entry point for opening local files, filesystem paths, and supported Android URIs. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/TagSession.kt` | Owns the opened parcel descriptor, serializes internal descriptor access with closure, and provides idempotent cleanup. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/TagLibException.kt` | Defines the initial public exception hierarchy for source, permission, and cleanup failures. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/AudioProperties.kt` | Defines the public immutable snapshot of common technical audio properties, including duration, bitrate, sample rate, and channel count. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/AudioFormatInfo.kt` | Defines public audio format, capability, and tag-family identifiers, together with an immutable format information snapshot. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/AudioTag.kt` | Defines the public contract for common textual metadata, immutable property snapshots, unsupported metadata inspection, explicit unsupported-data removal, and convenience fields. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/TagWriteResult.kt` | Defines the immutable result returned when common metadata properties cannot all be applied. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/internal/FileSourceResolver.kt` | Resolves `File`, filesystem paths represented as files, `file://`, and `content://` sources into parcel descriptors. |

## Internal Java JNI Contract

| File | Responsibility |
|---|---|
| `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeBridge.java` | Declares the package-private static native entry points for opening, querying, modifying, saving, and closing native sessions. |
| `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeErrorCode.java` | Defines stable numeric error codes exchanged between JNI and the Java adapter. |
| `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeTagLibException.java` | Carries structured native error information, including code, operation, message, and optional POSIX errno. |
| `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeAudioProperties.java` | Transports common technical audio measurements from JNI to the Kotlin adapter. |
| `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeFormatInfo.java` | Transports detected format, MIME type, capabilities, and present tag types from JNI. |
| `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeTagSnapshot.java` | Transports common textual property keys, multivalue rows, and unsupported metadata as a detached snapshot. |
| `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeWriteResult.java` | Transports properties that the native TagLib implementation could not apply. |

## Architecture Documentation

| File | Responsibility |
|---|---|
| `docs/architecture/FILES.md` | Maintains this source-of-truth inventory of repository files and their responsibilities. |

## Planned Structure

The following areas remain planned or incomplete:

- Kotlin adapter between the public API and the internal Java JNI contract.
- Translation from `NativeTagLibException` into the public Kotlin exception hierarchy.
- Native implementations of the declared JNI methods.
- Native library loading and initialization.
- Internal working-copy and safe-publication management.
- Resource identity and cross-session coordination.
- JNI native session registry and lifetime-safe handle resolution.
- Native C++ implementation.
- `CheckedFdIOStream`.
- TagLib 2.3.2 integration.
- Native build configuration for `arm64-v8a` and `armeabi-v7a`.
- Automated unit, integration, concurrency, and format round-trip tests.

The public source-opening API and initial descriptor/session lifecycle foundation are implemented in Kotlin.

The public technical audio property and format information models are defined in Kotlin, but are not yet populated by a native parser.

The common metadata API contract and write-result model are defined in Kotlin. They are not yet connected to `TagSession` or backed by TagLib operations.

The internal Java JNI contract, structured native error model, and transport snapshots are declared. They do not yet have native implementations and are not called by the public API.

No native library is currently loaded. Audio metadata parsing, tag modification, file saving, and publication operations remain unimplemented.

Planned entries describe future work, not implemented files.