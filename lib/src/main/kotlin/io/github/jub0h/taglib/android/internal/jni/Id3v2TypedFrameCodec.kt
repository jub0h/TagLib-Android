package io.github.jub0h.taglib.android.internal.jni

import io.github.jub0h.taglib.android.ResourceLimits
import io.github.jub0h.taglib.android.id3.v2.Id3v2FrameInfo
import io.github.jub0h.taglib.android.id3.v2.Id3v2FrameKind
import io.github.jub0h.taglib.android.id3.v2.Id3v2TypedFrame
import java.io.ByteArrayOutputStream
import java.nio.charset.Charset
import java.nio.charset.StandardCharsets
import java.util.Collections

internal object Id3v2TypedFrameCodec {
    private val latin1 = StandardCharsets.ISO_8859_1
    private val utf8 = StandardCharsets.UTF_8
    private val utf16 = Charset.forName("UTF-16")
    private val utf16Be = Charset.forName("UTF-16BE")

    public fun decode(
        frame: Id3v2FrameInfo,
        majorVersion: Int,
        limits: ResourceLimits
    ): Id3v2TypedFrame {
        val bytes = frame.frameData
        if (bytes.size < 10) return opaque(frame, Id3v2FrameKind.UNKNOWN)
        val id = String(bytes, 0, 4, latin1)
        val bodySize = readFrameSize(bytes, 4, majorVersion)
        if (bodySize < 0 || bodySize > bytes.size - 10) {
            return opaque(frame, classify(id))
        }
        return try {
            decodeBody(
                frame, id, bytes.copyOfRange(10, 10 + bodySize),
                majorVersion, 0, NestedFrameBudget(
                    minOf(MAX_NESTED_FRAMES, limits.containerLimits.maxTotalContainerItems),
                    minOf(MAX_NESTED_DEPTH, limits.containerLimits.maxContainerDepth),
                    minOf(MAX_NESTED_FRAMES, limits.containerLimits.maxContainerItemsPerLevel),
                    limits.maxTextFields,
                    limits.maxArtworkBytes,
                    limits.maxArtworkMimeBytes,
                    limits.maxArtworkDescriptionBytes,
                    limits.maxTextFieldBytes,
                    limits.maxMetadataBytes
                )
            )
        } catch (_: RuntimeException) {
            opaque(frame, classify(id))
        }
    }

    private fun decodeBody(
        frame: Id3v2FrameInfo,
        id: String,
        body: ByteArray,
        majorVersion: Int,
        depth: Int,
        budget: NestedFrameBudget
    ): Id3v2TypedFrame {
        require(depth <= budget.maxDepth) { "ID3v2 embedded-frame nesting is too deep." }
        if (id.startsWith("T") || id == "WXXX" || id == "COMM" || id == "USLT" ||
            id == "SYLT" || id == "APIC" || id == "GEOB" || id == "OWNE"
        ) {
            require(body.isNotEmpty())
            requireValidEncoding(body[0].toInt() and 0xFF, majorVersion)
        }
        return when {
                id.startsWith("T") && id != "TXXX" -> decodeText(id, body, budget.maxTextFields)
                id == "TXXX" -> decodeUserText(id, body, budget.maxTextFields)
                id.startsWith("W") && id != "WXXX" ->
                    Id3v2TypedFrame.Url(id, String(body, latin1))
                id == "WXXX" -> decodeUserUrl(id, body)
                id == "COMM" -> decodeComment(body)
                id == "USLT" -> decodeLyrics(body)
                id == "APIC" -> decodePicture(body, budget)
                id == "SYLT" -> decodeSynchronizedLyrics(body, budget)
                id == "UFID" -> decodeIdentifier(body)
                id == "POPM" -> decodePopularimeter(body)
                id == "PRIV" -> decodePrivate(body)
                id == "GEOB" -> decodeEncapsulatedObject(body, budget)
                id == "OWNE" -> decodeOwnership(body)
                id == "RVA2" -> decodeRelativeVolume(body, budget)
                id == "ETCO" -> decodeEventTiming(body, budget)
                id == "CHAP" -> decodeChapter(body, majorVersion, depth, budget)
                id == "CTOC" -> decodeTableOfContents(body, majorVersion, depth, budget)
                id == "PCST" -> Id3v2TypedFrame.Podcast(body)
                else -> opaque(frame, classify(id))
        }
    }

    public fun estimatedFrameSize(frame: Id3v2TypedFrame, majorVersion: Int): Long {
        require(majorVersion == 3 || majorVersion == 4)
        if (frame is Id3v2TypedFrame.Opaque) return frame.frameData.size.toLong()
        val body = estimateBodySize(frame, majorVersion, 0)
        require(body <= 0x0FFFFFFFL) {
            "The encoded ID3v2 frame exceeds the maximum frame size."
        }
        return body + 10L
    }

