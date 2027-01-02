package io.github.jub0h.taglib.android.publication;

import android.annotation.TargetApi;
import android.app.PendingIntent;
import android.app.RecoverableSecurityException;
import android.app.RemoteAction;
import android.content.ContentProvider;
import android.content.ContentValues;
import android.content.Context;
import android.content.Intent;
import android.database.Cursor;
import android.graphics.drawable.Icon;
import android.net.Uri;
import android.os.Build;
import android.os.ParcelFileDescriptor;
import java.io.ByteArrayOutputStream;
import java.io.File;
import java.io.FileNotFoundException;
import java.io.IOException;
import java.io.InputStream;
import java.io.OutputStream;

/** Test-only regular-file provider with controllable publication and read-back behavior. */
public final class TestPublicationProvider extends ContentProvider {

    public static final String AUTHORITY = "io.github.jub0h.taglib.android.testpublication";
    private static final String ROOT_DIRECTORY = "taglib-publication-provider";
    private static final String SET_BEHAVIOR = "setBehavior";
    private static final String CLEAR_BACKING = "clearBacking";
    private static final String CONTROL_PATH = "control";

    public static Uri uri(String alias, String backingKey) {
        return new Uri.Builder()
                .scheme("content")
                .authority(AUTHORITY)
                .appendPath(alias)
                .appendQueryParameter("backing", backingKey)
                .build();
    }

    public static void writeFixture(
            Context context,
            String backingKey,
            boolean mismatch,
            byte[] contents
    ) throws IOException {
        Uri fixtureUri = uri(mismatch ? "mismatch-fixture" : "source-fixture", backingKey)
                .buildUpon()
                .appendQueryParameter("fixture", mismatch ? "mismatch" : "source")
                .build();
        try (OutputStream output = context.getContentResolver().openOutputStream(fixtureUri, "wt")) {
            if (output == null) {
                throw new IOException("The test provider did not open a fixture output stream.");
            }
            output.write(contents);
        }
    }

    public static byte[] readBacking(Context context, String backingKey) throws IOException {
        try (InputStream input = context.getContentResolver().openInputStream(uri("inspect", backingKey))) {
            if (input == null) {
                throw new IOException("The test provider did not open a backing input stream.");
            }
            ByteArrayOutputStream output = new ByteArrayOutputStream();
            byte[] buffer = new byte[4096];
            int count;
            while ((count = input.read(buffer)) != -1) {
                output.write(buffer, 0, count);
            }
            return output.toByteArray();
        }
    }

    public static void setBehavior(
            Context context,
            String backingKey,
            String behavior,
            boolean enabled
    ) throws IOException {
        // ContentResolver.call(String, ...) is unavailable on the API 24 test device.
        // Use the long-standing ContentProvider CRUD contract for test controls.
        ContentValues values = new ContentValues();
        values.put("behavior", safeKey(behavior));
        values.put("enabled", enabled);
        int updated = context.getContentResolver().update(
                uri(CONTROL_PATH, backingKey), values, SET_BEHAVIOR, null
        );
        if (updated != 1) {
            throw new IOException("The test provider could not update its behavior marker.");
        }
    }

    public static void clearBacking(Context context, String backingKey) throws IOException {
        int deleted = context.getContentResolver().delete(
                uri(CONTROL_PATH, backingKey), CLEAR_BACKING, null
        );
        if (deleted != 1) {
            throw new IOException("The test provider could not clear its backing files.");
        }
    }

    private static File rootDirectory(Context context) {
        return new File(context.getCacheDir(), ROOT_DIRECTORY);
    }

    private static File backingFile(Context context, String backingKey) {
        return new File(rootDirectory(context), safeKey(backingKey) + ".wav");
    }

    private static File mismatchFile(Context context, String backingKey) {
        return new File(rootDirectory(context), safeKey(backingKey) + ".mismatch");
    }

