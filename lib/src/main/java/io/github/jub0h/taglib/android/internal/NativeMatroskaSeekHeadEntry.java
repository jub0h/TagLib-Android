package io.github.jub0h.taglib.android.internal;

/** Detached transport snapshot for one SeekHead entry. */
public final class NativeMatroskaSeekHeadEntry {
    public final int elementId;
    public final long relativePosition;
    public final long absolutePosition;
    public final boolean hasAbsolutePosition;

    public NativeMatroskaSeekHeadEntry(int elementId, long relativePosition,
            long absolutePosition, boolean hasAbsolutePosition) {
        this.elementId = elementId;
        this.relativePosition = relativePosition;
        this.absolutePosition = absolutePosition;
        this.hasAbsolutePosition = hasAbsolutePosition;
    }
}
