package io.github.jub0h.taglib.android.internal;

/** Detached EBML inspection result. */
public final class NativeMatroskaEbmlSnapshot {
    public final boolean complete;
    public final NativeMatroskaEbmlElement[] elements;

    public NativeMatroskaEbmlSnapshot(boolean complete, NativeMatroskaEbmlElement[] elements) {
        this.complete = complete;
        this.elements = elements.clone();
    }
}
