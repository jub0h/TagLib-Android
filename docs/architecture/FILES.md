# Project File Registry

This document records the responsibilities of the files currently present in the repository.

It must be updated whenever the project structure or file responsibilities change.

## Root Configuration

| File | Responsibility |
|---|---|
| `settings.gradle.kts` | Defines plugin and dependency repositories, the root project name, and included modules. |
| `gradle.properties` | Defines global Gradle, AndroidX, and Kotlin build properties. |
| `README.md` | Documents the library's purpose, intended architecture, usage examples, compatibility, and licensing. |
| `LICENSE` | Contains the project's Apache License 2.0 terms for TagLib-Android code. |
| `THIRD_PARTY.md` | Records third-party components, versions, licenses, and distribution notices. |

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
| `lib/build.gradle.kts` | Configures the Android library module, SDK levels, Java/Kotlin targets, NDK version, supported ABIs, CMake integration, dependencies, and consumer R8 rules. |
| `lib/consumer-rules.pro` | Preserves the package-private JNI bridge, native method names, exception metadata, and transport DTO members from consumer-side R8 transformations. |
| `lib/src/main/assets/third_party/taglib-notice.txt` | Packages the TagLib 2.3.2 MPL-1.1 attribution and source-availability notice with the Android library. |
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
| `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeBridge.java` | Declares package-private native entry points, loads the JNI library on demand, and exposes an internal backend-version diagnostic. |
| `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeErrorCode.java` | Defines stable numeric error codes exchanged between JNI and the Java adapter. |
| `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeTagLibException.java` | Carries structured native error information, including code, operation, message, and optional POSIX errno. |
| `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeAudioProperties.java` | Transports common technical audio measurements from JNI to the Kotlin adapter. |
| `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeFormatInfo.java` | Transports detected format, MIME type, capabilities, and present tag types from JNI. |
| `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeTagSnapshot.java` | Transports common textual property keys, multivalue rows, and unsupported metadata as a detached snapshot. |
| `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeWriteResult.java` | Transports properties that the native TagLib implementation could not apply. |

## Native C++ Layer

| File | Responsibility |
|---|---|
| `lib/src/main/cpp/CMakeLists.txt` | Configures the Android native library, retrieves the exact TagLib `v2.3.2` source revision, and builds TagLib as a static dependency. |
| `lib/src/main/cpp/checked_fd_io_stream.h` | Declares the checked POSIX descriptor-backed implementation of TagLib's `IOStream` interface. |
| `lib/src/main/cpp/checked_fd_io_stream.cpp` | Implements positional reads/writes, checked seeking and truncation, block insertion/removal, EOF tracking, and sticky I/O errors. |
| `lib/src/main/cpp/native_bridge.cpp` | Implements JNI library initialization and the internal TagLib backend-version diagnostic. |

## Architecture Documentation

| File | Responsibility |
|---|---|
| `docs/architecture/FILES.md` | Maintains this source-of-truth inventory of repository files and their responsibilities. |

## Planned Structure

The following areas remain planned or incomplete:

- Kotlin adapter between the public API and the internal Java JNI contract.
- Translation from `NativeTagLibException` into the public Kotlin exception hierarchy.
- Native session registry with lifetime-safe opaque handles.
- Native implementations of metadata parsing and mutation JNI methods.
- Native working-copy creation, safe publication, and resource coordination.
- Context-independent public source-opening and working-directory policy alignment.
- Resource limits and immutable `OpenOptions` / `ResourceLimits` integration.
- Native format identification and parser admission.
- Integration tests against real audio files and adversarial inputs.
- Automated concurrency, interruption, recovery, and format round-trip tests.

The public source-opening API and initial descriptor/session lifecycle foundation are implemented in Kotlin.

The public audio metadata models and common metadata contracts are defined in Kotlin, but are not yet connected to a native parser.

The internal Java JNI contract and transport snapshots are declared in the Java source set. The native library is now configured to build TagLib 2.3.2 and contains the checked descriptor-backed stream implementation. Only JNI initialization and the backend-version diagnostic are implemented at this stage; metadata operations are not yet connected.

TagLib 2.3.2 is retrieved from its upstream `v2.3.2` Git tag during the native build. Its source is not vendored or modified by this project. The project selects the MPL-1.1 option from TagLib's dual license.

The native build targets `arm64-v8a` and `armeabi-v7a`. Actual Android ABI builds and device-level parser validation remain pending.

Planned entries describe future work, not implemented files.
