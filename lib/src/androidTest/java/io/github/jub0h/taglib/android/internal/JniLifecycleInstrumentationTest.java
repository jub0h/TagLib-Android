package io.github.jub0h.taglib.android.internal;

import android.content.Context;
import android.os.ParcelFileDescriptor;
import androidx.test.ext.junit.runners.AndroidJUnit4;
import androidx.test.platform.app.InstrumentationRegistry;
import org.junit.After;
import org.junit.Before;
import org.junit.Test;
import org.junit.runner.RunWith;
import io.github.jub0h.taglib.android.OpenOptions;
import io.github.jub0h.taglib.android.TagLib;
import io.github.jub0h.taglib.android.TagLibException;
import io.github.jub0h.taglib.android.TagSession;
import io.github.jub0h.taglib.android.toolkit.VersionNumber;
import java.io.File;
import java.io.FileOutputStream;
import java.io.IOException;
import java.nio.ByteBuffer;
import java.nio.ByteOrder;
import java.util.HashSet;
import java.util.Set;
import java.util.concurrent.CountDownLatch;
import java.util.concurrent.ExecutorService;
import java.util.concurrent.Executors;
import java.util.concurrent.Future;
import java.util.concurrent.TimeUnit;
import java.util.concurrent.atomic.AtomicInteger;
import java.util.concurrent.atomic.AtomicReference;
import static org.junit.Assert.assertArrayEquals;
import static org.junit.Assert.assertEquals;
import static org.junit.Assert.assertFalse;
import static org.junit.Assert.assertNotNull;
import static org.junit.Assert.assertNull;
import static org.junit.Assert.assertTrue;
import static org.junit.Assert.fail;

/**
 * Exercises the Android JNI boundary and session lifecycle on a real runtime.
 * These tests live in the library module so no consumer application is needed.
 */
@RunWith(AndroidJUnit4.class)
public final class JniLifecycleInstrumentationTest {

    private Context context;
    private File validWaveFile;

    @Before
    public void setUp() throws Exception {
        context = InstrumentationRegistry.getInstrumentation().getTargetContext();
        validWaveFile = createWaveFile(context.getCacheDir());
    }

    @After
    public void tearDown() throws Exception {
        if (validWaveFile != null && validWaveFile.exists() && !validWaveFile.delete()) {
            fail("Unable to remove the temporary WAV fixture.");
        }
    }

    @Test
    public void testNativeBridgeAndRepeatedDetachedSnapshots() throws Exception {
        NativeBridge.ensureLoaded();
        assertEquals("2.3.2", NativeBridge.backendVersion());
        assertEquals(0x020302, NativeBridge.nativeGetTagLibVersion());
        assertEquals(new VersionNumber(2, 3, 2), TagLib.version());

        long handle = openNative(validWaveFile);
        try {
            for (int index = 0; index < 400; index++) {
                NativeTagSnapshot snapshot = NativeBridge.nativeGetTagSnapshot(handle);
                assertNotNull(snapshot);
                assertEquals(snapshot.propertyKeys.length, snapshot.propertyValues.length);

                NativeFormatInfo format = NativeBridge.nativeGetFormatInfo(handle);
                assertNotNull(format);

                NativeBatchReadResult batch = NativeBridge.nativeReadBatch(
                        handle,
                        new String[] {"TITLE"},
                        false,
                        false,
                        true
                );
                assertNotNull(batch);
                assertNotNull(batch.properties);
                assertNotNull(batch.formatInfo);
            }
        } finally {
            NativeBridge.nativeClose(handle);
        }
    }

    @Test
    public void testInvalidAndExpiredHandlesAreTranslatedAndCloseIsIdempotent()
            throws Exception {
        NativeTagLibException invalid = expectNativeFailure(
                () -> NativeBridge.nativeGetTagSnapshot(0L)
        );
        assertEquals(NativeErrorCode.INVALID_ARGUMENT, invalid.code);

        NativeTagLibException expired = expectNativeFailure(
                () -> NativeBridge.nativeGetTagSnapshot(Long.MAX_VALUE)
        );
        assertEquals(NativeErrorCode.SESSION_CLOSED, expired.code);

        NativeBridge.nativeClose(0L);
        NativeBridge.nativeClose(-1L);
        NativeBridge.nativeClose(Long.MAX_VALUE);
        NativeBridge.nativeClose(Long.MAX_VALUE);

        long handle = openNative(validWaveFile);
        NativeBridge.nativeClose(handle);
        NativeBridge.nativeClose(handle);
        NativeTagLibException closed = expectNativeFailure(
                () -> NativeBridge.nativeGetTagSnapshot(handle)
        );
        assertEquals(NativeErrorCode.SESSION_CLOSED, closed.code);
    }

