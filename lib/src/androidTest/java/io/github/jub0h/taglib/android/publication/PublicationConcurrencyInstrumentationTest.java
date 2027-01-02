package io.github.jub0h.taglib.android.publication;

import android.content.Context;
import android.net.Uri;
import android.os.Build;
import android.os.Handler;
import android.os.Looper;
import android.system.Os;
import androidx.test.ext.junit.runners.AndroidJUnit4;
import androidx.test.platform.app.InstrumentationRegistry;
import io.github.jub0h.taglib.android.TagLib;
import io.github.jub0h.taglib.android.TagLibPermissionException;
import io.github.jub0h.taglib.android.TagLibPublishException;
import io.github.jub0h.taglib.android.TagLibSourceChangedException;
import io.github.jub0h.taglib.android.TagLibWritePermissionException;
import io.github.jub0h.taglib.android.TagSession;
import io.github.jub0h.taglib.android.publication.TagPublicationResult.Status;
import java.io.ByteArrayOutputStream;
import java.io.File;
import java.io.FileInputStream;
import java.io.FileOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.nio.ByteBuffer;
import java.nio.ByteOrder;
import java.nio.charset.StandardCharsets;
import java.util.ArrayList;
import java.util.List;
import java.util.UUID;
import java.util.concurrent.CountDownLatch;
import java.util.concurrent.TimeUnit;
import org.junit.After;
import org.junit.Before;
import org.junit.Test;
import org.junit.runner.RunWith;
import static org.junit.Assume.assumeTrue;
import kotlin.Unit;
import static org.junit.Assert.assertArrayEquals;
import static org.junit.Assert.assertEquals;
import static org.junit.Assert.assertFalse;
import static org.junit.Assert.assertNotNull;
import static org.junit.Assert.assertTrue;
import static org.junit.Assert.fail;

/** Exercises publication guarantees, provider failures, concurrent sessions, and orphan recovery. */
@RunWith(AndroidJUnit4.class)
public final class PublicationConcurrencyInstrumentationTest {

    private Context targetContext;
    private Context testContext;
    private final List<File> temporaryFiles = new ArrayList<>();
    private final List<String> providerKeys = new ArrayList<>();

    @Before
    public void setUp() {
        targetContext = InstrumentationRegistry.getInstrumentation().getTargetContext();
        testContext = InstrumentationRegistry.getInstrumentation().getContext();
    }

    @After
    public void tearDown() throws Exception {
        for (File file : temporaryFiles) {
            deleteQuietly(file);
        }
        temporaryFiles.clear();
        for (String key : providerKeys) {
            TestPublicationProvider.clearBacking(testContext, key);
        }
        providerKeys.clear();
    }

    @Test
    public void localPublicationAtomicallyReplacesPathWithoutChangingExistingReaders()
            throws Exception {
        File source = createWaveFile("taglib-atomic-publish");
        byte[] original = readFile(source);
        String expectedTitle = "atomic publication result";

        try (TagSession session = TagLib.open(targetContext, source);
             FileInputStream originalReader = new FileInputStream(source)) {
            editAndSave(session, expectedTitle);

            TagPublicationResult result = session.publish();

            assertTrue(result.isPublished());
            assertTrue("Local publication must use atomic replacement.", result.isAtomic());
            assertTrue("The previous open descriptor must retain the original inode contents.",
                    java.util.Arrays.equals(original, readAll(originalReader)));
            assertFalse("The destination path must expose the saved Working Copy.",
                    java.util.Arrays.equals(original, readFile(source)));
            assertNoPublicationTemporaryFiles(source.getParentFile());
        }

        try (TagSession reopened = TagLib.open(source)) {
            assertEquals(expectedTitle, reopened.wavInfoField("INAM").getValue());
        }
    }

