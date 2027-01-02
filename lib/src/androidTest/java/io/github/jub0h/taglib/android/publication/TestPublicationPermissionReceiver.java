package io.github.jub0h.taglib.android.publication;

import android.content.BroadcastReceiver;
import android.content.Context;
import android.content.Intent;
import java.io.IOException;

/** Applies the test provider's recoverable publication approval when its action is sent. */
public final class TestPublicationPermissionReceiver extends BroadcastReceiver {

    @Override
    public void onReceive(Context context, Intent intent) {
        String backingKey = intent.getStringExtra("backing");
        try {
            TestPublicationProvider.setBehavior(
                    context,
                    backingKey,
                    "recoverable-write",
                    false
            );
        } catch (IOException failure) {
            throw new IllegalStateException(
                    "Unable to restore the test provider write permission.", failure
            );
        }
    }
}
