package io.github.jub0h.taglib.android.ape

import java.util.Collections

/** Detached APE item values. Binary payloads are copied at API boundaries. */
sealed interface ApeItemValue {
    /** UTF-8 text values in TagLib's item order. */
    class Text(values: List<String>) : ApeItemValue {
        val values: List<String> = Collections.unmodifiableList(values.toList())
    }

    /** Raw bytes of an APE BINARY item. */
    class Binary(data: ByteArray) : ApeItemValue {
        private val storedData = data.clone()
        val data: ByteArray
            get() = storedData.clone()

        internal fun copyData(): ByteArray = storedData.clone()
    }

    /** Raw bytes of an APE LOCATOR item; no URL interpretation is performed. */
    class Locator(data: ByteArray) : ApeItemValue {
        private val storedData = data.clone()
        val data: ByteArray
            get() = storedData.clone()

        internal fun copyData(): ByteArray = storedData.clone()
    }

    /** Opaque bytes for the APE item type reserved by the specification. */
    class Reserved(data: ByteArray) : ApeItemValue {
        private val storedData = data.clone()
        val data: ByteArray
            get() = storedData.clone()

        internal fun copyData(): ByteArray = storedData.clone()
    }
}