    private fun estimateBodySize(
        frame: Id3v2TypedFrame,
        majorVersion: Int,
        depth: Int
    ): Long {
        require(depth <= MAX_NESTED_DEPTH)
        fun textSize(value: String, encoding: Int): Long {
            requireValidEncoding(encoding, majorVersion)
            return when (encoding) {
                0 -> latin1Size(value)
                1 -> 2L + value.length.toLong() * 2L
                2 -> value.length.toLong() * 2L
                3 -> value.toByteArray(StandardCharsets.UTF_8).size.toLong()
                else -> throw IllegalArgumentException("Unsupported ID3v2 text encoding.")
            }
        }
        fun terminatorSize(encoding: Int): Long =
            if (encoding == 1 || encoding == 2) 2L else 1L

        return when (frame) {
            is Id3v2TypedFrame.Text -> {
                val values = when (frame.encoding) {
                    0 -> frame.values.sumOf { latin1Size(it) } +
                        maxOf(0, frame.values.size - 1).toLong()
                    1 -> if (frame.values.isEmpty()) 2L else 2L +
                        (frame.values.sumOf { it.length.toLong() } +
                            (frame.values.size - 1).toLong()) * 2L
                    2 -> (frame.values.sumOf { it.length.toLong() } +
                        maxOf(0, frame.values.size - 1).toLong()) * 2L
                    3 -> frame.values.sumOf {
                        it.toByteArray(StandardCharsets.UTF_8).size.toLong()
                    } + maxOf(0, frame.values.size - 1).toLong()
                    else -> throw IllegalArgumentException("Unsupported ID3v2 text encoding.")
                }
                1L + (frame.description?.let {
                    textSize(it, frame.encoding) + terminatorSize(frame.encoding)
                } ?: 0L) + values
            }
            is Id3v2TypedFrame.Url -> if (frame.description == null) {
                latin1Size(frame.url)
            } else {
                1L + textSize(frame.description, frame.encoding) +
                    terminatorSize(frame.encoding) + latin1Size(frame.url)
            }
            is Id3v2TypedFrame.Comment ->
                4L + textSize(frame.description, frame.encoding) +
                    terminatorSize(frame.encoding) + textSize(frame.text, frame.encoding)
            is Id3v2TypedFrame.Lyrics ->
                4L + textSize(frame.description, frame.encoding) +
                    terminatorSize(frame.encoding) + textSize(frame.text, frame.encoding)
            is Id3v2TypedFrame.Picture ->
                3L + latin1Size(frame.mimeType) + textSize(frame.description, frame.encoding) +
                    terminatorSize(frame.encoding) + frame.imageData.size.toLong()
            is Id3v2TypedFrame.SynchronizedLyrics ->
                6L + textSize(frame.description, frame.encoding) + terminatorSize(frame.encoding) +
                    frame.segments.sumOf {
                        textSize(it.text, frame.encoding) + terminatorSize(frame.encoding) + 4L
                    }
            is Id3v2TypedFrame.Identifier -> latin1Size(frame.owner) + 1L + frame.identifier.size
            is Id3v2TypedFrame.Popularimeter -> latin1Size(frame.email) + 2L + frame.counter.size
            is Id3v2TypedFrame.Private -> latin1Size(frame.owner) + 1L + frame.data.size
            is Id3v2TypedFrame.EncapsulatedObject ->
                2L + latin1Size(frame.mimeType) + textSize(frame.fileName, frame.encoding) +
                    terminatorSize(frame.encoding) + textSize(frame.description, frame.encoding) +
                    terminatorSize(frame.encoding) + frame.objectData.size
            is Id3v2TypedFrame.Ownership ->
                10L + latin1Size(frame.price) + textSize(frame.seller, frame.encoding)
            is Id3v2TypedFrame.RelativeVolume ->
                latin1Size(frame.identification) + 1L +
                    frame.channels.sumOf { 4L + it.peakData.size }
            is Id3v2TypedFrame.EventTiming -> 1L + frame.events.size.toLong() * 5L
            is Id3v2TypedFrame.Chapter ->
                latin1Size(frame.elementId) + 17L +
                    frame.embeddedFrames.sumOf { estimateFrameSize(it, majorVersion, depth + 1) }
            is Id3v2TypedFrame.TableOfContents ->
                latin1Size(frame.elementId) + 3L +
                    frame.childElementIds.sumOf { latin1Size(it) + 1L } +
                    frame.embeddedFrames.sumOf { estimateFrameSize(it, majorVersion, depth + 1) }
            is Id3v2TypedFrame.Podcast -> frame.data.size.toLong()
            is Id3v2TypedFrame.Opaque -> frame.frameData.size.toLong() - 10L
        }
    }

    private fun estimateFrameSize(
        frame: Id3v2TypedFrame,
        majorVersion: Int,
        depth: Int
    ): Long {
        require(depth <= MAX_NESTED_DEPTH)
        return if (frame is Id3v2TypedFrame.Opaque) {
        frame.frameData.size.toLong()
    } else {
        10L + estimateBodySize(frame, majorVersion, depth)
        }
    }

