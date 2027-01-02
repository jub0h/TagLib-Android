package io.github.jub0h.taglib.android.publication;

import android.content.Context;
import android.util.Base64;
import androidx.test.ext.junit.runners.AndroidJUnit4;
import androidx.test.platform.app.InstrumentationRegistry;
import io.github.jub0h.taglib.android.TagLib;
import io.github.jub0h.taglib.android.TagLibException;
import io.github.jub0h.taglib.android.TagSession;
import io.github.jub0h.taglib.android.core.AudioTagType;
import io.github.jub0h.taglib.android.mp4.Mp4Chapter;
import io.github.jub0h.taglib.android.mp4.Mp4ChapterListState;
import io.github.jub0h.taglib.android.mp4.Mp4ChapterSystem;
import io.github.jub0h.taglib.android.mp4.Mp4CoverArt;
import io.github.jub0h.taglib.android.mp4.Mp4CoverArtFormat;
import io.github.jub0h.taglib.android.mp4.Mp4CoverArtValue;
import io.github.jub0h.taglib.android.mp4.Mp4Item;
import io.github.jub0h.taglib.android.mp4.Mp4ItemValue;
import io.github.jub0h.taglib.android.riff.RiffChunkInfo;
import io.github.jub0h.taglib.android.riff.RiffChunkSnapshot;
import java.io.ByteArrayOutputStream;
import java.io.File;
import java.io.FileInputStream;
import java.io.FileOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.lang.reflect.Constructor;
import java.lang.reflect.Field;
import java.nio.ByteBuffer;
import java.nio.ByteOrder;
import java.util.ArrayList;
import java.util.Collections;
import java.util.List;
import java.util.Map;
import org.junit.After;
import org.junit.Before;
import org.junit.Test;
import org.junit.runner.RunWith;
import kotlin.Unit;
import kotlin.jvm.functions.Function1;
import static org.junit.Assert.assertArrayEquals;
import static org.junit.Assert.assertEquals;
import static org.junit.Assert.assertFalse;
import static org.junit.Assert.assertNotNull;
import static org.junit.Assert.assertNull;
import static org.junit.Assert.assertSame;
import static org.junit.Assert.assertTrue;
import static org.junit.Assert.fail;

/** Exercises Working Copy saving, metadata preservation, and recovery contracts. */
@RunWith(AndroidJUnit4.class)
public final class WritePreservationInstrumentationTest {

    private static final String MP4_FREEFORM_ITEM_FRAGMENT = "iTunNORM";
    private static final byte[] PNG_ARTWORK = Base64.decode(
            "iVBORw0KGgoAAAANSUhEUgAAAAEAAAABCAQAAAC1HAwCAAAAC0lEQVR42mP8/x8AAwMCAO+/p0sAAAAASUVORK5CYII=",
            Base64.DEFAULT
    );

    private Context targetContext;
    private Context testContext;
    private final List<File> temporaryFiles = new ArrayList<>();

    @Before
    public void setUp() {
        targetContext = InstrumentationRegistry.getInstrumentation().getTargetContext();
        testContext = InstrumentationRegistry.getInstrumentation().getContext();
    }

    @After
    public void tearDown() {
        for (File file : temporaryFiles) {
            if (file.exists()) {
                assertTrue("Unable to remove temporary fixture: " + file, file.delete());
            }
        }
        temporaryFiles.clear();
    }

    @Test
    public void testSaveWithoutChangesLeavesOriginalSourceUntouched() throws Exception {
        File source = createWaveFile("taglib-noop-save", false, true);
        byte[] original = readFile(source);
        byte[] unknownChunkBefore;

        try (TagSession session = TagLib.open(targetContext, source)) {
            assertEquals(TagSessionState.OPEN, session.getState());
            unknownChunkBefore = session.readRiffChunkData(
                    findRiffChunk(session.getRiffChunkSnapshot(), "JUNK")
            );
            assertArrayEquals(new byte[] {9, 8, 7, 6, 5}, unknownChunkBefore);
            session.save();

            assertEquals(TagSessionState.SAVED, session.getState());
            assertUnknownRiffChunkPreserved(session, unknownChunkBefore);
            assertArrayEquals(
                    "Saving a private Working Copy must not publish to the source automatically.",
                    original,
                    readFile(source)
            );
        }

        assertArrayEquals(original, readFile(source));
    }