    @Test
    public void testTransportDtosRejectNullAndMismatchedShapes() throws Exception {
        expectFailure(IllegalArgumentException.class, () -> new NativeTagSnapshot(
                new String[] {"TITLE"},
                new String[0][],
                new String[0]
        ));

        expectFailure(NullPointerException.class, () -> new NativeTagSnapshot(
                new String[] {null},
                new String[][] {new String[0]},
                new String[0]
        ));

        expectFailure(IllegalArgumentException.class, () -> new NativeComplexProperty(
                new String[] {"KEY"},
                new NativeComplexValue[0]
        ));

        expectFailure(NullPointerException.class, () -> new NativeBatchReadResult(
                null,
                null,
                null,
                null
        ));

        expectFailure(IllegalArgumentException.class, () -> new NativeComplexValue(
                NativeComplexValue.MAP,
                false,
                0L,
                0.0,
                null,
                null,
                null,
                null,
                null,
                new String[] {"KEY"},
                new NativeComplexValue[0]
        ));

        expectFailure(NullPointerException.class, () -> new NativeComplexValue(
                NativeComplexValue.STRING_LIST,
                false,
                0L,
                0.0,
                null,
                new String[] {null},
                null,
                null,
                null,
                null,
                null
        ));
    }

    @Test
    public void testNativeStringValidationAndBinaryPayloadBudgets() throws Exception {
        NativeTagLibException malformedUnicode = expectNativeFailure(
                () -> NativeBridge.nativeRenderFlacPicture(
                        3,
                        "image/png",
                        String.valueOf((char) 0xD800),
                        0,
                        0,
                        0,
                        0,
                        new byte[] {1}
                )
        );
        assertEquals(NativeErrorCode.INVALID_ARGUMENT, malformedUnicode.code);

        NativeTagLibException embeddedNul = expectNativeFailure(
                () -> NativeBridge.nativeRenderFlacPicture(
                        3,
                        "image/png",
                        "bad" + (char) 0 + "text",
                        0,
                        0,
                        0,
                        0,
                        new byte[0]
                )
        );
        assertEquals(NativeErrorCode.INVALID_ARGUMENT, embeddedNul.code);

        byte[] payload = new byte[1024 * 1024];
        for (int index = 0; index < payload.length; index++) {
            payload[index] = (byte) (index * 31);
        }
        byte[] rendered = NativeBridge.nativeRenderFlacUnknown(7, payload);
        assertArrayEquals(
                "Unknown FLAC metadata block rendering must return only the payload.",
                payload,
                rendered
        );

        byte[] oversized = new byte[0x01000000];
        NativeTagLibException resourceLimit = expectNativeFailure(
                () -> NativeBridge.nativeRenderFlacUnknown(7, oversized)
        );
        assertEquals(NativeErrorCode.RESOURCE_LIMIT, resourceLimit.code);
    }

    @Test
    public void testNativeBatchReadRejectsNullAndDuplicateKeyArrays() throws Exception {
        long handle = openNative(validWaveFile);
        try {
            NativeTagLibException nullKeys = expectNativeFailure(
                    () -> NativeBridge.nativeReadBatch(handle, null, false, false, false)
            );
            assertEquals(NativeErrorCode.INVALID_ARGUMENT, nullKeys.code);

            NativeTagLibException nullKeyElement = expectNativeFailure(
                    () -> NativeBridge.nativeReadBatch(
                            handle,
                            new String[] {"TITLE", null},
                            false,
                            false,
                            false
                    )
            );
            assertEquals(NativeErrorCode.INVALID_ARGUMENT, nullKeyElement.code);

            NativeTagLibException duplicateKeys = expectNativeFailure(
                    () -> NativeBridge.nativeReadBatch(
                            handle,
                            new String[] {"TITLE", "title"},
                            false,
                            false,
                            false
                    )
            );
            assertEquals(NativeErrorCode.INVALID_ARGUMENT, duplicateKeys.code);

            NativeTagLibException nullPayload = expectNativeFailure(
                    () -> NativeBridge.nativeRenderFlacUnknown(7, null)
            );
            assertEquals(NativeErrorCode.INVALID_ARGUMENT, nullPayload.code);
        } finally {
            NativeBridge.nativeClose(handle);
        }
    }