    private fun latin1Size(value: String): Long {
        require(value.all { it.toInt() <= 0xFF }) {
            "The value contains characters that cannot be represented in ID3v2 Latin-1 fields."
        }
        return value.length.toLong()
    }

    public fun encode(frame: Id3v2TypedFrame, majorVersion: Int): ByteArray =
        encodeFrame(frame, majorVersion, 0)

    private fun encodeFrame(
        frame: Id3v2TypedFrame,
        majorVersion: Int,
        depth: Int
    ): ByteArray {
        require(majorVersion == 3 || majorVersion == 4) {
            "Typed ID3v2 frame writing requires an ID3v2.3 or ID3v2.4 tag."
        }
        require(depth <= MAX_NESTED_DEPTH) { "ID3v2 embedded-frame nesting is too deep." }
        val body = when (frame) {
            is Id3v2TypedFrame.Text -> {
                requireValidEncoding(frame.encoding, majorVersion)
                encodeText(frame)
            }
            is Id3v2TypedFrame.Url -> {
                if (frame.description != null) requireValidEncoding(frame.encoding, majorVersion)
                encodeUrl(frame)
            }
            is Id3v2TypedFrame.Comment -> {
                requireValidEncoding(frame.encoding, majorVersion)
                encodeComment(frame.language, frame.description, frame.text, frame.encoding)
            }
            is Id3v2TypedFrame.Lyrics -> {
                requireValidEncoding(frame.encoding, majorVersion)
                encodeComment(frame.language, frame.description, frame.text, frame.encoding)
            }
            is Id3v2TypedFrame.Picture -> {
                requireValidEncoding(frame.encoding, majorVersion)
                encodePicture(frame)
            }
            is Id3v2TypedFrame.SynchronizedLyrics -> {
                requireValidEncoding(frame.encoding, majorVersion)
                encodeSynchronizedLyrics(frame)
            }
            is Id3v2TypedFrame.Identifier -> encodeIdentifier(frame)
            is Id3v2TypedFrame.Popularimeter -> encodePopularimeter(frame)
            is Id3v2TypedFrame.Private -> encodePrivate(frame)
            is Id3v2TypedFrame.EncapsulatedObject -> {
                requireValidEncoding(frame.encoding, majorVersion)
                encodeEncapsulatedObject(frame)
            }
            is Id3v2TypedFrame.Ownership -> {
                requireValidEncoding(frame.encoding, majorVersion)
                encodeOwnership(frame)
            }
            is Id3v2TypedFrame.RelativeVolume -> encodeRelativeVolume(frame)
            is Id3v2TypedFrame.EventTiming -> encodeEventTiming(frame)
            is Id3v2TypedFrame.Chapter -> encodeChapter(frame, majorVersion, depth)
            is Id3v2TypedFrame.TableOfContents -> encodeTableOfContents(frame, majorVersion, depth)
            is Id3v2TypedFrame.Podcast -> frame.data
            is Id3v2TypedFrame.Opaque -> return frame.frameData
        }
        require(body.size <= 0x0FFFFFFF) { "The encoded ID3v2 frame exceeds the maximum frame size." }
        val output = ByteArrayOutputStream(10 + body.size)
        output.write(frame.frameId.let(::latin1Bytes))
        writeFrameSize(output, body.size, majorVersion)
        output.write(0)
        output.write(0)
        output.write(body)
        return output.toByteArray()
    }

    private fun decodeText(
        id: String,
        body: ByteArray,
        maxValues: Int
    ): Id3v2TypedFrame.Text {
        require(body.isNotEmpty())
        val encoding = body[0].toInt() and 0xFF
        val values = decodeTextValues(body.copyOfRange(1, body.size), encoding, maxValues)
        return Id3v2TypedFrame.Text(id, immutable(values), encoding)
    }

    private fun decodeUserText(
        id: String,
        body: ByteArray,
        maxValues: Int
    ): Id3v2TypedFrame.Text {
        require(body.isNotEmpty())
        val encoding = body[0].toInt() and 0xFF
        val (descriptionBytes, next) = readTerminated(body, 1, encoding)
        val description = decodeString(descriptionBytes, encoding)
        val values = decodeTextValues(body.copyOfRange(next, body.size), encoding, maxValues)
        return Id3v2TypedFrame.Text(id, immutable(values), encoding, description)
    }

    private fun decodeUserUrl(id: String, body: ByteArray): Id3v2TypedFrame.Url {
        require(body.isNotEmpty())
        val encoding = body[0].toInt() and 0xFF
        val (descriptionBytes, next) = readTerminated(body, 1, encoding)
        return Id3v2TypedFrame.Url(
            id,
            String(body, next, body.size - next, latin1),
            decodeString(descriptionBytes, encoding),
            encoding
        )
    }