    @Test
    public void testWavTransactionPreservesUnknownChunksAndPublishesAllMetadataFamilies()
            throws Exception {
        File source = createWaveFile("taglib-wav-preservation", false, true);
        byte[] original = readFile(source);
        byte[] expectedBext = new byte[] {11, 22, 33, 44, 55, 66};
        String expectedIXml = "<BWFXML><PROJECT>TagLib-Android</PROJECT></BWFXML>";
        String expectedTitle = "WAV preservation title";
        String expectedAlbum = "WAV ID3v2 album";
        String expectedArtist = "WAV ID3v2 artist";
        byte[] unknownChunkBefore;

        try (TagSession session = TagLib.open(targetContext, source)) {
            int unknownChunkIndex = findRiffChunk(session.getRiffChunkSnapshot(), "JUNK");
            unknownChunkBefore = session.readRiffChunkData(unknownChunkIndex);
            assertArrayEquals(new byte[] {9, 8, 7, 6, 5}, unknownChunkBefore);

            TagWriteTransactionResult result = session.writeTransaction(transaction -> {
                transaction.setWavInfoField("INAM", expectedTitle);
                transaction.setTagProperties(
                        AudioTagType.ID3V2,
                        properties(
                                "ALBUM", expectedAlbum,
                                "ARTIST", expectedArtist
                        )
                );
                transaction.setWavBextData(expectedBext);
                transaction.setWavIXMLData(expectedIXml);
                return Unit.INSTANCE;
            });

            assertSavedAndReopened(result);
            assertEquals(TagSessionState.SAVED, session.getState());
            assertEquals(expectedTitle, session.wavInfoField("INAM").getValue());
            assertEquals(expectedBext.length, session.getWavBextData().length);
            assertArrayEquals(expectedBext, session.getWavBextData());
            assertEquals(expectedIXml, session.getWavIXMLData());
            assertEquals(
                    Collections.singletonList(expectedAlbum),
                    session.properties(AudioTagType.ID3V2).get("ALBUM")
            );
            assertEquals(
                    Collections.singletonList(expectedArtist),
                    session.properties(AudioTagType.ID3V2).get("ARTIST")
            );
            assertUnknownRiffChunkPreserved(session, unknownChunkBefore);

            assertArrayEquals(
                    "The original WAV must remain untouched until publish().",
                    original,
                    readFile(source)
            );

            TagPublicationResult publication = session.publish();
            assertTrue(publication.isPublished());
            assertArrayEquals(expectedBext, session.getWavBextData());
        }

        assertFalse(
                "Publishing the saved Working Copy should replace the local source.",
                java.util.Arrays.equals(original, readFile(source))
        );

        try (TagSession reopened = TagLib.open(source)) {
            assertEquals(expectedTitle, reopened.wavInfoField("INAM").getValue());
            assertArrayEquals(expectedBext, reopened.getWavBextData());
            assertEquals(expectedIXml, reopened.getWavIXMLData());
            assertEquals(
                    Collections.singletonList(expectedAlbum),
                    reopened.properties(AudioTagType.ID3V2).get("ALBUM")
            );
            assertEquals(
                    Collections.singletonList(expectedArtist),
                    reopened.properties(AudioTagType.ID3V2).get("ARTIST")
            );
            assertUnknownRiffChunkPreserved(reopened, unknownChunkBefore);
        }
    }