    @Test
    public void concurrentLocalSessionsDoNotOverwriteTheFirstPublishedVersion() throws Exception {
        File source = createWaveFile("taglib-local-concurrent");
        byte[] original = readFile(source);

        try (TagSession first = TagLib.open(targetContext, source);
             TagSession second = TagLib.open(targetContext, source)) {
            editAndSave(first, "first local writer");
            editAndSave(second, "stale local writer");

            TagPublicationResult published = first.publish();
            assertTrue(published.isAtomic());
            byte[] firstPublishedBytes = readFile(source);
            assertFalse(java.util.Arrays.equals(original, firstPublishedBytes));

            try {
                second.publish();
                fail("The second session must not replace a newer local destination version.");
            } catch (TagLibSourceChangedException expected) {
                assertTrue(expected.getMessage().contains("changed")
                        || expected.getMessage().contains("replaced"));
            }

            assertArrayEquals(firstPublishedBytes, readFile(source));
            assertEquals(TagSessionState.SAVED, second.getState());
        }
    }

    @Test
    public void localTemporaryCreationPermissionFailureRemainsRetryable() throws Exception {
        File directory = new File(
                targetContext.getCacheDir(),
                "taglib-publish-permission-" + UUID.randomUUID()
        );
        assertTrue(directory.mkdir());
        temporaryFiles.add(directory);
        File source = new File(directory, "source.wav");
        writeWaveFile(source, 0x09);
        byte[] original = readFile(source);

        try (TagSession session = TagLib.open(targetContext, source)) {
            editAndSave(session, "retry local publication after directory permission");
            Os.chmod(directory.getAbsolutePath(), 0500);
            try {
                session.publish();
                fail("A directory without write permission must reject temporary creation.");
            } catch (TagLibPermissionException expected) {
                assertEquals(TagSessionState.PUBLISH_FAILED_RETRYABLE, session.getState());
            } finally {
                Os.chmod(directory.getAbsolutePath(), 0700);
            }

            assertArrayEquals(original, readFile(source));
            assertNoPublicationTemporaryFiles(directory);
            TagPublicationResult retried = session.publish();
            assertTrue(retried.isPublished());
            assertTrue(retried.isAtomic());
            assertNoPublicationTemporaryFiles(directory);
        }
    }

    @Test
    public void externalSameSizeLocalEditIsRejectedAndPreserved() throws Exception {
        File source = createWaveFile("taglib-local-external-edit");
        byte[] externalBytes;

        try (TagSession session = TagLib.open(targetContext, source)) {
            editAndSave(session, "must not overwrite external edit");
            externalBytes = readFile(source);
            externalBytes[externalBytes.length - 1] ^= 0x5A;
            long originalLastModified = source.lastModified();
            writeBytes(source, externalBytes);
            // Supported filesystems may expose coarse timestamp resolution. Force a distinct
            // mtime so this test exercises version detection rather than filesystem timing.
            long deterministicLastModified = Math.max(
                    originalLastModified + 60_000L,
                    System.currentTimeMillis() + 60_000L
            );
            assertTrue("The test must force a distinct source modification timestamp.",
                    source.setLastModified(deterministicLastModified));
            assertTrue("The external edit must change the observable modification timestamp.",
                    source.lastModified() != originalLastModified);
            assertEquals("The external edit must retain the original file size.",
                    (long) externalBytes.length, source.length());

            try {
                session.publish();
                fail("An in-place external source edit must be rejected before publication.");
            } catch (TagLibSourceChangedException expected) {
                assertNotNull(expected.getMessage());
            }

            assertArrayEquals(externalBytes, readFile(source));
        }
    }

    @Test
    public void externalLocalReplacementIsRejectedAndPreserved() throws Exception {
        File source = createWaveFile("taglib-local-external");
        File replacement = createWaveFile("taglib-local-replacement");
        File displaced = new File(source.getParentFile(), source.getName() + ".displaced");
        temporaryFiles.add(displaced);
        byte[] externalBytes = readFile(replacement);

        try (TagSession session = TagLib.open(targetContext, source)) {
            editAndSave(session, "must not replace external version");
            assertTrue(source.renameTo(displaced));
            assertTrue(replacement.renameTo(source));

            try {
                session.publish();
                fail("A replacement of the original directory entry must be rejected.");
            } catch (TagLibSourceChangedException expected) {
                assertNotNull(expected.getMessage());
            }

            assertArrayEquals(externalBytes, readFile(source));
        }
    }