    private fun decodeComment(body: ByteArray): Id3v2TypedFrame.Comment {
        require(body.size >= 4)
        val encoding = body[0].toInt() and 0xFF
        val language = String(body, 1, 3, latin1)
        val (descriptionBytes, next) = readTerminated(body, 4, encoding)
        return Id3v2TypedFrame.Comment(
            language, decodeString(descriptionBytes, encoding),
            decodeString(body.copyOfRange(next, body.size), encoding), encoding
        )
    }

    private fun decodeLyrics(body: ByteArray): Id3v2TypedFrame.Lyrics {
        require(body.size >= 4)
        val encoding = body[0].toInt() and 0xFF
        val language = String(body, 1, 3, latin1)
        val (descriptionBytes, next) = readTerminated(body, 4, encoding)
        return Id3v2TypedFrame.Lyrics(
            language, decodeString(descriptionBytes, encoding),
            decodeString(body.copyOfRange(next, body.size), encoding), encoding
        )
    }

    private fun decodePicture(
        body: ByteArray,
        budget: NestedFrameBudget
    ): Id3v2TypedFrame.Picture {
        require(body.size >= 5)
        val encoding = body[0].toInt() and 0xFF
        var mimeEnd = 1
        while (mimeEnd < body.size && body[mimeEnd].toInt() != 0) mimeEnd++
        require(mimeEnd + 1 < body.size)
        require(mimeEnd - 1 <= budget.maxArtworkMimeBytes)
        val mime = String(body, 1, mimeEnd - 1, latin1)
        val pictureType = body[mimeEnd + 1].toInt() and 0xFF
        val (descriptionBytes, imageOffset) = readTerminated(body, mimeEnd + 2, encoding)
        require(imageOffset < body.size)
        require(descriptionBytes.size <= budget.maxArtworkDescriptionBytes)
        require(body.size - imageOffset <= budget.maxArtworkBytes)
        return Id3v2TypedFrame.Picture(
            mime, pictureType, decodeString(descriptionBytes, encoding),
            body.copyOfRange(imageOffset, body.size), encoding
        )
    }

    private fun encodeText(frame: Id3v2TypedFrame.Text): ByteArray {
        val out = ByteArrayOutputStream()
        out.write(frame.encoding)
        if (frame.description != null) {
            out.write(encodeString(frame.description, frame.encoding))
            writeTerminator(out, frame.encoding)
        }
        out.write(encodeString(frame.values.joinToString("\u0000"), frame.encoding))
        return out.toByteArray()
    }

    private fun encodeUrl(frame: Id3v2TypedFrame.Url): ByteArray {
        if (frame.description == null) return frame.url.let(::latin1Bytes)
        val out = ByteArrayOutputStream()
        out.write(frame.encoding)
        out.write(encodeString(frame.description, frame.encoding))
        writeTerminator(out, frame.encoding)
        out.write(frame.url.let(::latin1Bytes))
        return out.toByteArray()
    }

    private fun encodeComment(language: String, description: String, text: String, encoding: Int): ByteArray {
        val out = ByteArrayOutputStream()
        out.write(encoding)
        out.write(language.let(::latin1Bytes))
        out.write(encodeString(description, encoding))
        writeTerminator(out, encoding)
        out.write(encodeString(text, encoding))
        return out.toByteArray()
    }

    private fun encodePicture(frame: Id3v2TypedFrame.Picture): ByteArray {
        val out = ByteArrayOutputStream()
        out.write(frame.encoding)
        out.write(frame.mimeType.let(::latin1Bytes))
        out.write(0)
        out.write(frame.pictureType)
        out.write(encodeString(frame.description, frame.encoding))
        writeTerminator(out, frame.encoding)
        out.write(frame.imageData)
        return out.toByteArray()
    }

    private const val MAX_NESTED_DEPTH = 16
    private const val MAX_NESTED_FRAMES = 4096

    private class NestedFrameBudget(
        var remaining: Int,
        val maxDepth: Int,
        val maxItemsPerLevel: Int,
        val maxTextFields: Int,
        val maxArtworkBytes: Long,
        val maxArtworkMimeBytes: Int,
        val maxArtworkDescriptionBytes: Int,
        val maxTextFieldBytes: Int,
        val maxMetadataBytes: Long
    )