    @Test
    public void testInvalidTransactionsDoNotPartiallyMutateAndFirstOperationFailureIsRecoverable()
            throws Exception {
        File source = createWaveFile("taglib-transaction-recovery", false, false);
        byte[] original = readFile(source);

        try (TagSession session = TagLib.open(targetContext, source)) {
            try {
                session.writeTransaction(transaction -> {
                    transaction.setWavInfoField("IART", "must not be applied");
                    transaction.setWavInfoField("B" + (char) 0 + "AD", "invalid identifier");
                    return Unit.INSTANCE;
                });
                fail("The invalid WAV INFO identifier should fail transaction preflight.");
            } catch (IllegalArgumentException expected) {
                // Every operation is preflighted before the first mutation is executed.
            }

            assertEquals(TagSessionState.OPEN, session.getState());
            assertNull(session.wavInfoField("IART"));
            assertArrayEquals(original, readFile(source));

            TagWriteTransactionResult failedMutation = session.writeTransaction(transaction -> {
                transaction.setMp4Chapters(
                        Mp4ChapterSystem.NERO,
                        Collections.singletonList(new Mp4Chapter("Invalid on WAV", 0L, null))
                );
                transaction.setWavInfoField("IART", "must not be reached");
                return Unit.INSTANCE;
            });

            assertFalse(failedMutation.getSaved());
            assertEquals(TagWriteSaveStatus.NOT_ATTEMPTED, failedMutation.getSaveStatus());
            assertTrue(failedMutation.isSessionUsable());
            assertEquals(2, failedMutation.getOperations().size());
            assertEquals(
                    TagWriteOperationStatus.FAILED_UNTRUSTED,
                    failedMutation.getOperations().get(0).getStatus()
            );
            assertEquals(
                    TagWriteOperationStatus.NOT_ATTEMPTED,
                    failedMutation.getOperations().get(1).getStatus()
            );
            assertEquals(TagSessionState.OPEN, session.getState());
            assertNull(session.wavInfoField("IART"));

            TagWriteTransactionResult recovered = session.writeTransaction(transaction -> {
                transaction.setWavInfoField("IART", "recovered after rejected mutation");
                return Unit.INSTANCE;
            });
            assertSavedAndReopened(recovered);
            assertEquals(
                    "recovered after rejected mutation",
                    session.wavInfoField("IART").getValue()
            );
            assertArrayEquals(
                    "Recovery and save still operate on the private Working Copy.",
                    original,
                    readFile(source)
            );

            TagWriteTransactionResult partialFailure = session.writeTransaction(transaction -> {
                transaction.setWavInfoField("IART", "mutation before failure");
                transaction.setMp4Chapters(
                        Mp4ChapterSystem.NERO,
                        Collections.singletonList(new Mp4Chapter("Invalid on WAV", 0L, null))
                );
                return Unit.INSTANCE;
            });
            assertFalse(partialFailure.getSaved());
            assertEquals(TagWriteSaveStatus.NOT_ATTEMPTED, partialFailure.getSaveStatus());
            assertFalse(partialFailure.isSessionUsable());
            assertEquals(
                    TagWriteOperationStatus.APPLIED,
                    partialFailure.getOperations().get(0).getStatus()
            );
            assertEquals(
                    TagWriteOperationStatus.FAILED_UNTRUSTED,
                    partialFailure.getOperations().get(1).getStatus()
            );
            assertEquals(
                    TagSessionState.WRITE_FAILED_REQUIRES_REOPEN,
                    session.getState()
            );
            assertArrayEquals(original, readFile(source));
        }
    }

    @Test
    public void testFatalTransactionFailureInvalidatesAndRethrowsOriginalError()
            throws Exception {
        File source = createWaveFile("taglib-fatal-transaction-failure", false, false);
        byte[] original = readFile(source);
        OutOfMemoryError injectedFailure = new OutOfMemoryError(
                "Injected transaction allocation failure."
        );

        try (TagSession session = TagLib.open(targetContext, source)) {
            try {
                session.writeTransaction(transaction -> {
                    transaction.setWavInfoField("IART", "mutation before fatal failure");
                    appendFatalFailureOperation(transaction, injectedFailure);
                    return Unit.INSTANCE;
                });
                fail("The injected fatal transaction failure should be rethrown.");
            } catch (OutOfMemoryError actualFailure) {
                assertSame(injectedFailure, actualFailure);
            }

            assertEquals(
                    TagSessionState.WRITE_FAILED_REQUIRES_REOPEN,
                    session.getState()
            );
            assertFalse(session.isClosed());
            try {
                session.setWavInfoField("INAM", "must not be applied after fatal failure");
                fail("A session invalidated by a fatal transaction failure must reject writes.");
            } catch (TagLibException expected) {
                // The native session must reject every later mutation until reopened.
            }
            assertArrayEquals(
                    "A failed transaction must never publish its private Working Copy.",
                    original,
                    readFile(source)
            );
        }
    }

