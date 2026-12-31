package io.github.jub0h.taglib.android.internal;

/**
 * Package-private JNI entry point for the native TagLib backend.
 *
 * Native handles are opaque identifiers and must never expose native pointers
 * to Kotlin. Native code duplicates borrowed source and working-copy descriptors
 * before retaining them; local publication directory descriptors and content
 * destination descriptors are borrowed only for the duration of one call.
 */
final class NativeBridge {

    private static volatile boolean libraryLoaded;

    private NativeBridge() {
        throw new AssertionError("No instances.");
    }

    static void ensureLoaded() {
        if (libraryLoaded) {
            return;
        }

        synchronized (NativeBridge.class) {
            if (!libraryLoaded) {
                System.loadLibrary("taglib_android");
                libraryLoaded = true;
            }
        }
    }

    static String backendVersion() {
        ensureLoaded();
        return nativeGetBackendVersion();
    }

    static native String nativeGetBackendVersion();

    static native int nativeGetTagLibVersion();

    static native int nativeLockFile(
            int fileDescriptor,
            boolean nonBlocking
    );

    static native int nativeUnlockFile(
            int fileDescriptor
    );

    static native long[] nativeGetSourceFileVersion(
            int fileDescriptor
    ) throws NativeTagLibException;

    static native long nativeOpen(
            int sourceFileDescriptor,
            int workingCopyFileDescriptor,
            boolean readOnly,
            long[] expectedSourceVersion,
            long maxFileSizeBytes,
            int maxSingleReadBytes,
            long maxMetadataBytes,
            int maxTextFieldBytes,
            int maxTextFields,
            long maxArtworkBytes,
            int maxArtworkCount,
            long maxTotalArtworkBytes,
            int maxArtworkMimeBytes,
            int maxArtworkDescriptionBytes,
            NativeResourceBudgets resourceBudgets,
            int matroskaReadStyle,
            int audioPropertiesReadStyle
    ) throws NativeTagLibException;

    static native NativeAudioProperties nativeGetAudioProperties(
            long handle
    ) throws NativeTagLibException;

    static native NativeMpegAudioProperties nativeGetMpegAudioProperties(
            long handle
    ) throws NativeTagLibException;

    static native NativeVorbisAudioProperties nativeGetVorbisAudioProperties(
            long handle
    ) throws NativeTagLibException;

    static native NativeOpusAudioProperties nativeGetOpusAudioProperties(
            long handle
    ) throws NativeTagLibException;

    static native NativeSpeexAudioProperties nativeGetSpeexAudioProperties(
            long handle
    ) throws NativeTagLibException;

    static native NativeFlacAudioProperties nativeGetOggFlacAudioProperties(
            long handle
    ) throws NativeTagLibException;

    static native NativeXiphCommentInfo nativeGetXiphCommentInfo(
            long handle
    ) throws NativeTagLibException;

    static native NativeFlacAudioProperties nativeGetFlacAudioProperties(long handle)
            throws NativeTagLibException;

    static native NativeFlacMetadataInfo nativeGetFlacMetadataInfo(long handle)
            throws NativeTagLibException;

    static native NativeOggContainerInfo nativeGetOggContainerInfo(long handle)
            throws NativeTagLibException;

    static native NativeOggPageData nativeReadOggPage(long handle, int index)
            throws NativeTagLibException;

    static native String nativeGetFlacIXMLData(long handle)
            throws NativeTagLibException;

    static native void nativeSetFlacIXMLData(long handle, String value)
            throws NativeTagLibException;

    static native byte[] nativeGetFlacBextData(long handle)
            throws NativeTagLibException;

    static native void nativeSetFlacBextData(long handle, byte[] value)
            throws NativeTagLibException;

    static native NativeFlacMetadataBlock nativeParseFlacPicture(
            byte[] payload
    ) throws NativeTagLibException;

    static native byte[] nativeRenderFlacPicture(
            int pictureType,
            String mimeType,
            String description,
            int width,
            int height,
            int colorDepth,
            int numberOfColors,
            byte[] data
    ) throws NativeTagLibException;

    static native byte[] nativeRenderFlacUnknown(
            int typeCode,
            byte[] payload
    ) throws NativeTagLibException;

    static native NativeFormatInfo nativeGetFormatInfo(
            long handle
    ) throws NativeTagLibException;

    static native NativeTagFamilySnapshot[] nativeGetTagFamilySnapshots(
            long handle
    ) throws NativeTagLibException;

    static native boolean nativeHasTag(long handle, String typeName)
            throws NativeTagLibException;