    private fun decodeSynchronizedLyrics(
        body: ByteArray,
        budget: NestedFrameBudget
    ): Id3v2TypedFrame.SynchronizedLyrics {
        require(body.size >= 6)
        public val encoding = body[0].toInt() and 0xFF
        public val language = String(body, 1, 3, latin1)
        public val timestampFormat = body[4].toInt() and 0xFF
        public val contentType = body[5].toInt() and 0xFF
        public val (descriptionBytes, start) = readTerminated(body, 6, encoding)
        public var offset = start
        public val segments = ArrayList<Id3v2TypedFrame.SynchronizedLyricSegment>()
        while (offset < body.size) {
            require(segments.size < budget.maxTextFields)
            val (textBytes, next) = readTerminated(body, offset, encoding)
            require(next + 4 <= body.size)
            segments += Id3v2TypedFrame.SynchronizedLyricSegment(
                decodeString(textBytes, encoding), readUInt32(body, next)
            )
            offset = next + 4
        }
        return Id3v2TypedFrame.SynchronizedLyrics(
            language, timestampFormat, contentType, decodeString(descriptionBytes, encoding),
            segments, encoding
        )
    }

    private fun decodeIdentifier(body: ByteArray): Id3v2TypedFrame.Identifier {
        val (owner, offset) = readLatin1Terminated(body, 0)
        return Id3v2TypedFrame.Identifier(String(owner, latin1), body.copyOfRange(offset, body.size))
    }

    private fun decodePopularimeter(body: ByteArray): Id3v2TypedFrame.Popularimeter {
        val (email, offset) = readLatin1Terminated(body, 0)
        require(offset < body.size)
        return Id3v2TypedFrame.Popularimeter(
            String(email, latin1), body[offset].toInt() and 0xFF,
            body.copyOfRange(offset + 1, body.size)
        )
    }

    private fun decodePrivate(body: ByteArray): Id3v2TypedFrame.Private {
        val (owner, offset) = readLatin1Terminated(body, 0)
        return Id3v2TypedFrame.Private(String(owner, latin1), body.copyOfRange(offset, body.size))
    }

    private fun decodeEncapsulatedObject(
        body: ByteArray,
        budget: NestedFrameBudget
    ): Id3v2TypedFrame.EncapsulatedObject {
        require(body.isNotEmpty())
        val encoding = body[0].toInt() and 0xFF
        val (mime, mimeEnd) = readLatin1Terminated(body, 1)
        val (fileNameBytes, fileEnd) = readTerminated(body, mimeEnd, encoding)
        val (descriptionBytes, dataStart) = readTerminated(body, fileEnd, encoding)
        require(mime.size <= budget.maxArtworkMimeBytes)
        require(fileNameBytes.size <= budget.maxTextFieldBytes &&
            descriptionBytes.size <= budget.maxTextFieldBytes)
        require(body.size - dataStart <= budget.maxMetadataBytes)
        return Id3v2TypedFrame.EncapsulatedObject(
            String(mime, latin1), decodeString(fileNameBytes, encoding),
            decodeString(descriptionBytes, encoding),
            body.copyOfRange(dataStart, body.size), encoding
        )
    }

    private fun decodeOwnership(body: ByteArray): Id3v2TypedFrame.Ownership {
        require(body.isNotEmpty())
        val encoding = body[0].toInt() and 0xFF
        val (priceBytes, priceEnd) = readLatin1Terminated(body, 1)
        require(priceEnd + 8 <= body.size)
        val date = String(body, priceEnd, 8, latin1)
        val seller = decodeString(body.copyOfRange(priceEnd + 8, body.size), encoding)
        return Id3v2TypedFrame.Ownership(String(priceBytes, latin1), date, seller, encoding)
    }

    private fun decodeRelativeVolume(
        body: ByteArray,
        budget: NestedFrameBudget
    ): Id3v2TypedFrame.RelativeVolume {
        val (identificationBytes, start) = readLatin1Terminated(body, 0)
        var offset = start
        val channels = ArrayList<Id3v2TypedFrame.RelativeVolumeChannel>()
        while (offset < body.size) {
            require(offset + 4 <= body.size && channels.size < budget.maxTextFields)
            val channel = body[offset++].toInt() and 0xFF
            val adjustment = ((body[offset].toInt() and 0xFF) shl 8) or
                (body[offset + 1].toInt() and 0xFF)
            offset += 2
            val bits = body[offset++].toInt() and 0xFF
            val byteCount = (bits + 7) / 8
            require(offset + byteCount <= body.size)
            channels += Id3v2TypedFrame.RelativeVolumeChannel(
                channel, adjustment.toShort().toInt(), bits, body.copyOfRange(offset, offset + byteCount)
            )
            offset += byteCount
        }
        return Id3v2TypedFrame.RelativeVolume(String(identificationBytes, latin1), channels)
    }

    private fun decodeEventTiming(
        body: ByteArray,
        budget: NestedFrameBudget
    ): Id3v2TypedFrame.EventTiming {
        require(body.isNotEmpty() && (body.size - 1) % 5 == 0)
        val events = ArrayList<Id3v2TypedFrame.TimedEvent>()
        var offset = 1
        while (offset < body.size) {
            require(events.size < budget.maxTextFields)
            events += Id3v2TypedFrame.TimedEvent(
                body[offset].toInt() and 0xFF, readUInt32(body, offset + 1)
            )
            offset += 5
        }
        return Id3v2TypedFrame.EventTiming(body[0].toInt() and 0xFF, events)
    }