    @Test
    public void testSaveFailureInvalidatesSessionWithoutPublishingDamagedWorkingCopy()
            throws Exception {
        File source = createWaveFile("taglib-empty-bext-save-failure", true, false);
        byte[] original = readFile(source);

        try (TagSession session = TagLib.open(targetContext, source)) {
            assertNotNull(session.getWavBextData());
            assertEquals(0, session.getWavBextData().length);

            TagWriteTransactionResult result = session.writeTransaction(transaction -> {
                transaction.setWavInfoField("INAM", "must not reach the source");
                return Unit.INSTANCE;
            });

            assertFalse(result.getSaved());
            assertEquals(TagWriteSaveStatus.FAILED, result.getSaveStatus());
            assertNotNull(result.getSaveFailure());
            assertTrue(result.getSessionInvalidated());
            assertFalse(result.isSessionUsable());
            assertEquals(
                    TagSessionState.WRITE_FAILED_REQUIRES_REOPEN,
                    session.getState()
            );
            assertArrayEquals(original, readFile(source));
        }

        try (TagSession reopened = TagLib.open(source)) {
            assertNotNull(reopened.getWavBextData());
            assertEquals(0, reopened.getWavBextData().length);
            assertNull(reopened.wavInfoField("INAM"));
        }
    }

    @Test
    public void testMp4ArtworkChapterDeletionAndFreeformItemPreservation() throws Exception {
        File source = copyMp4Fixture();
        byte[] original = readFile(source);
        String expectedTitle = "MP4 preservation title";
        String expectedArtist = "MP4 preservation artist";
        List<Mp4Chapter> chapters = new ArrayList<>();
        chapters.add(new Mp4Chapter("Opening", 0L, null));
        chapters.add(new Mp4Chapter("Main", 1000L, null));
        String freeformKey;
        String freeformSignature;

        try (TagSession session = TagLib.open(targetContext, source)) {
            Mp4Item originalFreeform = findFreeformItem(session.mp4Items());
            assertNotNull("The source fixture must contain a freeform metadata item.", originalFreeform);
            freeformKey = originalFreeform.getKey();
            freeformSignature = mp4ItemSignature(originalFreeform);

            TagWriteTransactionResult created = session.writeTransaction(transaction -> {
                transaction.updateProperties(properties(
                        "TITLE", expectedTitle,
                        "ARTIST", expectedArtist
                ));
                transaction.setMp4CoverArt(Collections.singletonList(
                        new Mp4CoverArt(Mp4CoverArtFormat.PNG, PNG_ARTWORK)
                ));
                transaction.setMp4Chapters(Mp4ChapterSystem.NERO, chapters);
                transaction.setMp4Chapters(Mp4ChapterSystem.QUICKTIME, chapters);
                return Unit.INSTANCE;
            });

            assertSavedAndReopened(created);
            assertEquals(2, session.mp4Chapters(Mp4ChapterSystem.NERO).getChapters().size());
            assertEquals(2, session.mp4Chapters(Mp4ChapterSystem.QUICKTIME).getChapters().size());
            assertMp4CoverArt(session.mp4CoverArt());
            assertEquals(freeformSignature, mp4ItemSignature(session.mp4Item(freeformKey)));

            TagWriteTransactionResult removed = session.writeTransaction(transaction -> {
                transaction.removeMp4Chapters(Mp4ChapterSystem.QUICKTIME);
                return Unit.INSTANCE;
            });
            assertSavedAndReopened(removed);
            assertEquals(
                    Mp4ChapterListState.PRESENT,
                    session.mp4Chapters(Mp4ChapterSystem.NERO).getState()
            );
            assertEquals(2, session.mp4Chapters(Mp4ChapterSystem.NERO).getChapters().size());
            assertEquals(
                    Mp4ChapterListState.ABSENT,
                    session.mp4Chapters(Mp4ChapterSystem.QUICKTIME).getState()
            );
            assertMp4CoverArt(session.mp4CoverArt());
            assertEquals(freeformSignature, mp4ItemSignature(session.mp4Item(freeformKey)));
            assertArrayEquals(
                    "MP4 save must not publish before the explicit publication call.",
                    original,
                    readFile(source)
            );

            TagPublicationResult publication = session.publish();
            assertTrue(publication.isPublished());
        }

        assertFalse(java.util.Arrays.equals(original, readFile(source)));
        try (TagSession reopened = TagLib.open(source)) {
            assertEquals(
                    Collections.singletonList(expectedTitle),
                    reopened.properties(AudioTagType.MP4_ITEM_LIST).get("TITLE")
            );
            assertEquals(
                    Collections.singletonList(expectedArtist),
                    reopened.properties(AudioTagType.MP4_ITEM_LIST).get("ARTIST")
            );
            assertEquals(
                    Mp4ChapterListState.PRESENT,
                    reopened.mp4Chapters(Mp4ChapterSystem.NERO).getState()
            );
            assertEquals(2, reopened.mp4Chapters(Mp4ChapterSystem.NERO).getChapters().size());
            assertEquals(
                    Mp4ChapterListState.ABSENT,
                    reopened.mp4Chapters(Mp4ChapterSystem.QUICKTIME).getState()
            );
            assertMp4CoverArt(reopened.mp4CoverArt());
            assertEquals(freeformSignature, mp4ItemSignature(reopened.mp4Item(freeformKey)));
        }
    }