    static native void nativeCreateTag(long handle, String typeName)
            throws NativeTagLibException;

    static native void nativeStripTag(long handle, String typeName)
            throws NativeTagLibException;

    static native int[] nativeGetId3v1TagInfo(long handle)
            throws NativeTagLibException;

    static native NativeId3v2Info nativeGetId3v2TagInfo(long handle)
            throws NativeTagLibException;

    static native NativeId3v2Frame[] nativeGetId3v2Frames(long handle)
            throws NativeTagLibException;

    static native void nativeAddId3v2Frame(long handle, byte[] frameData)
            throws NativeTagLibException;

    static native void nativeReplaceId3v2Frame(long handle, int index, byte[] frameData)
            throws NativeTagLibException;

    static native void nativeRemoveId3v2Frame(long handle, int index)
            throws NativeTagLibException;

    static native void nativeRemoveId3v2Frames(long handle, String frameId)
            throws NativeTagLibException;

    static native NativeMp4AudioProperties nativeGetMp4AudioProperties(long handle)
            throws NativeTagLibException;

    static native NativeApeFileInfo nativeGetApeFileInfo(long handle)
            throws NativeTagLibException;

    static native NativeApeAudioProperties nativeGetApeAudioProperties(long handle)
            throws NativeTagLibException;

    static native NativeAsfAudioProperties nativeGetAsfAudioProperties(long handle)
            throws NativeTagLibException;

    static native NativeAiffAudioProperties nativeGetAiffAudioProperties(long handle)
            throws NativeTagLibException;

    static native NativeWavAudioProperties nativeGetWavAudioProperties(long handle)
            throws NativeTagLibException;

    static native NativeDsdiffAudioProperties nativeGetDsdiffAudioProperties(long handle)
            throws NativeTagLibException;

    static native NativeDsdiffChunkSnapshot nativeGetDsdiffChunkSnapshot(long handle)
            throws NativeTagLibException;

    static native byte[] nativeReadDsdiffChunkData(long handle, int index)
            throws NativeTagLibException;

    static native NativeDsfAudioProperties nativeGetDsfAudioProperties(long handle)
            throws NativeTagLibException;

    static native NativeMpcAudioProperties nativeGetMpcAudioProperties(long handle)
            throws NativeTagLibException;

    static native NativeTtaAudioProperties nativeGetTtaAudioProperties(long handle)
            throws NativeTagLibException;

    static native NativeWavPackAudioProperties nativeGetWavPackAudioProperties(long handle)
            throws NativeTagLibException;

    static native NativeShortenAudioProperties nativeGetShortenAudioProperties(long handle)
            throws NativeTagLibException;

    static native NativeMatroskaAudioProperties nativeGetMatroskaAudioProperties(long handle)
            throws NativeTagLibException;

    static native NativeMatroskaTrack[] nativeGetMatroskaTracks(long handle)
            throws NativeTagLibException;

    static native NativeMatroskaCuePoint[] nativeGetMatroskaCuePoints(long handle)
            throws NativeTagLibException;

    static native NativeMatroskaSeekHeadEntry[] nativeGetMatroskaSeekHeadEntries(long handle)
            throws NativeTagLibException;

    static native NativeMatroskaEbmlSnapshot nativeGetMatroskaEbmlSnapshot(long handle)
            throws NativeTagLibException;

    static native byte[] nativeReadMatroskaEbmlBinaryElement(
            long handle, int index, long maxElementBytes, long maxTotalBytes
    ) throws NativeTagLibException;

    static native NativeMatroskaSimpleTag[] nativeGetMatroskaSimpleTags(long handle)
            throws NativeTagLibException;

    static native boolean nativeAddMatroskaSimpleTag(
            long handle, NativeMatroskaSimpleTag tag
    ) throws NativeTagLibException;

    static native boolean nativeReplaceMatroskaSimpleTag(
            long handle, int index, NativeMatroskaSimpleTag tag
    ) throws NativeTagLibException;

    static native boolean nativeRemoveMatroskaSimpleTag(long handle, int index)
            throws NativeTagLibException;

    static native boolean nativeRemoveAllMatroskaSimpleTags(long handle)
            throws NativeTagLibException;

    static native NativeMatroskaChapterEdition[] nativeGetMatroskaChapterEditions(long handle)
            throws NativeTagLibException;

    static native boolean nativeSetMatroskaChapterEditions(
            long handle, NativeMatroskaChapterEdition[] editions
    ) throws NativeTagLibException;

