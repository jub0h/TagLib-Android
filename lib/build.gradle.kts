plugins {
    id("com.android.library") version "9.6.0-rc01"
}

val taglibAndroidVersion = providers.gradleProperty("taglibAndroidVersion")
    .orElse("0.0.0-dev")
    .get()
require(taglibAndroidVersion.matches(Regex("[0-9A-Za-z][0-9A-Za-z.+-]*"))) {
    "taglibAndroidVersion must contain only version-safe characters."
}

android {
    namespace = "io.github.jub0h.taglib.android"

    compileSdk {
        version = release(37) {
            minorApiLevel = 2
        }
    }

    ndkVersion = "30.0.16248370"

    buildFeatures {
        buildConfig = true
    }

    defaultConfig {
        buildConfigField("String", "BINDING_VERSION", "\"$taglibAndroidVersion\"")
        minSdk = 24

        ndk {
            abiFilters += setOf("arm64-v8a", "armeabi-v7a", "x86_64", "x86")
        }

        consumerProguardFiles("consumer-rules.pro")
    }

    compileOptions {
        sourceCompatibility = JavaVersion.VERSION_17
        targetCompatibility = JavaVersion.VERSION_17
    }

    kotlin {
        compilerOptions {
            jvmTarget.set(org.jetbrains.kotlin.gradle.dsl.JvmTarget.JVM_17)
        }
    }

    externalNativeBuild {
        cmake {
            path = file("src/main/cpp/CMakeLists.txt")
            version = "4.5.2"
        }
    }
}

dependencies {
    implementation("org.jetbrains.kotlinx:kotlinx-coroutines-core:1.11.0")
    implementation("org.jetbrains.kotlinx:kotlinx-coroutines-android:1.11.0")
    implementation("com.google.android.material:material:1.14.0")
    implementation("androidx.core:core-ktx:1.19.1")
}