    @Test
    public void contentUriFastModeDoesNotClaimAtomicityOrReadBackVerification() throws Exception {
        String key = newProviderKey();
        byte[] original = createProviderWaveFile(key, 0x11);
        Uri uri = TestPublicationProvider.uri("fast", key);

        try (TagSession session = TagLib.open(targetContext, uri)) {
            editAndSave(session, "content fast publication");
            TagPublicationResult result = session.publish(PublishMode.FAST);

            assertTrue(result.isPublished());
            assertFalse("Provider writes are not guaranteed to be atomic.", result.isAtomic());
            assertFalse(result.isVerificationRequested());
            assertFalse(result.isVerified());
            assertFalse("FAST publication must write the saved Working Copy to the provider.",
                    java.util.Arrays.equals(original, TestPublicationProvider.readBacking(testContext, key)));
        }

        try (TagSession reopened = TagLib.open(targetContext, uri)) {
            assertEquals("content fast publication", reopened.wavInfoField("INAM").getValue());
        }
    }

    @Test
    public void contentUriVerifiedModeConfirmsCompleteReadBack() throws Exception {
        String key = newProviderKey();
        createProviderWaveFile(key, 0x21);
        Uri uri = TestPublicationProvider.uri("verified", key);

        try (TagSession session = TagLib.open(targetContext, uri)) {
            editAndSave(session, "content verified publication");
            TagPublicationResult result = session.publish(PublishMode.VERIFIED);

            assertTrue(result.isPublished());
            assertFalse(result.isAtomic());
            assertTrue(result.isVerificationRequested());
            assertTrue(result.isVerified());
            assertTrue(result.isDurabilityConfirmed()
                    || result.getStatus() == Status.PUBLISHED_CONTENT_URI_VERIFIED_DURABILITY_UNCONFIRMED);
        }
    }

    @Test
    public void verifiedContentPublicationReportsUnavailableReadBackWithoutClaimingVerification()
            throws Exception {
        String key = newProviderKey();
        createProviderWaveFile(key, 0x31);
        TestPublicationProvider.setBehavior(testContext, key, "readback-unavailable", true);
        Uri uri = TestPublicationProvider.uri("unavailable", key);

        try (TagSession session = TagLib.open(targetContext, uri)) {
            editAndSave(session, "content publication without read access");
            TagPublicationResult result = session.publish(PublishMode.VERIFIED);

            assertTrue(result.isPublished());
            assertFalse(result.isAtomic());
            assertTrue(result.isVerificationRequested());
            assertFalse(result.isVerified());
            assertTrue(
                    result.getStatus() == Status.PUBLISHED_CONTENT_URI_VERIFICATION_UNAVAILABLE_DURABLE
                            || result.getStatus()
                            == Status.PUBLISHED_CONTENT_URI_VERIFICATION_UNAVAILABLE_DURABILITY_UNCONFIRMED
            );
        }
    }

    @Test
    public void verifiedContentPublicationReportsMismatchAfterDestinationWasModified()
            throws Exception {
        String key = newProviderKey();
        byte[] original = createProviderWaveFile(key, 0x41);
        TestPublicationProvider.writeFixture(testContext, key, true, buildWaveFile(0x72));
        TestPublicationProvider.setBehavior(testContext, key, "readback-mismatch", true);
        Uri uri = TestPublicationProvider.uri("mismatch", key);

        try (TagSession session = TagLib.open(targetContext, uri)) {
            editAndSave(session, "content publication mismatch");
            try {
                session.publish(PublishMode.VERIFIED);
                fail("A different provider read-back must not be reported as verified.");
            } catch (TagLibPublishException expected) {
                assertEquals(TagLibPublishException.Reason.CONTENT_VERIFY_FAILED, expected.getReason());
                assertTrue(expected.getDestinationMayBeModified());
            }
            assertEquals("A post-write verification failure must not be reported as retryable.",
                    TagSessionState.SAVED, session.getState());
        }

        byte[] published = TestPublicationProvider.readBacking(testContext, key);
        assertFalse("The provider destination must contain the published Working Copy.",
                java.util.Arrays.equals(original, published));
    }

