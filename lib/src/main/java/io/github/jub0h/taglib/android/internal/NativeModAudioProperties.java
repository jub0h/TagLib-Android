package io.github.jub0h.taglib.android.internal;

/** Immutable JNI transport for MOD-specific technical properties. */
final class NativeModAudioProperties {
    final long instrumentCount;
    final int lengthInPatterns;

    NativeModAudioProperties(long instrumentCount, int lengthInPatterns) {
        this.instrumentCount = instrumentCount;
        this.lengthInPatterns = lengthInPatterns;
    }
}
