package io.github.jub0h.taglib.android.id3.v2

import java.util.ArrayList
import java.util.Collections

/**
 * Detached semantic representation of an ID3v2 frame.
 *
 * All public TagLib 2.3.2 ID3v2 frame families have typed models. Unknown IDs
 * and malformed recognized payloads remain available as [Opaque] raw snapshots.
 */
public sealed class Id3v2TypedFrame(
    public open val frameId: String,
    public open val kind: Id3v2FrameKind
) {
    /** A text-identification frame (T***), including user-defined TXXX. */
    public class Text(
        override val frameId: String,
        values: List<String>,
        public val encoding: Int = 3,
        public val description: String? = null
    ) : Id3v2TypedFrame(frameId, Id3v2FrameKind.TEXT) {
        private val valueSnapshot = Collections.unmodifiableList(ArrayList(values))
        public val values: List<String> get() = valueSnapshot

        init {
            require(frameId.length == 4 && frameId.startsWith("T") &&
                frameId.all { it in 'A'..'Z' || it in '0'..'9' })
            require(encoding in 0..3)
            require(valueSnapshot.none { it.indexOf('\u0000') >= 0 })
            require(description == null || description.indexOf('\u0000') < 0)
            require(frameId == "TXXX" || description == null)
            require(frameId != "TXXX" || description != null)
        }
    }

    /** A URL-link frame (W***), including user-defined WXXX. */
    public data class Url(
        override val frameId: String,
        val url: String,
        val description: String? = null,
        val encoding: Int = 3
    ) : Id3v2TypedFrame(frameId, Id3v2FrameKind.URL) {
        init {
            require(frameId.length == 4 && frameId.startsWith("W") &&
                frameId.all { it in 'A'..'Z' || it in '0'..'9' })
            require(encoding in 0..3)
            require(url.indexOf('\u0000') < 0)
            require(description == null || description.indexOf('\u0000') < 0)
            require(frameId == "WXXX" || description == null)
            require(frameId != "WXXX" || description != null)
        }
    }

    /** A COMM frame. */
    public data class Comment(
        val language: String,
        val description: String,
        val text: String,
        val encoding: Int = 3
    ) : Id3v2TypedFrame("COMM", Id3v2FrameKind.COMMENT) {
        init {
            require(language.length == 3 && language.all { it in 'a'..'z' || it in 'A'..'Z' })
            require(encoding in 0..3)
            require(description.indexOf('\u0000') < 0 && text.indexOf('\u0000') < 0)
        }
    }

    /** An USLT frame. Synchronized lyrics (SYLT) remain opaque. */
    public data class Lyrics(
        val language: String,
        val description: String,
        val text: String,
        val encoding: Int = 3
    ) : Id3v2TypedFrame("USLT", Id3v2FrameKind.LYRICS) {
        init {
            require(language.length == 3 && language.all { it in 'a'..'z' || it in 'A'..'Z' })
            require(encoding in 0..3)
            require(description.indexOf('\u0000') < 0 && text.indexOf('\u0000') < 0)
        }
    }

    /** An APIC frame. Binary image data is defensively copied on input and output. */
    public class Picture(
        public val mimeType: String,
        public val pictureType: Int,
        public val description: String,
        imageData: ByteArray,
        public val encoding: Int = 3
    ) : Id3v2TypedFrame("APIC", Id3v2FrameKind.PICTURE) {
        private val imageBytes = imageData.clone()
        public val imageData: ByteArray get() = imageBytes.clone()

        init {
            require(mimeType.isNotBlank() && mimeType.indexOf('\u0000') < 0)
            require(pictureType in 0..255)
            require(description.indexOf('\u0000') < 0)
            require(encoding in 0..3)
            require(imageBytes.isNotEmpty())
        }
    }

    /** A SYLT frame containing synchronized text segments. */
    public class SynchronizedLyrics(
        public val language: String,
        public val timestampFormat: Int,
        public val contentType: Int,
        public val description: String,
        segments: List<SynchronizedLyricSegment>,
        public val encoding: Int = 3
    ) : Id3v2TypedFrame("SYLT", Id3v2FrameKind.SYNCHRONIZED_LYRICS) {
        private val segmentSnapshot = Collections.unmodifiableList(ArrayList(segments))
        public val segments: List<SynchronizedLyricSegment> get() = segmentSnapshot
        init {
            require(language.length == 3 && language.all { it in 'a'..'z' || it in 'A'..'Z' })
            require(timestampFormat in 1..2 && contentType in 0..8 && encoding in 0..3)
            require(description.indexOf('\u0000') < 0)
            require(segmentSnapshot.none { it.text.indexOf('\u0000') >= 0 })
        }
    }

    public data class SynchronizedLyricSegment(val text: String, val timestamp: Long) {
        init { require(timestamp in 0L..0xFFFFFFFFL) }
    }

    public class Identifier(public val owner: String, identifier: ByteArray) :
        Id3v2TypedFrame("UFID", Id3v2FrameKind.UNIQUE_IDENTIFIER) {
        private val bytes = identifier.clone()
        public val identifier: ByteArray get() = bytes.clone()
        init { require(owner.indexOf('\u0000') < 0) }
    }

    public class Popularimeter(public val email: String, public val rating: Int, counter: ByteArray) :
        Id3v2TypedFrame("POPM", Id3v2FrameKind.POPULARIMETER) {
        private val bytes = counter.clone()
        public val counter: ByteArray get() = bytes.clone()
        init {
            require(email.indexOf('\u0000') < 0)
            require(rating in 0..255)
        }
    }

    public class Private(public val owner: String, data: ByteArray) :
        Id3v2TypedFrame("PRIV", Id3v2FrameKind.PRIVATE) {
        private val bytes = data.clone()
        public val data: ByteArray get() = bytes.clone()
        init { require(owner.indexOf('\u0000') < 0) }
    }

    public class EncapsulatedObject(
        public val mimeType: String,
        public val fileName: String,
        public val description: String,
        objectData: ByteArray,
        public val encoding: Int = 3
    ) : Id3v2TypedFrame("GEOB", Id3v2FrameKind.ENCAPSULATED_OBJECT) {
        private val bytes = objectData.clone()
        public val objectData: ByteArray get() = bytes.clone()
        init {
            require(mimeType.indexOf('\u0000') < 0 && fileName.indexOf('\u0000') < 0)
            require(description.indexOf('\u0000') < 0 && encoding in 0..3)
        }
    }

    public data class Ownership(
        val price: String,
        val purchaseDate: String,
        val seller: String,
        val encoding: Int = 3
    ) : Id3v2TypedFrame("OWNE", Id3v2FrameKind.OWNERSHIP) {
        init {
            require(price.indexOf('\u0000') < 0 && purchaseDate.length == 8)
            require(purchaseDate.all { it in '0'..'9' })
            require(seller.indexOf('\u0000') < 0 && encoding in 0..3)
        }
    }

    public class RelativeVolume(
        public val identification: String,
        channels: List<RelativeVolumeChannel>
    ) : Id3v2TypedFrame("RVA2", Id3v2FrameKind.RELATIVE_VOLUME) {
        private val channelSnapshot = Collections.unmodifiableList(ArrayList(channels))
        public val channels: List<RelativeVolumeChannel> get() = channelSnapshot
        init {
            require(identification.indexOf('\u0000') < 0)
            require(channelSnapshot.map { it.channelType }.distinct().size == channelSnapshot.size)
        }
    }

    public class RelativeVolumeChannel(
        public val channelType: Int,
        public val adjustmentIndex: Int,
        public val peakBits: Int,
        peakData: ByteArray
    ) {
        private val bytes = peakData.clone()
        public val peakData: ByteArray get() = bytes.clone()
        init {
            require(channelType in 0..255 && adjustmentIndex in Short.MIN_VALUE..Short.MAX_VALUE)
            require(peakBits in 0..255)
            require(bytes.size == (peakBits + 7) / 8)
        }
    }

    public class EventTiming(
        public val timestampFormat: Int,
        events: List<TimedEvent>
    ) : Id3v2TypedFrame("ETCO", Id3v2FrameKind.EVENT_TIMING) {
        private val eventSnapshot = Collections.unmodifiableList(ArrayList(events))
        public val events: List<TimedEvent> get() = eventSnapshot
        init {
            require(timestampFormat in 1..2)
            require(eventSnapshot.all { it.eventType in 0..255 && it.timestamp in 0L..0xFFFFFFFFL })
        }
    }

    public data class TimedEvent(val eventType: Int, val timestamp: Long)

    public class Chapter(
        public val elementId: String,
        public val startTimeMs: Long,
        public val endTimeMs: Long,
        public val startOffset: Long,
        public val endOffset: Long,
        embeddedFrames: List<Id3v2TypedFrame>
    ) : Id3v2TypedFrame("CHAP", Id3v2FrameKind.CHAPTER) {
        private val embeddedSnapshot = Collections.unmodifiableList(ArrayList(embeddedFrames))
        public val embeddedFrames: List<Id3v2TypedFrame> get() = embeddedSnapshot
        init {
            require(elementId.isNotBlank() && elementId.indexOf('\u0000') < 0)
            require(startTimeMs in 0L..0xFFFFFFFFL && endTimeMs in 0L..0xFFFFFFFFL)
            require(startOffset in -1L..0xFFFFFFFFL && endOffset in -1L..0xFFFFFFFFL)
        }
    }

    public class TableOfContents(
        public val elementId: String,
        public val isTopLevel: Boolean,
        public val isOrdered: Boolean,
        childElementIds: List<String>,
        embeddedFrames: List<Id3v2TypedFrame>
    ) : Id3v2TypedFrame("CTOC", Id3v2FrameKind.TABLE_OF_CONTENTS) {
        private val childSnapshot = Collections.unmodifiableList(ArrayList(childElementIds))
        private val embeddedSnapshot = Collections.unmodifiableList(ArrayList(embeddedFrames))
        public val childElementIds: List<String> get() = childSnapshot
        public val embeddedFrames: List<Id3v2TypedFrame> get() = embeddedSnapshot
        init {
            require(elementId.isNotBlank() && elementId.indexOf('\u0000') < 0)
            require(childSnapshot.size <= 255)
            require(childSnapshot.all { it.isNotBlank() && it.indexOf('\u0000') < 0 })
        }
    }

    public class Podcast(data: ByteArray) : Id3v2TypedFrame("PCST", Id3v2FrameKind.PODCAST) {
        private val bytes = data.clone()
        public val data: ByteArray get() = bytes.clone()
    }

    /**
     * Raw detached frame for unrecognized IDs or malformed known payloads.
     * [frameData] includes the complete ID3v2 frame header.
     */
    public class Opaque(
        override val frameId: String,
        override val kind: Id3v2FrameKind,
        frameData: ByteArray
    ) : Id3v2TypedFrame(frameId, kind) {
        private val bytes = frameData.clone()
        public val frameData: ByteArray get() = bytes.clone()

        init {
            require(frameId.length in 3..4 &&
                frameId.all { it in 'A'..'Z' || it in '0'..'9' })
            require(bytes.isNotEmpty())
        }
    }
}

/** Known TagLib ID3v2 frame families. */
public enum class Id3v2FrameKind {
    TEXT,
    URL,
    COMMENT,
    LYRICS,
    SYNCHRONIZED_LYRICS,
    PICTURE,
    UNIQUE_IDENTIFIER,
    POPULARIMETER,
    PRIVATE,
    ENCAPSULATED_OBJECT,
    OWNERSHIP,
    RELATIVE_VOLUME,
    EVENT_TIMING,
    CHAPTER,
    TABLE_OF_CONTENTS,
    PODCAST,
    UNKNOWN
}