    private static File markerFile(Context context, String backingKey, String behavior) {
        return new File(
                rootDirectory(context),
                safeKey(backingKey) + "." + safeKey(behavior)
        );
    }

    private static String safeKey(String value) {
        if (value == null || !value.matches("[A-Za-z0-9_-]{1,80}")) {
            throw new IllegalArgumentException("Invalid publication-provider test key.");
        }
        return value;
    }

    @Override
    public boolean onCreate() {
        return true;
    }

    @Override
    public Cursor query(
            Uri uri,
            String[] projection,
            String selection,
            String[] selectionArgs,
            String sortOrder
    ) {
        return null;
    }

    @Override
    public String getType(Uri uri) {
        return "audio/wav";
    }

    @Override
    public Uri insert(Uri uri, ContentValues values) {
        return null;
    }

    @Override
    public int delete(Uri uri, String selection, String[] selectionArgs) {
        Context context = getContext();
        if (context == null || !isControlUri(uri) || !CLEAR_BACKING.equals(selection)) {
            return 0;
        }
        try {
            String backingKey = safeKey(uri.getQueryParameter("backing"));
            boolean success = deleteFile(backingFile(context, backingKey))
                    && deleteFile(mismatchFile(context, backingKey));
            for (String behavior : new String[] {
                    "deny-write", "recoverable-write", "read-only-destination",
                    "readback-unavailable", "readback-mismatch", "write-opened"
            }) {
                success &= deleteFile(markerFile(context, backingKey, behavior));
            }
            return success ? 1 : 0;
        } catch (IOException | IllegalArgumentException failure) {
            return 0;
        }
    }

    @Override
    public int update(
            Uri uri,
            ContentValues values,
            String selection,
            String[] selectionArgs
    ) {
        Context context = getContext();
        if (context == null || !isControlUri(uri) || !SET_BEHAVIOR.equals(selection)
                || values == null) {
            return 0;
        }
        try {
            String backingKey = safeKey(uri.getQueryParameter("backing"));
            String behavior = safeKey(values.getAsString("behavior"));
            Boolean enabled = values.getAsBoolean("enabled");
            if (enabled == null) {
                return 0;
            }
            File marker = markerFile(context, backingKey, behavior);
            if (enabled) {
                File parent = marker.getParentFile();
                if (parent == null || (!parent.isDirectory() && !parent.mkdirs())) {
                    return 0;
                }
                if (!marker.exists() && !marker.createNewFile()) {
                    return 0;
                }
            } else if (marker.exists() && !marker.delete()) {
                return 0;
            }
            return 1;
        } catch (IOException | IllegalArgumentException failure) {
            return 0;
        }
    }

    private static boolean isControlUri(Uri uri) {
        return uri != null
                && uri.getPathSegments().size() == 1
                && CONTROL_PATH.equals(uri.getLastPathSegment());
    }

    private static boolean deleteFile(File file) {
        return !file.exists() || file.delete();
    }

