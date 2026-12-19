# Project File Registry

This document records the responsibilities of the files currently present in the repository.

It must be updated whenever the project structure or file responsibilities change.

## Root Configuration

| File | Responsibility |
|---|---|
| `settings.gradle.kts` | Defines plugin and dependency repositories, the root project name, and included modules. |
| `build.gradle.kts` | Declares the root buildscript classpath, including the Kotlin Gradle plugin. |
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
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/Library.kt` | Contains the current initial demonstration class. It is not yet the final public TagLib API. |
| `lib/src/main/res/values/strings.xml` | Contains the module's current Android string resources. |

## Architecture Documentation

| File | Responsibility |
|---|---|
| `docs/architecture/FILES.md` | Maintains this source-of-truth inventory of repository files and their responsibilities. |

## Planned Structure

The following areas are part of the intended architecture but are not yet present in the repository:

- Public Kotlin API.
- Internal Kotlin source and descriptor resolution.
- Session and resource coordination.
- JNI bridge.
- Native C++ implementation.
- `CheckedFdIOStream`.
- TagLib 2.3.2 integration.
- Native build configuration for the supported Android ABIs.
- Automated unit, integration, concurrency, and format round-trip tests.

These entries describe planned work, not implemented files.
