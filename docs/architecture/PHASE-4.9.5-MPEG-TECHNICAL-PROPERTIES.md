# Phase 4.9.5 — MPEG Technical Properties

This phase exposes MPEG-specific technical properties through immutable Kotlin snapshots.

`TagSession.mpegProperties` is available only for MPEG sessions. It returns `null` for non-MPEG formats. The existing `audioProperties` API remains unchanged.

The snapshot combines common measurements from `MPEG::Properties`, MPEG header fields from the first valid frame located by `MPEG::File::firstFrameOffset()`, and optional Xing/VBRI metadata from `MPEG::Properties::xingHeader()`.

The common bitrate and duration are TagLib properties. Frame bitrate, sample rate, padding, frame length, and samples per frame come from the first valid frame header and must not be interpreted as whole-stream averages. Xing/VBRI frame count and stream size are values declared by the stream, not independent measurements.

A missing or invalid first frame header leaves its header-only fields unavailable. A missing or invalid Xing/VBRI header produces a null `vbrHeader`. The transport uses sentinel values internally; the Kotlin adapter converts unavailable values to null.

The native query is serialized by the session mutex and uses the existing session stream, compression/container budgets, and source-integrity verification. It does not open a second file descriptor or create a separate parser.
