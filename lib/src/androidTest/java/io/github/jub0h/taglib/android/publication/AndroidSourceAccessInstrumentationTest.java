package io.github.jub0h.taglib.android.publication;

import android.annotation.TargetApi;
import android.content.ContentResolver;
import android.content.ContentValues;
import android.content.Context;
import android.content.Intent;
import android.content.IntentSender;
import android.net.Uri;
import android.os.Build;
import android.os.Environment;
import android.os.ParcelFileDescriptor;
import android.provider.DocumentsContract;
import android.provider.MediaStore;
import androidx.test.ext.junit.runners.AndroidJUnit4;
import androidx.test.platform.app.InstrumentationRegistry;
import io.github.jub0h.taglib.android.TagLib;
import io.github.jub0h.taglib.android.TagLibException;
import io.github.jub0h.taglib.android.TagLibSourceChangedException;
import io.github.jub0h.taglib.android.TagSession;
import java.io.File;
import java.io.FileOutputStream;
import java.io.IOException;
import java.io.OutputStream;
import java.nio.ByteBuffer;
import java.nio.ByteOrder;
import java.util.Collections;
import java.util.UUID;
import org.junit.After;
import org.junit.Before;
import org.junit.Test;
import org.junit.runner.RunWith;
import static org.junit.Assert.assertNotNull;
import static org.junit.Assert.assertTrue;
import static org.junit.Assert.fail;
import static org.junit.Assume.assumeTrue;

/** Exercises public source access across local files, Android providers, SAF, and MediaStore. */
@RunWith(AndroidJUnit4.class)
public final class AndroidSourceAccessInstrumentationTest {

    private Context targetContext;
    private Context testContext;
    private File sourceFile;
    private File documentsFixture;
    private Uri mediaStoreUri;
    private String contentProviderKey;

    @Before
    public void setUp() throws Exception {
        targetContext = InstrumentationRegistry.getInstrumentation().getTargetContext();
        testContext = InstrumentationRegistry.getInstrumentation().getContext();
        sourceFile = createWaveFile(targetContext.getCacheDir());
    }

    @After
    public void tearDown() throws Exception {
        if (sourceFile != null && sourceFile.exists() && !sourceFile.delete()) {
            throw new IOException("Unable to remove the local source fixture.");
        }
        if (documentsFixture != null) {
            TestDocumentsProvider.clearFixture(testContext);
        }
        if (contentProviderKey != null) {
            TestPublicationProvider.clearBacking(testContext, contentProviderKey);
        }
        if (mediaStoreUri != null) {
            targetContext.getContentResolver().delete(mediaStoreUri, null, null);
        }
    }

    @Test
    public void localFileAndFilesystemPathOverloadsOpenAudioSources() throws Exception {
        try (TagSession fileSession = TagLib.open(sourceFile)) {
            assertReadable(fileSession);
        }

        try (TagSession pathSession = TagLib.open(sourceFile.getAbsolutePath())) {
            assertReadable(pathSession);
        }
    }

    @Test
    public void contextBackedFilePathAndFileUriOverloadsOpenAudioSources() throws Exception {
        try (TagSession fileSession = TagLib.open(targetContext, sourceFile)) {
            assertReadable(fileSession);
        }

        try (TagSession pathSession = TagLib.open(
                targetContext,
                sourceFile.getAbsolutePath()
        )) {
            assertReadable(pathSession);
        }

        try (TagSession uriSession = TagLib.open(targetContext, Uri.fromFile(sourceFile))) {
            assertReadable(uriSession);
        }
    }

    @Test
    public void callerOwnedParcelDescriptorCanCloseAfterSessionCreation() throws Exception {
        ParcelFileDescriptor descriptor = ParcelFileDescriptor.open(
                sourceFile,
                ParcelFileDescriptor.MODE_READ_ONLY
        );
        TagSession session = null;
        try {
            session = TagLib.open(descriptor);
            descriptor.close();
            assertReadable(session);
        } finally {
            if (session != null) {
                session.close();
            }
            descriptor.close();
        }
    }

    @Test
    public void contentProviderUriCanBeOpenedAsAnAudioSource() throws Exception {
        contentProviderKey = "source-" + UUID.randomUUID().toString().replace("-", "");
        TestPublicationProvider.writeFixture(
                testContext,
                contentProviderKey,
                false,
                readFile(sourceFile)
        );

        Uri uri = TestPublicationProvider.uri("source", contentProviderKey);
        try (TagSession session = TagLib.open(targetContext, uri)) {
            assertReadable(session);
        }
    }

    @Test
    public void documentsProviderUriCanBeOpenedThroughTheSafContract() throws Exception {
        documentsFixture = TestDocumentsProvider.writeFixture(
                testContext,
                readFile(sourceFile)
        );
        Uri documentUri = TestDocumentsProvider.documentUri();

        assertTrue("The provider URI must be recognized as a SAF document URI.",
                DocumentsContract.isDocumentUri(targetContext, documentUri));
        int uriPermissionFlags = Intent.FLAG_GRANT_READ_URI_PERMISSION
                | Intent.FLAG_GRANT_WRITE_URI_PERMISSION;
        testContext.grantUriPermission(
                targetContext.getPackageName(),
                documentUri,
                uriPermissionFlags
        );
        try {
            try (TagSession session = TagLib.open(targetContext, documentUri)) {
                assertReadable(session);
            }
        } finally {
            testContext.revokeUriPermission(documentUri, uriPermissionFlags);
        }
    }