    @Test
    public void testMismatchedMp4ChapterArraysAreInvalidArguments() throws Exception {
        long handle = openNative(validWaveFile);
        try {
            NativeTagLibException failure = expectNativeFailure(
                    () -> NativeBridge.nativeSetMp4Chapters(
                            handle,
                            0,
                            new String[] {"Chapter"},
                            new long[0]
                    )
            );
            assertEquals(NativeErrorCode.INVALID_ARGUMENT, failure.code);
        } finally {
            NativeBridge.nativeClose(handle);
        }
    }

    @Test
    public void testNativeOperationsCanRaceWithHandleCloseWithoutUseAfterFree()
            throws Exception {
        final long handle = openNative(validWaveFile);
        final int readerCount = 3;
        final ExecutorService executor = Executors.newFixedThreadPool(readerCount);
        final CountDownLatch ready = new CountDownLatch(readerCount);
        final CountDownLatch start = new CountDownLatch(1);
        final CountDownLatch firstRead = new CountDownLatch(1);
        final AtomicInteger successfulReads = new AtomicInteger();
        final AtomicReference<Throwable> unexpectedFailure = new AtomicReference<>();
        try {
            Future<?>[] readers = new Future<?>[readerCount];
            for (int reader = 0; reader < readerCount; reader++) {
                readers[reader] = executor.submit(() -> {
                    ready.countDown();
                    start.await();
                    for (int index = 0; index < 2000; index++) {
                        try {
                            assertNotNull(NativeBridge.nativeGetTagSnapshot(handle));
                            successfulReads.incrementAndGet();
                            firstRead.countDown();
                        } catch (NativeTagLibException failure) {
                            if (failure.code != NativeErrorCode.SESSION_CLOSED) {
                                unexpectedFailure.compareAndSet(null, failure);
                            }
                            break;
                        } catch (Throwable failure) {
                            unexpectedFailure.compareAndSet(null, failure);
                            break;
                        }
                    }
                    return null;
                });
            }

            assertTrue(ready.await(5, TimeUnit.SECONDS));
            start.countDown();
            assertTrue("Native readers did not start before close.",
                    firstRead.await(5, TimeUnit.SECONDS));
            Thread.sleep(25L);
            NativeBridge.nativeClose(handle);
            NativeBridge.nativeClose(handle);
            for (Future<?> reader : readers) {
                reader.get(10, TimeUnit.SECONDS);
            }
            assertNull(unexpectedFailure.get());
            assertTrue("Expected at least one native read before close.",
                    successfulReads.get() > 0);
        } finally {
            NativeBridge.nativeClose(handle);
            executor.shutdownNow();
            assertTrue(executor.awaitTermination(5, TimeUnit.SECONDS));
        }
    }

    @Test
    public void testPublicSessionCloseIsIdempotentAndSerializesConcurrentReaders()
            throws Exception {
        final TagSession session = TagLib.open(validWaveFile);
        final int readerCount = 3;
        final ExecutorService executor = Executors.newFixedThreadPool(readerCount);
        final CountDownLatch ready = new CountDownLatch(readerCount);
        final CountDownLatch start = new CountDownLatch(1);
        final CountDownLatch firstRead = new CountDownLatch(1);
        final AtomicReference<Throwable> unexpectedFailure = new AtomicReference<>();
        try {
            Future<?>[] readers = new Future<?>[readerCount];
            for (int reader = 0; reader < readerCount; reader++) {
                readers[reader] = executor.submit(() -> {
                    ready.countDown();
                    start.await();
                    for (int index = 0; index < 1000 && !session.isClosed(); index++) {
                        try {
                            session.properties();
                            firstRead.countDown();
                        } catch (IllegalStateException expectedAfterClose) {
                            break;
                        } catch (Throwable failure) {
                            unexpectedFailure.compareAndSet(null, failure);
                            break;
                        }
                    }
                    return null;
                });
            }

            assertTrue(ready.await(5, TimeUnit.SECONDS));
            start.countDown();
            assertTrue("Kotlin session readers did not start before close.",
                    firstRead.await(5, TimeUnit.SECONDS));
            Thread.sleep(10L);
            session.close();
            session.close();
            for (Future<?> reader : readers) {
                reader.get(10, TimeUnit.SECONDS);
            }

            assertNull(unexpectedFailure.get());
            assertTrue(session.isClosed());
            expectFailure(IllegalStateException.class, session::properties);
        } finally {
            session.close();
            executor.shutdownNow();
            assertTrue(executor.awaitTermination(5, TimeUnit.SECONDS));
        }
    }

