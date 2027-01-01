plugins {
    id("com.android.library") version "9.5.3"
    id("io.github.tjokinen.android-bcv-bridge") version "0.2.0"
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
        testInstrumentationRunner = "androidx.test.runner.AndroidJUnitRunner"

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
            freeCompilerArgs.add("-Xexplicit-api=strict")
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

androidBcvBridge {
    variant.set("release")
    apiFile.set(layout.projectDirectory.file("api/lib.api"))
}

dependencies {
    androidTestImplementation("androidx.test:core:1.7.0")
    androidTestImplementation("androidx.test:runner:1.7.0")
    androidTestImplementation("androidx.test.ext:junit:1.3.0")
}