    @Test
    public void mediaStoreAudioItemCanBeOpenedAndWriteRequestCreatedOnModernAndroid()
            throws Exception {
        assumeTrue("MediaStore RELATIVE_PATH requires Android 10 or newer.",
                Build.VERSION.SDK_INT >= Build.VERSION_CODES.Q);

        mediaStoreUri = Api29.insertAudioItem(targetContext, readFile(sourceFile));
        assertMediaStoreItemReadable(targetContext, mediaStoreUri);

        assumeTrue("MediaStore write requests require Android 11 or newer.",
                Build.VERSION.SDK_INT >= Build.VERSION_CODES.R);
        IntentSender sender = Api30.createWriteRequest(targetContext, mediaStoreUri);
        assertNotNull("A valid MediaStore item must produce a write-permission sender.", sender);
    }


    @Test
    public void mediaStoreWriteRequestsAreRejectedBeforeAndroid11() throws Exception {
        assumeTrue("This API-guard test only applies before Android 11.",
                Build.VERSION.SDK_INT < Build.VERSION_CODES.R);
        try {
            TagLib.requestWritePermission(targetContext, Collections.<Uri>emptyList());
            fail("MediaStore write requests must be rejected below Android 11.");
        } catch (UnsupportedOperationException expected) {
            assertNotNull(expected.getMessage());
        }
    }

    private static void assertMediaStoreItemReadable(Context context, Uri uri)
            throws Exception {
        final int maximumAttempts = 20;
        final long retryDelayMillis = 100L;
        TagLibSourceChangedException lastSourceChange = null;

        // MediaProvider can still update backing-file metadata around the IS_PENDING
        // publication transition. Keep the library's source-version validation strict,
        // and retry this fixture read until the published item remains stable.
        for (int attempt = 0; attempt < maximumAttempts; attempt++) {
            try (TagSession session = TagLib.open(context, uri)) {
                assertReadable(session);
                return;
            } catch (TagLibSourceChangedException sourceChanged) {
                lastSourceChange = sourceChanged;
                if (attempt + 1 < maximumAttempts) {
                    Thread.sleep(retryDelayMillis);
                }
            }
        }

        throw new AssertionError(
                "The published MediaStore item did not remain stable long enough to read.",
                lastSourceChange
        );
    }

    private static void assertReadable(TagSession session) throws TagLibException {
        assertNotNull(session.getFormatInfo());
        assertNotNull(session.getAudioProperties());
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

        File file = File.createTempFile("taglib-android-source-", ".wav", directory);
        try (FileOutputStream output = new FileOutputStream(file)) {
            output.write(header.array());
            output.write(new byte[dataBytes]);
        }
        return file;
    }

    private static byte[] readFile(File file) throws IOException {
        long length = file.length();
        if (length > Integer.MAX_VALUE) {
            throw new IOException("The source fixture is unexpectedly large.");
        }
        byte[] contents = new byte[(int) length];
        try (java.io.FileInputStream input = new java.io.FileInputStream(file)) {
            int offset = 0;
            while (offset < contents.length) {
                int count = input.read(contents, offset, contents.length - offset);
                if (count < 0) {
                    throw new IOException("The source fixture was truncated while reading.");
                }
                offset += count;
            }
            if (input.read() != -1) {
                throw new IOException("The source fixture changed while reading.");
            }
        }
        return contents;
    }

    @TargetApi(Build.VERSION_CODES.Q)
    private static final class Api29 {
        private static Uri insertAudioItem(Context context, byte[] contents) throws IOException {
            ContentResolver resolver = context.getContentResolver();
            ContentValues values = new ContentValues();
            values.put(MediaStore.MediaColumns.DISPLAY_NAME,
                    "taglib-android-" + UUID.randomUUID() + ".wav");
            values.put(MediaStore.MediaColumns.MIME_TYPE, "audio/wav");
            values.put(
                    MediaStore.MediaColumns.RELATIVE_PATH,
                    Environment.DIRECTORY_MUSIC + "/TagLib-Android-Instrumentation"
            );
            values.put(MediaStore.MediaColumns.IS_PENDING, 1);

            Uri uri = resolver.insert(MediaStore.Audio.Media.EXTERNAL_CONTENT_URI, values);
            if (uri == null) {
                throw new IOException("MediaStore did not create the audio test item.");
            }

            boolean completed = false;
            try {
                try (OutputStream output = resolver.openOutputStream(uri, "w")) {
                    if (output == null) {
                        throw new IOException("MediaStore did not open the audio test item.");
                    }
                    output.write(contents);
                }

                ContentValues published = new ContentValues();
                published.put(MediaStore.MediaColumns.IS_PENDING, 0);
                if (resolver.update(uri, published, null, null) != 1) {
                    throw new IOException("MediaStore did not publish the audio test item.");
                }
                completed = true;
                return uri;
            } finally {
                if (!completed) {
                    resolver.delete(uri, null, null);
                }
            }
        }
    }

    @TargetApi(Build.VERSION_CODES.R)
    private static final class Api30 {
        private static IntentSender createWriteRequest(Context context, Uri uri) throws Exception {
            return TagLib.requestWritePermission(context, Collections.singletonList(uri));
        }
    }
}
