package io.github.jub0h.taglib.android.ape

/** A detached APEv2 item, including its original item type and read-only flag. */
public data class ApeItem(
    val key: String,
    val value: ApeItemValue,
    val isReadOnly: Boolean = false
)