    static native NativeMatroskaAttachment[] nativeGetMatroskaAttachments(long handle)
            throws NativeTagLibException;

    static native byte[] nativeReadMatroskaAttachment(long handle, int index)
            throws NativeTagLibException;

    static native boolean nativeAddMatroskaAttachment(
            long handle, String fileName, String mediaType, String description,
            long uid, byte[] data
    ) throws NativeTagLibException;

    static native boolean nativeReplaceMatroskaAttachment(
            long handle, int index, String fileName, String mediaType, String description,
            long uid, byte[] data
    ) throws NativeTagLibException;

    static native boolean nativeRemoveMatroskaAttachment(long handle, int index)
            throws NativeTagLibException;

    static native boolean nativeRemoveAllMatroskaAttachments(long handle)
            throws NativeTagLibException;

    static native NativeModAudioProperties nativeGetModAudioProperties(long handle)
            throws NativeTagLibException;

    static native NativeItAudioProperties nativeGetItAudioProperties(long handle)
            throws NativeTagLibException;

    static native NativeS3mAudioProperties nativeGetS3mAudioProperties(long handle)
            throws NativeTagLibException;

    static native NativeXmAudioProperties nativeGetXmAudioProperties(long handle)
            throws NativeTagLibException;

    static native NativeWavInfoField[] nativeGetWavInfoFields(long handle)
            throws NativeTagLibException;

    static native NativeWavInfoField nativeGetWavInfoField(long handle, String id)
            throws NativeTagLibException;

    static native void nativeSetWavInfoField(long handle, String id, String value)
            throws NativeTagLibException;

    static native void nativeRemoveWavInfoField(long handle, String id)
            throws NativeTagLibException;

    static native NativeWavBroadcastInfo nativeGetWavBroadcastInfo(long handle)
            throws NativeTagLibException;

    static native byte[] nativeGetWavBextData(long handle)
            throws NativeTagLibException;

    static native void nativeSetWavBextData(long handle, byte[] value)
            throws NativeTagLibException;

    static native String nativeGetWavIXMLData(long handle)
            throws NativeTagLibException;

    static native void nativeSetWavIXMLData(long handle, String value)
            throws NativeTagLibException;

    static native NativeRiffChunkSnapshot nativeGetRiffChunkSnapshot(long handle)
            throws NativeTagLibException;

    static native byte[] nativeReadRiffChunkData(long handle, int index)
            throws NativeTagLibException;

    static native boolean nativeHasMp4Tag(long handle)
            throws NativeTagLibException;

    static native NativeApeItem[] nativeGetApeItems(long handle)
            throws NativeTagLibException;

    static native NativeApeItem nativeGetApeItem(long handle, String key)
            throws NativeTagLibException;

    static native NativeApeTagInfo nativeGetApeTagInfo(long handle)
            throws NativeTagLibException;

    static native void nativeSetApeItem(long handle, NativeApeItem item)
            throws NativeTagLibException;

    static native void nativeRemoveApeItem(long handle, String key)
            throws NativeTagLibException;

    static native NativeAsfAttribute[] nativeGetAsfAttributes(long handle)
            throws NativeTagLibException;

    static native NativeAsfAttribute[] nativeGetAsfAttributesForName(long handle, String name)
            throws NativeTagLibException;

    static native boolean nativeHasAsfAttribute(long handle, String name)
            throws NativeTagLibException;

    static native void nativeSetAsfAttribute(long handle, NativeAsfAttribute attribute)
            throws NativeTagLibException;

    static native void nativeSetAsfAttributes(
            long handle, String name, NativeAsfAttribute[] attributes
    ) throws NativeTagLibException;

    static native void nativeAddAsfAttribute(long handle, NativeAsfAttribute attribute)
            throws NativeTagLibException;

    static native void nativeRemoveAsfAttribute(long handle, String name)
            throws NativeTagLibException;

    static native NativeMp4Item[] nativeGetMp4Items(long handle)
            throws NativeTagLibException;

    static native NativeMp4Item nativeGetMp4Item(long handle, String key)
            throws NativeTagLibException;

    static native String nativeGetMp4ItemHandler(long handle, String key)
            throws NativeTagLibException;

    static native void nativeSetMp4Item(long handle, NativeMp4Item item)
            throws NativeTagLibException;

    static native void nativeRemoveMp4Item(long handle, String key)
            throws NativeTagLibException;

    static native NativeMp4Atom[] nativeGetMp4Atoms(long handle)
            throws NativeTagLibException;

    static native byte[] nativeGetMp4AtomPayload(
            long handle, long snapshotGeneration, int snapshotIndex
    ) throws NativeTagLibException;

