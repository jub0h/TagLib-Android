package io.github.jub0h.taglib.android.internal;

/** Immutable JNI transport for Opus-specific technical properties. */
final class NativeOpusAudioProperties {
    final int opusVersion;
    final int inputSampleRate;
    final int outputGain;

    NativeOpusAudioProperties(int opusVersion, int inputSampleRate, int outputGain) {
        this.opusVersion = opusVersion;
        this.inputSampleRate = inputSampleRate;
        this.outputGain = outputGain;
    }
}
