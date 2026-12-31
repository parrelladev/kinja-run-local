package local.kinja;

import android.content.Context;
import android.media.AudioAttributes;
import android.media.SoundPool;
import java.io.File;
import java.io.FileOutputStream;
import java.io.IOException;
import java.io.InputStream;

/** Sound of the Celestial special (assets/ui/energy.wav), kept decoded so it starts with the tap. */
final class SpecialSound {
    private static SoundPool pool;
    private static volatile int sound;  // 0 until decoded

    private SpecialSound() {}

    static synchronized void load(Context context) {
        if (pool != null) return;
        pool = new SoundPool.Builder().setMaxStreams(1).setAudioAttributes(new AudioAttributes.Builder()
            .setUsage(AudioAttributes.USAGE_GAME).setContentType(AudioAttributes.CONTENT_TYPE_SONIFICATION).build()).build();
        final SoundPool target = pool;
        target.setOnLoadCompleteListener((p, id, status) -> {
            if (status == 0) sound = id;
            else android.util.Log.e("KinjaOffline", "Special sound not decoded: " + status);
        });
        final Context app = context.getApplicationContext();
        new Thread(() -> {
            // The APK stores added assets compressed, and SoundPool needs a plain file.
            File file = new File(app.getCacheDir(), "energy.wav");
            try (InputStream in = app.getAssets().open("ui/energy.wav"); FileOutputStream out = new FileOutputStream(file)) {
                byte[] buffer = new byte[8192];
                for (int n; (n = in.read(buffer)) > 0; ) out.write(buffer, 0, n);
            } catch (IOException e) {
                android.util.Log.e("KinjaOffline", "Special sound unavailable", e);
                return;
            }
            target.load(file.getAbsolutePath(), 1);
        }, "kinja-special-sound").start();
    }

    static void play(float volume) {
        final SoundPool target = pool;
        final int id = sound;
        int stream = target != null && id != 0 ? target.play(id, volume, volume, 1, 0, 1f) : 0;
        android.util.Log.i("KinjaOffline", "Special sound volume=" + volume + (stream != 0 ? " played" : " not played"));
    }
}