    static native NativeMp4ChapterList nativeGetMp4Chapters(long handle, int system)
            throws NativeTagLibException;

    static native void nativeSetMp4Chapters(
            long handle, int system, String[] titles, long[] startTimesMillis
    ) throws NativeTagLibException;

    static native void nativeRemoveMp4Chapters(long handle, int system)
            throws NativeTagLibException;

    static native void nativeSetId3v1GenreNumber(long handle, int genreNumber)
            throws NativeTagLibException;

    static native String[] nativeGetId3v1Genres();

    static native NativeTagSnapshot nativeGetTagProperties(
            long handle, String typeName
    ) throws NativeTagLibException;

    static native NativeWriteResult nativeSetTagProperties(
            long handle, String typeName, String[] keys, String[][] values
    ) throws NativeTagLibException;

    static native NativeWriteResult nativeUpdateTagProperties(
            long handle, String typeName, String[] keys, String[][] values
    ) throws NativeTagLibException;

    static native NativeWriteResult nativeMergeTagProperties(
            long handle, String typeName, String[] keys, String[][] values
    ) throws NativeTagLibException;

    static native NativeWriteResult nativeRemoveTagProperties(
            long handle, String typeName, String[] keys
    ) throws NativeTagLibException;

    static native void nativeRemoveTagUnsupportedProperties(
            long handle, String typeName, String[] keys
    ) throws NativeTagLibException;

    static native String[] nativeGetTagComplexPropertyKeys(
            long handle, String typeName
    ) throws NativeTagLibException;

    static native NativeComplexProperty[] nativeGetTagComplexProperties(
            long handle, String typeName, String key
    ) throws NativeTagLibException;

    static native boolean nativeSetTagComplexProperties(
            long handle, String typeName, String key, NativeComplexProperty[] values
    ) throws NativeTagLibException;

    static native NativeTagSnapshot nativeGetTagSnapshot(
            long handle
    ) throws NativeTagLibException;

    static native NativeBatchReadResult nativeReadBatch(
            long handle,
            String[] propertyKeys,
            boolean includeAudioProperties,
            boolean includeArtworkInfo,
            boolean includeFormatInfo
    ) throws NativeTagLibException;

    static native NativeIoMetrics nativeGetIoMetrics(
            long handle
    ) throws NativeTagLibException;

    static native NativeArtworkInfo[] nativeGetArtworkInfo(
            long handle
    ) throws NativeTagLibException;

    static native NativeArtwork nativeGetArtwork(
            long handle,
            int index
    ) throws NativeTagLibException;

    static native String[] nativeGetComplexPropertyKeys(
            long handle
    ) throws NativeTagLibException;

    static native NativeComplexProperty[] nativeGetComplexProperties(
            long handle,
            String key
    ) throws NativeTagLibException;

    static native boolean nativeSetComplexProperties(
            long handle,
            String key,
            NativeComplexProperty[] values
    ) throws NativeTagLibException;

    static native NativeWriteResult nativeSetProperties(
            long handle,
            String[] propertyKeys,
            String[][] propertyValues
    ) throws NativeTagLibException;

    static native NativeWriteResult nativeUpdateProperties(
            long handle,
            String[] propertyKeys,
            String[][] propertyValues
    ) throws NativeTagLibException;

    static native NativeWriteResult nativeMergeProperties(
            long handle,
            String[] propertyKeys,
            String[][] propertyValues
    ) throws NativeTagLibException;

    static native NativeWriteResult nativeRemoveProperties(
            long handle,
            String[] propertyKeys
    ) throws NativeTagLibException;

    static native void nativeRemoveUnsupportedProperties(
            long handle,
            String[] keys
    ) throws NativeTagLibException;

    static native boolean nativeSave(
            long handle,
            int id3v2Version,
            int matroskaWriteStyle
    ) throws NativeTagLibException;

    static native void nativeInvalidateWriteState(
            long handle
    ) throws NativeTagLibException;

    static native boolean nativeIsWriteFailed(
            long handle
    ) throws NativeTagLibException;

    static native int nativeGetLifecycleState(
            long handle
    ) throws NativeTagLibException;

    static native int nativePublish(
            long handle,
            int directoryFileDescriptor,
            String destinationName,
            String temporaryName
    ) throws NativeTagLibException;

    static native int nativePublishContentUri(
            long handle,
            int destinationFileDescriptor
    ) throws NativeTagLibException;

    static native void nativeClose(
            long handle
    ) throws NativeTagLibException;
}
