package io.github.jub0h.taglib.android.publication;

import android.content.Context;
import android.database.Cursor;
import android.database.MatrixCursor;
import android.net.Uri;
import android.os.CancellationSignal;
import android.os.ParcelFileDescriptor;
import android.provider.DocumentsContract;
import android.provider.DocumentsProvider;
import java.io.File;
import java.io.FileNotFoundException;
import java.io.FileOutputStream;
import java.io.IOException;

/** Test-only DocumentsProvider that exposes one regular audio document. */
public final class TestDocumentsProvider extends DocumentsProvider {

    public static final String AUTHORITY = "io.github.jub0h.taglib.android.testdocuments";
    private static final String ROOT_ID = "taglib-test-root";
    private static final String DOCUMENT_ID = "taglib-test-audio";
    private static final String FIXTURE_DIRECTORY = "taglib-android-test-documents";
    private static final String FIXTURE_NAME = "source.wav";

    private static final String[] ROOT_COLUMNS = {
            DocumentsContract.Root.COLUMN_ROOT_ID,
            DocumentsContract.Root.COLUMN_FLAGS,
            DocumentsContract.Root.COLUMN_TITLE,
            DocumentsContract.Root.COLUMN_DOCUMENT_ID,
            DocumentsContract.Root.COLUMN_MIME_TYPES,
            DocumentsContract.Root.COLUMN_AVAILABLE_BYTES
    };

    private static final String[] DOCUMENT_COLUMNS = {
            DocumentsContract.Document.COLUMN_DOCUMENT_ID,
            DocumentsContract.Document.COLUMN_DISPLAY_NAME,
            DocumentsContract.Document.COLUMN_MIME_TYPE,
            DocumentsContract.Document.COLUMN_FLAGS,
            DocumentsContract.Document.COLUMN_SIZE,
            DocumentsContract.Document.COLUMN_LAST_MODIFIED
    };

    public static Uri documentUri() {
        return DocumentsContract.buildDocumentUri(AUTHORITY, DOCUMENT_ID);
    }

    public static File writeFixture(Context context, byte[] contents) throws IOException {
        File file = fixtureFile(context);
        File parent = file.getParentFile();
        if (parent == null || (!parent.isDirectory() && !parent.mkdirs())) {
            throw new IOException("Unable to create the test DocumentsProvider directory.");
        }
        try (FileOutputStream output = new FileOutputStream(file, false)) {
            output.write(contents);
        }
        return file;
    }

    public static void clearFixture(Context context) {
        File file = fixtureFile(context);
        if (file.exists() && !file.delete()) {
            throw new IllegalStateException("Unable to remove the test DocumentsProvider fixture.");
        }
        File parent = file.getParentFile();
        if (parent != null) {
            parent.delete();
        }
    }

    private static File fixtureFile(Context context) {
        return new File(new File(context.getCacheDir(), FIXTURE_DIRECTORY), FIXTURE_NAME);
    }

    @Override
    public boolean onCreate() {
        return true;
    }

    @Override
    public Cursor queryRoots(String[] projection) {
        String[] columns = projection == null ? ROOT_COLUMNS : projection;
        MatrixCursor cursor = new MatrixCursor(columns, 1);
        Object[] row = new Object[columns.length];
        for (int index = 0; index < columns.length; index++) {
            String column = columns[index];
            if (DocumentsContract.Root.COLUMN_ROOT_ID.equals(column)) {
                row[index] = ROOT_ID;
            } else if (DocumentsContract.Root.COLUMN_FLAGS.equals(column)) {
                row[index] = 0;
            } else if (DocumentsContract.Root.COLUMN_TITLE.equals(column)) {
                row[index] = "TagLib Android test documents";
            } else if (DocumentsContract.Root.COLUMN_DOCUMENT_ID.equals(column)) {
                row[index] = ROOT_ID;
            } else if (DocumentsContract.Root.COLUMN_MIME_TYPES.equals(column)) {
                row[index] = "audio/*";
            } else if (DocumentsContract.Root.COLUMN_AVAILABLE_BYTES.equals(column)) {
                row[index] = 1024L * 1024L;
            }
        }
        cursor.addRow(row);
        return cursor;
    }

    @Override
    public Cursor queryDocument(String documentId, String[] projection)
            throws FileNotFoundException {
        requireDocument(documentId);
        File file = requireFixture();
        String[] columns = projection == null ? DOCUMENT_COLUMNS : projection;
        MatrixCursor cursor = new MatrixCursor(columns, 1);
        cursor.addRow(documentRow(columns, file));
        return cursor;
    }

    @Override
    public Cursor queryChildDocuments(
            String parentDocumentId,
            String[] projection,
            String sortOrder
    ) throws FileNotFoundException {
        if (!ROOT_ID.equals(parentDocumentId)) {
            requireDocument(parentDocumentId);
            return new MatrixCursor(projection == null ? DOCUMENT_COLUMNS : projection);
        }

        File file = requireFixture();
        String[] columns = projection == null ? DOCUMENT_COLUMNS : projection;
        MatrixCursor cursor = new MatrixCursor(columns, 1);
        cursor.addRow(documentRow(columns, file));
        return cursor;
    }

    @Override
    public ParcelFileDescriptor openDocument(
            String documentId,
            String mode,
            CancellationSignal signal
    ) throws FileNotFoundException {
        requireDocument(documentId);
        File file = requireFixture();
        if ("r".equals(mode)) {
            return ParcelFileDescriptor.open(file, ParcelFileDescriptor.MODE_READ_ONLY);
        }
        if ("rw".equals(mode)) {
            return ParcelFileDescriptor.open(file, ParcelFileDescriptor.MODE_READ_WRITE);
        }
        throw new FileNotFoundException("Unsupported test document mode: " + mode);
    }

    private static Object[] documentRow(String[] columns, File file) {
        Object[] row = new Object[columns.length];
        for (int index = 0; index < columns.length; index++) {
            String column = columns[index];
            if (DocumentsContract.Document.COLUMN_DOCUMENT_ID.equals(column)) {
                row[index] = DOCUMENT_ID;
            } else if (DocumentsContract.Document.COLUMN_DISPLAY_NAME.equals(column)) {
                row[index] = FIXTURE_NAME;
            } else if (DocumentsContract.Document.COLUMN_MIME_TYPE.equals(column)) {
                row[index] = "audio/wav";
            } else if (DocumentsContract.Document.COLUMN_FLAGS.equals(column)) {
                row[index] = DocumentsContract.Document.FLAG_SUPPORTS_WRITE;
            } else if (DocumentsContract.Document.COLUMN_SIZE.equals(column)) {
                row[index] = file.length();
            } else if (DocumentsContract.Document.COLUMN_LAST_MODIFIED.equals(column)) {
                row[index] = file.lastModified();
            }
        }
        return row;
    }

    private static void requireDocument(String documentId) throws FileNotFoundException {
        if (!DOCUMENT_ID.equals(documentId)) {
            throw new FileNotFoundException("Unknown test document: " + documentId);
        }
    }

    private File requireFixture() throws FileNotFoundException {
        Context context = getContext();
        if (context == null) {
            throw new FileNotFoundException("The test DocumentsProvider is not attached.");
        }
        File file = fixtureFile(context);
        if (!file.isFile()) {
            throw new FileNotFoundException("The test DocumentsProvider fixture is missing.");
        }
        return file;
    }
}