    @Test
    public void deniedContentWriteIsRetryableAfterPermissionIsRestored() throws Exception {
        String key = newProviderKey();
        byte[] original = createProviderWaveFile(key, 0x51);
        Uri uri = TestPublicationProvider.uri("permission", key);

        try (TagSession session = TagLib.open(targetContext, uri)) {
            editAndSave(session, "retry after provider permission");
            // Simulate a persisted write grant being revoked after the source was opened.
            TestPublicationProvider.setBehavior(testContext, key, "deny-write", true);
            try {
                session.publish(PublishMode.VERIFIED);
                fail("The configured provider must deny its first write open.");
            } catch (TagLibPermissionException expected) {
                assertEquals(TagSessionState.PUBLISH_FAILED_RETRYABLE, session.getState());
            }
            assertArrayEquals("A permission failure before descriptor acquisition must not modify the provider.",
                    original, TestPublicationProvider.readBacking(testContext, key));

            TestPublicationProvider.setBehavior(testContext, key, "deny-write", false);
            TagPublicationResult retried = session.publish(PublishMode.VERIFIED);
            assertTrue(retried.isPublished());
            assertTrue(retried.isVerified());
            assertEquals(TagSessionState.SAVED, session.getState());
        }
    }

    @Test
    public void recoverableProviderPermissionExposesActionAndCanBeRetriedAfterApproval()
            throws Exception {
        assumeTrue("Recoverable provider permissions require Android 10 or newer.",
                Build.VERSION.SDK_INT >= Build.VERSION_CODES.Q);
        String key = newProviderKey();
        createProviderWaveFile(key, 0x56);
        Uri uri = TestPublicationProvider.uri("recoverable", key);

        try (TagSession session = TagLib.open(targetContext, uri)) {
            editAndSave(session, "retry after recoverable provider permission");
            TestPublicationProvider.setBehavior(testContext, key, "recoverable-write", true);

            TagLibWritePermissionException permissionFailure;
            try {
                session.publish(PublishMode.VERIFIED);
                throw new AssertionError("The provider must request recoverable user approval.");
            } catch (TagLibWritePermissionException expected) {
                permissionFailure = expected;
            }
            assertNotNull(permissionFailure.getIntentSender());
            assertEquals(TagSessionState.PUBLISH_FAILED_RETRYABLE, session.getState());

            CountDownLatch approvalCompleted = new CountDownLatch(1);
            permissionFailure.getIntentSender().sendIntent(
                    testContext,
                    0,
                    null,
                    (sender, intent, resultCode, resultData, resultExtras) ->
                            approvalCompleted.countDown(),
                    new Handler(Looper.getMainLooper())
            );
            assertTrue(
                    "The recoverable permission action must finish before publication is retried.",
                    approvalCompleted.await(10, TimeUnit.SECONDS)
            );

            TagPublicationResult retried = session.publish(PublishMode.VERIFIED);
            assertTrue(retried.isPublished());
            assertTrue(retried.isVerified());
            assertEquals(TagSessionState.SAVED, session.getState());
        }
    }

    @Test
    public void retryablePermissionStateIsClearedWhenNextAttemptDetectsSourceChange()
            throws Exception {
        String key = newProviderKey();
        byte[] originalBytes = createProviderWaveFile(key, 0x58);
        Uri uri = TestPublicationProvider.uri("revoked-then-changed", key);

        try (TagSession session = TagLib.open(targetContext, uri)) {
            editAndSave(session, "do not overwrite a changed provider source");
            TestPublicationProvider.setBehavior(testContext, key, "deny-write", true);
            try {
                session.publish(PublishMode.FAST);
                fail("The provider must deny the first publication attempt.");
            } catch (TagLibPermissionException expected) {
                assertEquals(TagSessionState.PUBLISH_FAILED_RETRYABLE, session.getState());
            }

            TestPublicationProvider.setBehavior(testContext, key, "deny-write", false);
            byte[] externalBytes = buildWaveFile(0x59);
            // A size change remains observable when provider-backed descriptors expose
            // coarse timestamps or unstable inode identity for same-size external rewrites.
            externalBytes = java.util.Arrays.copyOf(externalBytes, externalBytes.length + 1);
            externalBytes[externalBytes.length - 1] = (byte) 0xA5;
            assertEquals("The external edit must change the captured source size.",
                    originalBytes.length + 1, externalBytes.length);
            TestPublicationProvider.writeFixture(testContext, key, false, externalBytes);
            try {
                session.publish(PublishMode.FAST);
                fail("A source changed after the permission failure must not be overwritten.");
            } catch (TagLibSourceChangedException expected) {
                assertNotNull(expected.getMessage());
                assertEquals("A non-retryable later failure must clear the previous retryable state.",
                        TagSessionState.SAVED, session.getState());
                assertArrayEquals(externalBytes, TestPublicationProvider.readBacking(testContext, key));
            }
        }
    }