    private fun decodeChapter(
        body: ByteArray,
        majorVersion: Int,
        depth: Int,
        budget: NestedFrameBudget
    ): Id3v2TypedFrame.Chapter {
        val (elementIdBytes, offset) = readLatin1Terminated(body, 0)
        require(offset + 16 <= body.size)
        val start = readUInt32(body, offset)
        val end = readUInt32(body, offset + 4)
        val startOffset = readUInt32(body, offset + 8).let { if (it == 0xFFFFFFFFL) -1L else it }
        val endOffset = readUInt32(body, offset + 12).let { if (it == 0xFFFFFFFFL) -1L else it }
        val children = decodeEmbeddedFrames(body.copyOfRange(offset + 16, body.size), majorVersion, depth + 1, budget)
        return Id3v2TypedFrame.Chapter(
            String(elementIdBytes, latin1), start, end, startOffset, endOffset, children
        )
    }

    private fun decodeTableOfContents(
        body: ByteArray,
        majorVersion: Int,
        depth: Int,
        budget: NestedFrameBudget
    ): Id3v2TypedFrame.TableOfContents {
        val (elementIdBytes, idEnd) = readLatin1Terminated(body, 0)
        require(idEnd + 2 <= body.size)
        val flags = body[idEnd].toInt() and 0xFF
        val childCount = body[idEnd + 1].toInt() and 0xFF
        require(childCount <= budget.maxItemsPerLevel && childCount <= budget.remaining)
        budget.remaining -= childCount
        var offset = idEnd + 2
        val children = ArrayList<String>(childCount)
        repeat(childCount) {
            val (childId, next) = readLatin1Terminated(body, offset)
            require(next > offset)
            children += String(childId, latin1)
            offset = next
        }
        val embedded = decodeEmbeddedFrames(body.copyOfRange(offset, body.size), majorVersion, depth + 1, budget)
        return Id3v2TypedFrame.TableOfContents(
            String(elementIdBytes, latin1), flags and 0x02 != 0, flags and 0x01 != 0,
            children, embedded
        )
    }

    private fun decodeEmbeddedFrames(
        bytes: ByteArray,
        majorVersion: Int,
        depth: Int,
        budget: NestedFrameBudget
    ): List<Id3v2TypedFrame> {
        require(depth <= budget.maxDepth)
        val frames = ArrayList<Id3v2TypedFrame>()
        var offset = 0
        while (offset < bytes.size) {
            require(budget.remaining > 0 && frames.size < budget.maxItemsPerLevel &&
                offset + 10 <= bytes.size)
            budget.remaining--
            val id = String(bytes, offset, 4, latin1)
            val size = readFrameSize(bytes, offset + 4, majorVersion)
            require(size >= 0 && size <= bytes.size - offset - 10)
            val end = offset + 10 + size
            val data = bytes.copyOfRange(offset, end)
            val info = Id3v2FrameInfo(
                frames.size, id, size, 10, false, false, false, false, false,
                false, false, false, data
            )
            frames += decodeBody(
                info, id, bytes.copyOfRange(offset + 10, end), majorVersion, depth, budget
            )
            offset = end
        }
        return Collections.unmodifiableList(frames)
    }

    private fun encodeSynchronizedLyrics(frame: Id3v2TypedFrame.SynchronizedLyrics): ByteArray {
        val out = ByteArrayOutputStream()
        out.write(frame.encoding)
        out.write(frame.language.let(::latin1Bytes))
        out.write(frame.timestampFormat)
        out.write(frame.contentType)
        out.write(encodeString(frame.description, frame.encoding))
        writeTerminator(out, frame.encoding)
        frame.segments.forEach { segment ->
            out.write(encodeString(segment.text, frame.encoding))
            writeTerminator(out, frame.encoding)
            writeUInt32(out, segment.timestamp)
        }
        return out.toByteArray()
    }

    private fun encodeIdentifier(frame: Id3v2TypedFrame.Identifier): ByteArray {
        val out = ByteArrayOutputStream()
        out.write(frame.owner.let(::latin1Bytes)); out.write(0); out.write(frame.identifier)
        return out.toByteArray()
    }

    private fun encodePopularimeter(frame: Id3v2TypedFrame.Popularimeter): ByteArray {
        val out = ByteArrayOutputStream()
        out.write(frame.email.let(::latin1Bytes)); out.write(0)
        out.write(frame.rating); out.write(frame.counter)
        return out.toByteArray()
    }

    private fun encodePrivate(frame: Id3v2TypedFrame.Private): ByteArray {
        val out = ByteArrayOutputStream()
        out.write(frame.owner.let(::latin1Bytes)); out.write(0); out.write(frame.data)
        return out.toByteArray()
    }