    private static void appendFatalFailureOperation(
            Object transaction,
            OutOfMemoryError failure
    ) {
        try {
            Field operationsField = transaction.getClass().getDeclaredField("operations");
            operationsField.setAccessible(true);
            @SuppressWarnings("unchecked")
            List<Object> operations = (List<Object>) operationsField.get(transaction);

            Class<?> operationClass = Class.forName(
                    "io.github.jub0h.taglib.android.internal.publication.TagWriteTransactionOperation"
            );
            Constructor<?> constructor = operationClass.getDeclaredConstructor(
                    String.class,
                    Function1.class,
                    Function1.class
            );
            constructor.setAccessible(true);

            Function1<Object, Object> preflight = ignored -> Unit.INSTANCE;
            Function1<Object, Object> execute = ignored -> {
                throw failure;
            };
            operations.add(constructor.newInstance(
                    "injectedFatalFailure",
                    preflight,
                    execute
            ));
        } catch (ReflectiveOperationException failureToInject) {
            throw new AssertionError("Unable to inject the fatal transaction failure.", failureToInject);
        }
    }

    private static byte[] readFile(File file) throws IOException {
        try (InputStream input = new FileInputStream(file);
             ByteArrayOutputStream output = new ByteArrayOutputStream()) {
            byte[] buffer = new byte[4096];
            int count;
            while ((count = input.read(buffer)) != -1) {
                output.write(buffer, 0, count);
            }
            return output.toByteArray();
        }
    }

    private File createWaveFile(String prefix, boolean emptyBext, boolean includeJunk)
            throws IOException {
        ByteArrayOutputStream body = new ByteArrayOutputStream();
        body.write("WAVE".getBytes(java.nio.charset.StandardCharsets.US_ASCII));

        ByteBuffer format = ByteBuffer.allocate(16).order(ByteOrder.LITTLE_ENDIAN);
        format.putShort((short) 1);
        format.putShort((short) 2);
        format.putInt(44100);
        format.putInt(176400);
        format.putShort((short) 4);
        format.putShort((short) 16);
        writeChunk(body, "fmt ", format.array());

        if (includeJunk) {
            writeChunk(body, "JUNK", new byte[] {9, 8, 7, 6, 5});
        }
        if (emptyBext) {
            writeChunk(body, "bext", new byte[0]);
        }
        writeChunk(body, "data", new byte[8192]);

        byte[] riffBody = body.toByteArray();
        ByteArrayOutputStream fileBytes = new ByteArrayOutputStream(riffBody.length + 8);
        fileBytes.write("RIFF".getBytes(java.nio.charset.StandardCharsets.US_ASCII));
        writeLittleEndianInt(fileBytes, riffBody.length);
        fileBytes.write(riffBody);

        File file = File.createTempFile(prefix, ".wav", targetContext.getCacheDir());
        try (FileOutputStream output = new FileOutputStream(file)) {
            output.write(fileBytes.toByteArray());
            output.getFD().sync();
        }
        temporaryFiles.add(file);
        return file;
    }

    private static void writeChunk(ByteArrayOutputStream output, String id, byte[] payload)
            throws IOException {
        output.write(id.getBytes(java.nio.charset.StandardCharsets.US_ASCII));
        writeLittleEndianInt(output, payload.length);
        output.write(payload);
        if ((payload.length & 1) != 0) {
            output.write(0);
        }
    }

    private static void writeLittleEndianInt(ByteArrayOutputStream output, int value)
            throws IOException {
        output.write(value & 0xFF);
        output.write((value >>> 8) & 0xFF);
        output.write((value >>> 16) & 0xFF);
        output.write((value >>> 24) & 0xFF);
    }