    @Test
    public void providerReadOnlyDescriptorIsRejectedBeforeDestinationMutation() throws Exception {
        String key = newProviderKey();
        byte[] original = createProviderWaveFile(key, 0x61);
        TestPublicationProvider.setBehavior(testContext, key, "read-only-destination", true);
        Uri uri = TestPublicationProvider.uri("readonly", key);

        try (TagSession session = TagLib.open(targetContext, uri)) {
            editAndSave(session, "read-only provider descriptor");
            try {
                session.publish(PublishMode.FAST);
                fail("A read-only provider descriptor must fail preflight.");
            } catch (TagLibPublishException expected) {
                assertFalse(expected.getDestinationMayBeModified());
                assertEquals(TagLibPublishException.Reason.PROVIDER_REJECTED, expected.getReason());
                assertEquals(TagSessionState.PUBLISH_FAILED_RETRYABLE, session.getState());
            }
            assertArrayEquals(original, TestPublicationProvider.readBacking(testContext, key));
        }
    }

    @Test
    public void differentContentUrisForTheSameBackingResourceDetectConcurrentPublication()
            throws Exception {
        String key = newProviderKey();
        createProviderWaveFile(key, 0x71);
        Uri firstUri = TestPublicationProvider.uri("alias-one", key);
        Uri secondUri = TestPublicationProvider.uri("alias-two", key);

        try (TagSession first = TagLib.open(targetContext, firstUri);
             TagSession second = TagLib.open(targetContext, secondUri)) {
            editAndSave(first, "first content URI writer");
            editAndSave(second, "stale content URI writer");
            TagPublicationResult firstResult = first.publish(PublishMode.VERIFIED);
            assertTrue(firstResult.isVerified());
            byte[] firstPublishedBytes = TestPublicationProvider.readBacking(testContext, key);

            try {
                second.publish(PublishMode.FAST);
                fail("Two URI aliases for one backing inode must detect the first publication.");
            } catch (TagLibSourceChangedException expected) {
                assertNotNull(expected.getMessage());
            }

            assertArrayEquals(firstPublishedBytes,
                    TestPublicationProvider.readBacking(testContext, key));
        }
    }

    @Test
    public void orphanRecoveryRemovesUnlockedReservedFilesAndPreservesUnrelatedFiles()
            throws Exception {
        File source = createWaveFile("taglib-orphan-recovery");
        File workDirectory = workingDirectory();
        assertTrue(workDirectory.isDirectory() || workDirectory.mkdirs());

        File orphan = new File(workDirectory, "working-" + UUID.randomUUID() + ".tmp");
        File unrelated = new File(workDirectory, "working-not-a-reserved-id.tmp");
        writeBytes(orphan, new byte[] {1, 2, 3});
        writeBytes(unrelated, new byte[] {4, 5, 6});
        temporaryFiles.add(orphan);
        temporaryFiles.add(unrelated);

        try (TagSession ignored = TagLib.open(targetContext, source)) {
            assertFalse("An unlocked reserved Working Copy orphan must be recovered.", orphan.exists());
            assertTrue("Recovery must leave unrelated filenames untouched.", unrelated.isFile());
        }
    }

    @Test
    public void orphanRecoveryDoesNotRemoveAnActiveWorkingCopyLock() throws Exception {
        File source = createWaveFile("taglib-active-working-copy");
        File workDirectory = workingDirectory();

        try (TagSession active = TagLib.open(targetContext, source)) {
            File[] activeCopies = workingCopyFiles(workDirectory);
            assertEquals(1, activeCopies.length);
            File activeCopy = activeCopies[0];

            try (TagSession second = TagLib.open(targetContext, source)) {
                assertTrue("A live session's locked Working Copy must survive another recovery scan.",
                        activeCopy.isFile());
            }
            assertTrue(activeCopy.isFile());
        }
    }