    private fun encodeEncapsulatedObject(frame: Id3v2TypedFrame.EncapsulatedObject): ByteArray {
        val out = ByteArrayOutputStream()
        out.write(frame.encoding)
        out.write(frame.mimeType.let(::latin1Bytes)); out.write(0)
        out.write(encodeString(frame.fileName, frame.encoding)); writeTerminator(out, frame.encoding)
        out.write(encodeString(frame.description, frame.encoding)); writeTerminator(out, frame.encoding)
        out.write(frame.objectData)
        return out.toByteArray()
    }

    private fun encodeOwnership(frame: Id3v2TypedFrame.Ownership): ByteArray {
        val out = ByteArrayOutputStream()
        out.write(frame.encoding)
        out.write(frame.price.let(::latin1Bytes)); out.write(0)
        out.write(frame.purchaseDate.let(::latin1Bytes))
        out.write(encodeString(frame.seller, frame.encoding))
        return out.toByteArray()
    }

    private fun encodeRelativeVolume(frame: Id3v2TypedFrame.RelativeVolume): ByteArray {
        val out = ByteArrayOutputStream()
        out.write(frame.identification.let(::latin1Bytes)); out.write(0)
        frame.channels.forEach { channel ->
            out.write(channel.channelType)
            val adjustment = channel.adjustmentIndex and 0xFFFF
            out.write((adjustment shr 8) and 0xFF); out.write(adjustment and 0xFF)
            out.write(channel.peakBits); out.write(channel.peakData)
        }
        return out.toByteArray()
    }

    private fun encodeEventTiming(frame: Id3v2TypedFrame.EventTiming): ByteArray {
        val out = ByteArrayOutputStream()
        out.write(frame.timestampFormat)
        frame.events.forEach { event ->
            out.write(event.eventType); writeUInt32(out, event.timestamp)
        }
        return out.toByteArray()
    }

    private fun encodeChapter(
        frame: Id3v2TypedFrame.Chapter,
        majorVersion: Int,
        depth: Int
    ): ByteArray {
        require(depth <= MAX_NESTED_DEPTH)
        val out = ByteArrayOutputStream()
        out.write(frame.elementId.let(::latin1Bytes)); out.write(0)
        writeUInt32(out, frame.startTimeMs); writeUInt32(out, frame.endTimeMs)
        writeUInt32(out, if (frame.startOffset < 0) 0xFFFFFFFFL else frame.startOffset)
        writeUInt32(out, if (frame.endOffset < 0) 0xFFFFFFFFL else frame.endOffset)
        frame.embeddedFrames.forEach { child ->
            out.write(encodeFrame(child, majorVersion, depth + 1))
        }
        return out.toByteArray()
    }

    private fun encodeTableOfContents(
        frame: Id3v2TypedFrame.TableOfContents,
        majorVersion: Int,
        depth: Int
    ): ByteArray {
        require(depth <= MAX_NESTED_DEPTH && frame.childElementIds.size <= 255)
        val out = ByteArrayOutputStream()
        out.write(frame.elementId.let(::latin1Bytes)); out.write(0)
        out.write((if (frame.isTopLevel) 0x02 else 0) or (if (frame.isOrdered) 0x01 else 0))
        out.write(frame.childElementIds.size)
        frame.childElementIds.forEach { child ->
            out.write(child.let(::latin1Bytes)); out.write(0)
        }
        frame.embeddedFrames.forEach { child ->
            out.write(encodeFrame(child, majorVersion, depth + 1))
        }
        return out.toByteArray()
    }

    private fun readLatin1Terminated(data: ByteArray, start: Int): Pair<ByteArray, Int> {
        require(start in 0..data.size)
        var offset = start
        while (offset < data.size && data[offset].toInt() != 0) offset++
        require(offset < data.size)
        return data.copyOfRange(start, offset) to (offset + 1)
    }

    private fun readUInt32(data: ByteArray, offset: Int): Long {
        require(offset >= 0 && offset + 4 <= data.size)
        return ((data[offset].toLong() and 0xFF) shl 24) or
            ((data[offset + 1].toLong() and 0xFF) shl 16) or
            ((data[offset + 2].toLong() and 0xFF) shl 8) or
            (data[offset + 3].toLong() and 0xFF)
    }

    private fun writeUInt32(output: ByteArrayOutputStream, value: Long) {
        require(value in 0L..0xFFFFFFFFL)
        output.write(((value shr 24) and 0xFF).toInt())
        output.write(((value shr 16) and 0xFF).toInt())
        output.write(((value shr 8) and 0xFF).toInt())
        output.write((value and 0xFF).toInt())
    }

    private fun readTerminated(data: ByteArray, start: Int, encoding: Int): Pair<ByteArray, Int> {
        val width = if (encoding == 1 || encoding == 2) 2 else 1
        var index = start
        while (index + width <= data.size) {
            if (data[index].toInt() == 0 &&
                (width == 1 || data[index + 1].toInt() == 0)
            ) {
                return data.copyOfRange(start, index) to (index + width)
            }
            index += width
        }
        return data.copyOfRange(start, data.size) to data.size
    }