    private File copyMp4Fixture() throws IOException {
        File file = File.createTempFile("taglib-mp4-preservation", ".m4a", targetContext.getCacheDir());
        try (InputStream input = testContext.getAssets().open("has-tags.m4a");
             FileOutputStream output = new FileOutputStream(file)) {
            byte[] buffer = new byte[4096];
            int count;
            while ((count = input.read(buffer)) != -1) {
                output.write(buffer, 0, count);
            }
            output.getFD().sync();
        }
        temporaryFiles.add(file);
        return file;
    }

    private static int findRiffChunk(RiffChunkSnapshot snapshot, String id) {
        assertNotNull(snapshot);
        for (RiffChunkInfo chunk : snapshot.getChunks()) {
            if (id.equals(chunk.getId())) {
                return chunk.getIndex();
            }
        }
        fail("Missing expected RIFF chunk: " + id);
        return -1;
    }

    private static void assertUnknownRiffChunkPreserved(
            TagSession session,
            byte[] expectedPayload
    ) throws Exception {
        int index = findRiffChunk(session.getRiffChunkSnapshot(), "JUNK");
        assertArrayEquals(expectedPayload, session.readRiffChunkData(index));
    }

    private static Map<String, List<String>> properties(String... keyValues) {
        if ((keyValues.length & 1) != 0) {
            throw new IllegalArgumentException("Property arguments must be key/value pairs.");
        }
        java.util.LinkedHashMap<String, List<String>> properties = new java.util.LinkedHashMap<>();
        for (int index = 0; index < keyValues.length; index += 2) {
            properties.put(keyValues[index], Collections.singletonList(keyValues[index + 1]));
        }
        return properties;
    }

    private static void assertSavedAndReopened(TagWriteTransactionResult result) {
        assertNotNull(result);
        assertTrue("The transaction did not save completely: " + result.getSaveFailure(),
                result.getSaved());
        assertEquals(TagWriteSaveStatus.SAVED_AND_REOPENED, result.getSaveStatus());
        assertTrue(result.getWorkingCopyReopenedAndValidated());
        assertTrue(result.isSessionUsable());
        assertTrue(result.isComplete());
    }

    private static Mp4Item findFreeformItem(List<Mp4Item> items) {
        for (Mp4Item item : items) {
            if (item.getKey().contains(MP4_FREEFORM_ITEM_FRAGMENT)) {
                return item;
            }
        }
        return null;
    }

    private static String mp4ItemSignature(Mp4Item item) {
        assertNotNull(item);
        StringBuilder signature = new StringBuilder();
        signature.append(item.getKey()).append('|')
                .append(item.getHandler()).append('|')
                .append(item.getAtomDataType()).append('|');
        Mp4ItemValue value = item.getValue();
        if (value instanceof Mp4ItemValue.StringListValue) {
            signature.append(((Mp4ItemValue.StringListValue) value).getValues());
        } else if (value instanceof Mp4ItemValue.ByteVectorListValue) {
            for (byte[] bytes : ((Mp4ItemValue.ByteVectorListValue) value).getValues()) {
                signature.append(Base64.encodeToString(bytes, Base64.NO_WRAP)).append(';');
            }
        } else if (value instanceof Mp4ItemValue.CoverArtListValue) {
            for (Mp4CoverArtValue cover : ((Mp4ItemValue.CoverArtListValue) value).getValues()) {
                signature.append(cover.getFormat()).append(':')
                        .append(Base64.encodeToString(cover.getData(), Base64.NO_WRAP)).append(';');
            }
        } else if (value instanceof Mp4ItemValue.StemValue) {
            signature.append(Base64.encodeToString(
                    ((Mp4ItemValue.StemValue) value).getData(), Base64.NO_WRAP
            ));
        } else if (value instanceof Mp4ItemValue.OpaqueValue) {
            signature.append(Base64.encodeToString(
                    ((Mp4ItemValue.OpaqueValue) value).getData(), Base64.NO_WRAP
            ));
        } else {
            signature.append(value);
        }
        return signature.toString();
    }

    private static void assertMp4CoverArt(List<Mp4CoverArt> coverArts) {
        assertEquals(1, coverArts.size());
        assertEquals(Mp4CoverArtFormat.PNG, coverArts.get(0).getFormat());
        assertArrayEquals(PNG_ARTWORK, coverArts.get(0).getData());
    }
}
