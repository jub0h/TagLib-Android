package io.github.jub0h.taglib.android.id3.v2

import java.util.ArrayList
import java.util.Collections

/**
 * Detached semantic representation of an ID3v2 frame.
 *
 * All public TagLib 2.3.2 ID3v2 frame families have typed models. Unknown IDs
 * and malformed recognized payloads remain available as [Opaque] raw snapshots.
 */
sealed class Id3v2TypedFrame(
    open val frameId: String,
    open val kind: Id3v2FrameKind
) {
    /** A text-identification frame (T***), including user-defined TXXX. */
    class Text(
        override val frameId: String,
        values: List<String>,
        val encoding: Int = 3,
        val description: String? = null
    ) : Id3v2TypedFrame(frameId, Id3v2FrameKind.TEXT) {
        private val valueSnapshot = Collections.unmodifiableList(ArrayList(values))
        val values: List<String> get() = valueSnapshot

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
    data class Url(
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
    data class Comment(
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
    data class Lyrics(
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
    class Picture(
        val mimeType: String,
        val pictureType: Int,
        val description: String,
        imageData: ByteArray,
        val encoding: Int = 3
    ) : Id3v2TypedFrame("APIC", Id3v2FrameKind.PICTURE) {
        private val imageBytes = imageData.clone()
        val imageData: ByteArray get() = imageBytes.clone()

        init {
            require(mimeType.isNotBlank() && mimeType.indexOf('\u0000') < 0)
            require(pictureType in 0..255)
            require(description.indexOf('\u0000') < 0)
            require(encoding in 0..3)
            require(imageBytes.isNotEmpty())
        }
    }

    /** A SYLT frame containing synchronized text segments. */
    class SynchronizedLyrics(
        val language: String,
        val timestampFormat: Int,
        val contentType: Int,
        val description: String,
        segments: List<SynchronizedLyricSegment>,
        val encoding: Int = 3
    ) : Id3v2TypedFrame("SYLT", Id3v2FrameKind.SYNCHRONIZED_LYRICS) {
        private val segmentSnapshot = Collections.unmodifiableList(ArrayList(segments))
        val segments: List<SynchronizedLyricSegment> get() = segmentSnapshot
        init {
            require(language.length == 3 && language.all { it in 'a'..'z' || it in 'A'..'Z' })
            require(timestampFormat in 1..2 && contentType in 0..8 && encoding in 0..3)
            require(description.indexOf('\u0000') < 0)
            require(segmentSnapshot.none { it.text.indexOf('\u0000') >= 0 })
        }
    }

    data class SynchronizedLyricSegment(val text: String, val timestamp: Long) {
        init { require(timestamp in 0L..0xFFFFFFFFL) }
    }

    class Identifier(val owner: String, identifier: ByteArray) :
        Id3v2TypedFrame("UFID", Id3v2FrameKind.UNIQUE_IDENTIFIER) {
        private val bytes = identifier.clone()
        val identifier: ByteArray get() = bytes.clone()
        init { require(owner.indexOf('\u0000') < 0) }
    }

    class Popularimeter(val email: String, val rating: Int, counter: ByteArray) :
        Id3v2TypedFrame("POPM", Id3v2FrameKind.POPULARIMETER) {
        private val bytes = counter.clone()
        val counter: ByteArray get() = bytes.clone()
        init {
            require(email.indexOf('\u0000') < 0)
            require(rating in 0..255)
        }
    }

    class Private(val owner: String, data: ByteArray) :
        Id3v2TypedFrame("PRIV", Id3v2FrameKind.PRIVATE) {
        private val bytes = data.clone()
        val data: ByteArray get() = bytes.clone()
        init { require(owner.indexOf('\u0000') < 0) }
    }

    class EncapsulatedObject(
        val mimeType: String,
        val fileName: String,
        val description: String,
        objectData: ByteArray,
        val encoding: Int = 3
    ) : Id3v2TypedFrame("GEOB", Id3v2FrameKind.ENCAPSULATED_OBJECT) {
        private val bytes = objectData.clone()
        val objectData: ByteArray get() = bytes.clone()
        init {
            require(mimeType.indexOf('\u0000') < 0 && fileName.indexOf('\u0000') < 0)
            require(description.indexOf('\u0000') < 0 && encoding in 0..3)
        }
    }

    data class Ownership(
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

    class RelativeVolume(
        val identification: String,
        channels: List<RelativeVolumeChannel>
    ) : Id3v2TypedFrame("RVA2", Id3v2FrameKind.RELATIVE_VOLUME) {
        private val channelSnapshot = Collections.unmodifiableList(ArrayList(channels))
        val channels: List<RelativeVolumeChannel> get() = channelSnapshot
        init {
            require(identification.indexOf('\u0000') < 0)
            require(channelSnapshot.map { it.channelType }.distinct().size == channelSnapshot.size)
        }
    }

    class RelativeVolumeChannel(
        val channelType: Int,
        val adjustmentIndex: Int,
        val peakBits: Int,
        peakData: ByteArray
    ) {
        private val bytes = peakData.clone()
        val peakData: ByteArray get() = bytes.clone()
        init {
            require(channelType in 0..255 && adjustmentIndex in Short.MIN_VALUE..Short.MAX_VALUE)
            require(peakBits in 0..255)
            require(bytes.size == (peakBits + 7) / 8)
        }
    }

    class EventTiming(
        val timestampFormat: Int,
        events: List<TimedEvent>
    ) : Id3v2TypedFrame("ETCO", Id3v2FrameKind.EVENT_TIMING) {
        private val eventSnapshot = Collections.unmodifiableList(ArrayList(events))
        val events: List<TimedEvent> get() = eventSnapshot
        init {
            require(timestampFormat in 1..2)
            require(eventSnapshot.all { it.eventType in 0..255 && it.timestamp in 0L..0xFFFFFFFFL })
        }
    }

    data class TimedEvent(val eventType: Int, val timestamp: Long)

    class Chapter(
        val elementId: String,
        val startTimeMs: Long,
        val endTimeMs: Long,
        val startOffset: Long,
        val endOffset: Long,
        embeddedFrames: List<Id3v2TypedFrame>
    ) : Id3v2TypedFrame("CHAP", Id3v2FrameKind.CHAPTER) {
        private val embeddedSnapshot = Collections.unmodifiableList(ArrayList(embeddedFrames))
        val embeddedFrames: List<Id3v2TypedFrame> get() = embeddedSnapshot
        init {
            require(elementId.isNotBlank() && elementId.indexOf('\u0000') < 0)
            require(startTimeMs in 0L..0xFFFFFFFFL && endTimeMs in 0L..0xFFFFFFFFL)
            require(startOffset in -1L..0xFFFFFFFFL && endOffset in -1L..0xFFFFFFFFL)
        }
    }

    class TableOfContents(
        val elementId: String,
        val isTopLevel: Boolean,
        val isOrdered: Boolean,
        childElementIds: List<String>,
        embeddedFrames: List<Id3v2TypedFrame>
    ) : Id3v2TypedFrame("CTOC", Id3v2FrameKind.TABLE_OF_CONTENTS) {
        private val childSnapshot = Collections.unmodifiableList(ArrayList(childElementIds))
        private val embeddedSnapshot = Collections.unmodifiableList(ArrayList(embeddedFrames))
        val childElementIds: List<String> get() = childSnapshot
        val embeddedFrames: List<Id3v2TypedFrame> get() = embeddedSnapshot
        init {
            require(elementId.isNotBlank() && elementId.indexOf('\u0000') < 0)
            require(childSnapshot.size <= 255)
            require(childSnapshot.all { it.isNotBlank() && it.indexOf('\u0000') < 0 })
        }
    }

    class Podcast(data: ByteArray) : Id3v2TypedFrame("PCST", Id3v2FrameKind.PODCAST) {
        private val bytes = data.clone()
        val data: ByteArray get() = bytes.clone()
    }

    /**
     * Raw detached frame for unrecognized IDs or malformed known payloads.
     * [frameData] includes the complete ID3v2 frame header.
     */
    class Opaque(
        override val frameId: String,
        override val kind: Id3v2FrameKind,
        frameData: ByteArray
    ) : Id3v2TypedFrame(frameId, kind) {
        private val bytes = frameData.clone()
        val frameData: ByteArray get() = bytes.clone()

        init {
            require(frameId.length in 3..4 &&
                frameId.all { it in 'A'..'Z' || it in '0'..'9' })
            require(bytes.isNotEmpty())
        }
    }
}

/** Known TagLib ID3v2 frame families. */
enum class Id3v2FrameKind {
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
