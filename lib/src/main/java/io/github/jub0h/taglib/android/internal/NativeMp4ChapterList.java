package io.github.jub0h.taglib.android.internal;

import java.util.Objects;

/** Immutable JNI transport for one MP4 chapter system snapshot. */
final class NativeMp4ChapterList {
    final int state;
    final String[] titles;
    final long[] startTimesMillis;
    final long[] durationMillis;

    NativeMp4ChapterList(
            int state,
            String[] titles,
            long[] startTimesMillis,
            long[] durationMillis
    ) {
        this.state = state;
        this.titles = Objects.requireNonNull(titles, "titles").clone();
        this.startTimesMillis = Objects.requireNonNull(startTimesMillis, "startTimesMillis").clone();
        this.durationMillis = Objects.requireNonNull(durationMillis, "durationMillis").clone();
        if (this.titles.length != this.startTimesMillis.length
                || this.titles.length != this.durationMillis.length) {
            throw new IllegalArgumentException("MP4 chapter arrays must have matching lengths.");
        }
        for (String title : this.titles) {
            Objects.requireNonNull(title, "chapter title");
        }
    }
}