    @Test
    public void testAbandonedWorkingCopyIsEventuallyCleaned() throws Exception {
        File abandonedCopy = openAndAbandonWorkingCopy();
        assertTrue("The test must observe the private Working Copy before GC.",
                abandonedCopy.isFile());

        long deadline = System.nanoTime() + TimeUnit.SECONDS.toNanos(15);
        while (abandonedCopy.exists() && System.nanoTime() < deadline) {
            System.gc();
            System.runFinalization();
            Thread.sleep(100L);
        }
        assertFalse("The abandoned session cleanup worker did not remove its Working Copy.",
                abandonedCopy.exists());
    }

    @Test
    public void testPublicErrorTranslationPreservesNativeDiagnostic() throws Exception {
        File malformed = File.createTempFile("taglib-invalid-", ".bin", context.getCacheDir());
        try (FileOutputStream output = new FileOutputStream(malformed)) {
            output.write(new byte[] {0x01, 0x02, 0x03, 0x04, 0x05});
        }

        try {
            TagLib.open(malformed);
            fail("An unrecognized file should not open as an audio session.");
        } catch (TagLibException failure) {
            assertNotNull("Native diagnostics should survive Kotlin exception mapping.",
                    failure.getDiagnostic());
            assertTrue(failure.getDiagnostic().getNativeCode() > 0);
            assertFalse(failure.getDiagnostic().getOperation().isEmpty());
        } finally {
            assertTrue("Unable to remove the malformed test file.", malformed.delete());
        }
    }

    private long openNative(File file) throws Exception {
        try (ParcelFileDescriptor descriptor = ParcelFileDescriptor.open(
                file,
                ParcelFileDescriptor.MODE_READ_ONLY
        )) {
            return NativeSessionAdapter.INSTANCE.open(
                    descriptor.getFd(),
                    -1,
                    null,
                    OpenOptions.DEFAULT
            );
        }
    }

    private File openAndAbandonWorkingCopy() throws Exception {
        File workDirectory = new File(
                new File(context.getNoBackupFilesDir(), "taglib-android"),
                "work"
        );
        Set<String> previousNames = new HashSet<>();
        File[] previousFiles = workDirectory.listFiles();
        if (previousFiles != null) {
            for (File file : previousFiles) {
                previousNames.add(file.getName());
            }
        }

        TagSession abandoned = TagLib.open(context, validWaveFile);
        File[] currentFiles = workDirectory.listFiles();
        assertNotNull("The private Working Copy directory should exist.", currentFiles);
        File result = null;
        for (File file : currentFiles) {
            if (file.getName().startsWith("working-")
                    && file.getName().endsWith(".tmp")
                    && !previousNames.contains(file.getName())) {
                result = file;
                break;
            }
        }
        assertNotNull("Unable to identify the new private Working Copy.", result);
        abandoned = null;
        return result;
    }

    private static File createWaveFile(File directory) throws IOException {
        final int dataBytes = 8192;
        ByteBuffer header = ByteBuffer.allocate(44).order(ByteOrder.LITTLE_ENDIAN);
        header.put(new byte[] {'R', 'I', 'F', 'F'});
        header.putInt(36 + dataBytes);
        header.put(new byte[] {'W', 'A', 'V', 'E'});
        header.put(new byte[] {'f', 'm', 't', ' '});
        header.putInt(16);
        header.putShort((short) 1);
        header.putShort((short) 2);
        header.putInt(44100);
        header.putInt(44100 * 2 * 2);
        header.putShort((short) 4);
        header.putShort((short) 16);
        header.put(new byte[] {'d', 'a', 't', 'a'});
        header.putInt(dataBytes);

        File file = File.createTempFile("taglib-jni-", ".wav", directory);
        try (FileOutputStream output = new FileOutputStream(file)) {
            output.write(header.array());
            output.write(new byte[dataBytes]);
        }
        return file;
    }

    private NativeTagLibException expectNativeFailure(ThrowingRunnable operation)
            throws Exception {
        try {
            operation.run();
        } catch (NativeTagLibException failure) {
            return failure;
        }
        fail("Expected a NativeTagLibException.");
        return null;
    }

    private void expectFailure(
            Class<? extends Throwable> expectedType,
            ThrowingRunnable operation
    ) throws Exception {
        try {
            operation.run();
        } catch (Throwable failure) {
            if (expectedType.isInstance(failure)) {
                return;
            }
            throw new AssertionError(
                    "Expected " + expectedType.getName() + " but received "
                            + failure.getClass().getName(),
                    failure
            );
        }
        fail("Expected " + expectedType.getName() + ".");
    }

    private interface ThrowingRunnable {
        void run() throws Exception;
    }
}