    private void editAndSave(TagSession session, String title) throws Exception {
        assertTrue(session.writeTransaction(transaction -> {
            transaction.setWavInfoField("INAM", title);
            return Unit.INSTANCE;
        }).getSaved());
        assertEquals(TagSessionState.SAVED, session.getState());
    }

    private File createWaveFile(String prefix) throws IOException {
        File file = File.createTempFile(prefix, ".wav", targetContext.getCacheDir());
        writeWaveFile(file, 0x00);
        temporaryFiles.add(file);
        return file;
    }

    private byte[] createProviderWaveFile(String key, int dataValue) throws IOException {
        byte[] bytes = buildWaveFile(dataValue);
        TestPublicationProvider.writeFixture(testContext, key, false, bytes);
        return bytes;
    }

    private String newProviderKey() {
        String key = "publication_" + UUID.randomUUID().toString().replace('-', '_');
        providerKeys.add(key);
        return key;
    }

    private File workingDirectory() {
        return new File(new File(targetContext.getNoBackupFilesDir(), "taglib-android"), "work");
    }

    private static File[] workingCopyFiles(File directory) {
        File[] files = directory.listFiles((parent, name) ->
                name.startsWith("working-") && name.endsWith(".tmp"));
        return files == null ? new File[0] : files;
    }

    private static void assertNoPublicationTemporaryFiles(File directory) {
        File[] files = directory.listFiles((parent, name) ->
                name.startsWith(".taglib-publish-") && name.endsWith(".tmp"));
        assertNotNull(files);
        assertEquals("A successful local publication must not leave a temporary entry.", 0, files.length);
    }

    private static void writeWaveFile(File file, int dataValue) throws IOException {
        writeBytes(file, buildWaveFile(dataValue));
    }

    private static byte[] buildWaveFile(int dataValue) throws IOException {
        ByteArrayOutputStream body = new ByteArrayOutputStream();
        body.write("WAVE".getBytes(StandardCharsets.US_ASCII));

        ByteBuffer format = ByteBuffer.allocate(16).order(ByteOrder.LITTLE_ENDIAN);
        format.putShort((short) 1);
        format.putShort((short) 2);
        format.putInt(44100);
        format.putInt(176400);
        format.putShort((short) 4);
        format.putShort((short) 16);
        writeChunk(body, "fmt ", format.array());
        byte[] audio = new byte[8192];
        java.util.Arrays.fill(audio, (byte) dataValue);
        writeChunk(body, "data", audio);

        byte[] riffBody = body.toByteArray();
        ByteArrayOutputStream fileBytes = new ByteArrayOutputStream(riffBody.length + 8);
        fileBytes.write("RIFF".getBytes(StandardCharsets.US_ASCII));
        writeLittleEndianInt(fileBytes, riffBody.length);
        fileBytes.write(riffBody);
        return fileBytes.toByteArray();
    }

    private static void writeChunk(ByteArrayOutputStream output, String id, byte[] payload)
            throws IOException {
        output.write(id.getBytes(StandardCharsets.US_ASCII));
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

    private static void writeBytes(File file, byte[] bytes) throws IOException {
        try (FileOutputStream output = new FileOutputStream(file)) {
            output.write(bytes);
            output.getFD().sync();
        }
    }

    private static byte[] readFile(File file) throws IOException {
        try (InputStream input = new FileInputStream(file)) {
            return readAll(input);
        }
    }

    private static byte[] readAll(InputStream input) throws IOException {
        ByteArrayOutputStream output = new ByteArrayOutputStream();
        byte[] buffer = new byte[4096];
        int count;
        while ((count = input.read(buffer)) != -1) {
            output.write(buffer, 0, count);
        }
        return output.toByteArray();
    }

    private static void deleteQuietly(File file) {
        if (file != null && file.exists()) {
            File[] children = file.listFiles();
            if (children != null) {
                for (File child : children) {
                    deleteQuietly(child);
                }
            }
            // Temporary test data is owned by this instrumentation suite.
            file.delete();
        }
    }
}