    @Override
    public ParcelFileDescriptor openFile(Uri uri, String mode) throws FileNotFoundException {
        final Context context = getContext();
        if (context == null) {
            throw new FileNotFoundException("The test provider is not attached to a context.");
        }
        final String backingKey;
        try {
            backingKey = safeKey(uri.getQueryParameter("backing"));
        } catch (IllegalArgumentException failure) {
            throw new FileNotFoundException(failure.getMessage());
        }

        if ("wt".equals(mode) || "w".equals(mode)) {
            String fixture = uri.getQueryParameter("fixture");
            File output = "mismatch".equals(fixture)
                    ? mismatchFile(context, backingKey)
                    : backingFile(context, backingKey);
            File parent = output.getParentFile();
            if (parent == null || (!parent.isDirectory() && !parent.mkdirs())) {
                throw new FileNotFoundException("Unable to create the test fixture directory.");
            }
            return ParcelFileDescriptor.open(
                    output,
                    ParcelFileDescriptor.MODE_WRITE_ONLY
                            | ParcelFileDescriptor.MODE_CREATE
                            | ParcelFileDescriptor.MODE_TRUNCATE
            );
        }

        final File backing = backingFile(context, backingKey);
        if (!backing.isFile()) {
            throw new FileNotFoundException("The requested test backing file does not exist.");
        }

        if (mode.contains("w")) {
            if (markerFile(context, backingKey, "recoverable-write").exists()) {
                if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.Q) {
                    Api29.throwRecoverableWritePermission(context, backingKey);
                }
                throw new SecurityException("Recoverable write permission requires Android 10.");
            }
            if (markerFile(context, backingKey, "deny-write").exists()) {
                throw new SecurityException("The test provider denied write access.");
            }
            markWriteOpened(context, backingKey);
            if (markerFile(context, backingKey, "read-only-destination").exists()) {
                return ParcelFileDescriptor.open(backing, ParcelFileDescriptor.MODE_READ_ONLY);
            }
            return ParcelFileDescriptor.open(backing, ParcelFileDescriptor.MODE_READ_WRITE);
        }

        if (mode.equals("r") && consumeWriteOpened(context, backingKey)) {
            if (markerFile(context, backingKey, "readback-unavailable").exists()) {
                throw new FileNotFoundException("The test provider disabled post-publication read-back.");
            }
            if (markerFile(context, backingKey, "readback-mismatch").exists()) {
                File mismatch = mismatchFile(context, backingKey);
                if (!mismatch.isFile()) {
                    throw new FileNotFoundException("The read-back mismatch fixture is missing.");
                }
                return ParcelFileDescriptor.open(mismatch, ParcelFileDescriptor.MODE_READ_ONLY);
            }
        }

        if (!mode.equals("r")) {
            throw new FileNotFoundException("Unsupported test provider open mode: " + mode);
        }
        return ParcelFileDescriptor.open(backing, ParcelFileDescriptor.MODE_READ_ONLY);
    }

    private static final class Api29 {
        @TargetApi(Build.VERSION_CODES.Q)
        private static void throwRecoverableWritePermission(Context context, String backingKey) {
            Intent approvalIntent = new Intent(context, TestPublicationPermissionReceiver.class)
                    .putExtra("backing", backingKey);
            PendingIntent actionIntent = PendingIntent.getBroadcast(
                    context,
                    backingKey.hashCode() & 0x7fffffff,
                    approvalIntent,
                    PendingIntent.FLAG_UPDATE_CURRENT | PendingIntent.FLAG_IMMUTABLE
            );
            RemoteAction action = new RemoteAction(
                    Icon.createWithResource(context, android.R.drawable.ic_menu_manage),
                    "Approve write",
                    "Approve write permission",
                    actionIntent
            );
            throw new RecoverableSecurityException(
                    new SecurityException("The content provider requires user approval."),
                    "Approve access to publish this file.",
                    action
            );
        }
    }

    private static void markWriteOpened(Context context, String backingKey)
            throws FileNotFoundException {
        File marker = markerFile(context, backingKey, "write-opened");
        try {
            File parent = marker.getParentFile();
            if (parent == null || (!parent.isDirectory() && !parent.mkdirs())) {
                throw new IOException("Unable to create the marker directory.");
            }
            if (!marker.exists() && !marker.createNewFile()) {
                throw new IOException("Unable to create the write-open marker.");
            }
        } catch (IOException failure) {
            FileNotFoundException translated = new FileNotFoundException(
                    "Unable to record the test publication descriptor open."
            );
            translated.initCause(failure);
            throw translated;
        }
    }

    private static boolean consumeWriteOpened(Context context, String backingKey) {
        File marker = markerFile(context, backingKey, "write-opened");
        if (!marker.exists()) {
            return false;
        }
        // Only the first read after a write-open is treated as publication read-back.
        marker.delete();
        return true;
    }
}
