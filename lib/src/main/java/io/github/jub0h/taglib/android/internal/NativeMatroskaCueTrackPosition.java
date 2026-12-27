package io.github.jub0h.taglib.android.internal;

/** Detached transport snapshot for one CueTrackPositions element. */
public final class NativeMatroskaCueTrackPosition {
    public final long[] values;
    public final boolean[] present;
    public final long[] referenceTimes;

    public NativeMatroskaCueTrackPosition(long[] values, boolean[] present, long[] referenceTimes) {
        this.values = values.clone();
        this.present = present.clone();
        this.referenceTimes = referenceTimes.clone();
    }
}