    private fun decodeTextValues(
        data: ByteArray,
        encoding: Int,
        maxValues: Int
    ): List<String> {
        val decoded = decodeString(data, encoding)
        val values = ArrayList<String>()
        var start = 0
        for (index in decoded.indices) {
            if (decoded[index] == '\u0000') {
                if (index > start) {
                    require(values.size < maxValues)
                    values += decoded.substring(start, index)
                }
                start = index + 1
            }
        }
        if (start < decoded.length) {
            require(values.size < maxValues)
            values += decoded.substring(start)
        }
        return values
    }

    private fun latin1Bytes(value: String): ByteArray {
        require(value.all { it.toInt() <= 0xFF }) {
            "The value contains characters that cannot be represented in ID3v2 Latin-1 fields."
        }
        return value.toByteArray(latin1)
    }

    private fun decodeString(data: ByteArray, encoding: Int): String =
        String(data, charsetFor(encoding))

    private fun encodeString(value: String, encoding: Int): ByteArray {
        if (encoding == 0) return latin1Bytes(value)
        return value.toByteArray(charsetFor(encoding))
    }

    private fun requireValidEncoding(encoding: Int, majorVersion: Int) {
        val valid = if (majorVersion == 3) encoding in 0..1 else encoding in 0..3
        require(valid) {
            "The selected text encoding is not valid for ID3v2.$majorVersion."
        }
    }

    private fun charsetFor(encoding: Int): Charset = when (encoding) {
        0 -> latin1
        1 -> utf16
        2 -> utf16Be
        3 -> utf8
        else -> throw IllegalArgumentException("Unsupported ID3v2 text encoding.")
    }

    private fun writeTerminator(output: ByteArrayOutputStream, encoding: Int) {
        output.write(0)
        if (encoding == 1 || encoding == 2) output.write(0)
    }

    private fun readFrameSize(data: ByteArray, offset: Int, majorVersion: Int): Int {
        val b0 = data[offset].toInt() and 0xFF
        val b1 = data[offset + 1].toInt() and 0xFF
        val b2 = data[offset + 2].toInt() and 0xFF
        val b3 = data[offset + 3].toInt() and 0xFF
        return if (majorVersion == 4) {
            if (((b0 or b1 or b2 or b3) and 0x80) != 0) return -1
            (b0 shl 21) or (b1 shl 14) or (b2 shl 7) or b3
        } else if (majorVersion == 3) {
            (b0 shl 24) or (b1 shl 16) or (b2 shl 8) or b3
        } else {
            -1
        }
    }

    private fun writeFrameSize(output: ByteArrayOutputStream, size: Int, majorVersion: Int) {
        if (majorVersion == 4) {
            output.write((size shr 21) and 0x7F)
            output.write((size shr 14) and 0x7F)
            output.write((size shr 7) and 0x7F)
            output.write(size and 0x7F)
        } else {
            output.write((size shr 24) and 0xFF)
            output.write((size shr 16) and 0xFF)
            output.write((size shr 8) and 0xFF)
            output.write(size and 0xFF)
        }
    }

    private fun classify(id: String): Id3v2FrameKind = when {
        id.startsWith("T") -> Id3v2FrameKind.TEXT
        id.startsWith("W") -> Id3v2FrameKind.URL
        id == "COMM" -> Id3v2FrameKind.COMMENT
        id == "USLT" -> Id3v2FrameKind.LYRICS
        id == "SYLT" -> Id3v2FrameKind.SYNCHRONIZED_LYRICS
        id == "APIC" -> Id3v2FrameKind.PICTURE
        id == "UFID" -> Id3v2FrameKind.UNIQUE_IDENTIFIER
        id == "POPM" -> Id3v2FrameKind.POPULARIMETER
        id == "PRIV" -> Id3v2FrameKind.PRIVATE
        id == "GEOB" -> Id3v2FrameKind.ENCAPSULATED_OBJECT
        id == "OWNE" -> Id3v2FrameKind.OWNERSHIP
        id == "RVA2" -> Id3v2FrameKind.RELATIVE_VOLUME
        id == "ETCO" -> Id3v2FrameKind.EVENT_TIMING
        id == "CHAP" -> Id3v2FrameKind.CHAPTER
        id == "CTOC" -> Id3v2FrameKind.TABLE_OF_CONTENTS
        id == "PCST" -> Id3v2FrameKind.PODCAST
        else -> Id3v2FrameKind.UNKNOWN
    }

    private fun opaque(frame: Id3v2FrameInfo, kind: Id3v2FrameKind) =
        Id3v2TypedFrame.Opaque(frame.frameId, kind, frame.frameData)

    private fun immutable(values: List<String>): List<String> =
        Collections.unmodifiableList(ArrayList(values))
}
