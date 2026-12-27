package io.github.jub0h.taglib.android.internal;

/** Detached transport snapshot for one Matroska TrackEntry. */
public final class NativeMatroskaTrack {
    public final long[] unsignedValues;
    public final boolean[] unsignedPresent;
    public final double[] floatingValues;
    public final boolean[] floatingPresent;
    public final String[] strings;
    public final boolean[] flags;

    public NativeMatroskaTrack(long[] unsignedValues, boolean[] unsignedPresent,
            double[] floatingValues, boolean[] floatingPresent, String[] strings, boolean[] flags) {
        this.unsignedValues = unsignedValues.clone();
        this.unsignedPresent = unsignedPresent.clone();
        this.floatingValues = floatingValues.clone();
        this.floatingPresent = floatingPresent.clone();
        this.strings = strings.clone();
        this.flags = flags.clone();
    }
}
