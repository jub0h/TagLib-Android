package io.github.jub0h.taglib.android.publication;

import android.app.Activity;
import android.os.Bundle;
import java.io.IOException;

/** Completes the test provider's recoverable publication-permission flow. */
public final class TestPublicationPermissionActivity extends Activity {

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
        String backingKey = getIntent().getStringExtra("backing");
        try {
            TestPublicationProvider.setBehavior(
                    this,
                    backingKey,
                    "recoverable-write",
                    false
            );
            setResult(RESULT_OK);
        } catch (IOException failure) {
            setResult(RESULT_CANCELED);
            throw new IllegalStateException("Unable to restore the test provider write permission.", failure);
        } finally {
            finish();
        }
    }
}
