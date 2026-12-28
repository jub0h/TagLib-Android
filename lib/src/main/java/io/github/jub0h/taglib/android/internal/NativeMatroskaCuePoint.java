package io.github.jub0h.taglib.android.internal;

/** Detached transport snapshot for one CuePoint. */
final class NativeMatroskaCuePoint {
    public final long timeTicks;
    public final NativeMatroskaCueTrackPosition[] positions;

    public NativeMatroskaCuePoint(long timeTicks, NativeMatroskaCueTrackPosition[] positions) {
        this.timeTicks = timeTicks;
        this.positions = positions.clone();
    }
}
