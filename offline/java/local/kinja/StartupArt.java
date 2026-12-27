package local.kinja;

import android.app.Activity;
import android.graphics.Bitmap;
import android.graphics.BitmapFactory;
import android.graphics.Canvas;
import android.graphics.Matrix;
import android.graphics.Paint;
import android.os.Build;
import android.os.Handler;
import android.os.Looper;
import android.os.SystemClock;
import android.util.Log;
import android.view.PixelCopy;
import android.view.SurfaceView;
import android.view.View;
import android.view.ViewGroup;
import android.widget.FrameLayout;
import java.io.InputStream;

/**
 * The picture of the loading screen while the engine is still starting, when the screen was black. It stands exactly
 * where the game will draw the same picture, and leaves as soon as the game shows it: it never covers the loading bar.
 * No picture in the package (ui/loading.jpg), or anything unexpected: the start is the original one.
 */
final class StartupArt {
    private static final String TAG = "KinjaOffline";
    // The place of the picture in the loading scene: tools/assets/make_loading_image.py (HANG, SHAPE).
    private static final float HANG_SCREEN = 0.74f, HANG_UNITS = 621f, WIDE = 722f, TALL = 1925f, SHAPE_W = 1080f, SHAPE_H = 2835f;
    private static final int LOOK_MS = 100, LIMIT_MS = 25000, AFTER_LOGIN_MS = 1500, W = 72, H = 128, CELL = 8, ALIKE = 12;
    private static StartupArt now;

    private final Handler main = new Handler(Looper.getMainLooper());
    private final long start = SystemClock.uptimeMillis();
    private final Paint paint = new Paint(Paint.FILTER_BITMAP_FLAG);
    private final Matrix place = new Matrix();
    private Bitmap art;
    private View view;
    private SurfaceView game;
    private boolean gone;
    private int copy = -1, difference = -1;  // last look, for the log

    /** First thing of onCreate: the file is read on another thread while the engine loads. */
    static void read(Activity activity) {
        final StartupArt a = now = new StartupArt();
        final android.content.res.AssetManager files = activity.getAssets();
        new Thread(() -> {
            Bitmap b = null;
            try (InputStream in = files.open("ui/loading.jpg")) { b = BitmapFactory.decodeStream(in); }
            catch (Exception | OutOfMemoryError ignored) {}
            final Bitmap ready = b;
            a.main.post(() -> a.ready(ready));
        }, "startup-art").start();
    }

    /** After super.onCreate, when the view of the engine exists. */
    static void show(Activity activity) {
        final StartupArt a = now;
        final ViewGroup content = activity.findViewById(android.R.id.content);
        if (a == null || content == null || a.gone) return;
        a.game = surface(content);
        if (a.game == null) { leave("no surface"); return; }
        a.view = new View(activity) {
            private boolean told;
            @Override protected void onDraw(Canvas canvas) {
                if (a.art == null) return;
                a.put(getWidth(), getHeight());
                canvas.drawBitmap(a.art, a.place, a.paint);
                if (!told) { told = true; Log.i(TAG, "Startup art on screen after " + (SystemClock.uptimeMillis() - a.start) + " ms"); }
            }
        };
        // The whole screen from the start, as the engine does later: otherwise the picture would jump by the bars of Android.
        final ViewGroup all = (ViewGroup) activity.getWindow().getDecorView();
        if (Build.VERSION.SDK_INT >= 28) {
            final android.view.WindowManager.LayoutParams p = activity.getWindow().getAttributes();
            p.layoutInDisplayCutoutMode = android.view.WindowManager.LayoutParams.LAYOUT_IN_DISPLAY_CUTOUT_MODE_SHORT_EDGES;
            activity.getWindow().setAttributes(p);
        }
        all.setSystemUiVisibility(View.SYSTEM_UI_FLAG_LAYOUT_STABLE | View.SYSTEM_UI_FLAG_LAYOUT_HIDE_NAVIGATION | View.SYSTEM_UI_FLAG_LAYOUT_FULLSCREEN
            | View.SYSTEM_UI_FLAG_HIDE_NAVIGATION | View.SYSTEM_UI_FLAG_FULLSCREEN | View.SYSTEM_UI_FLAG_IMMERSIVE_STICKY);
        all.addView(a.view, new FrameLayout.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.MATCH_PARENT));
        a.main.postDelayed(() -> { if (now == a) leave("time limit"); }, LIMIT_MS);
    }

    /** The picture of the game may still be appearing: wait for it a little, and no more. */
    static void loginDone() {
        final StartupArt a = now;
        if (a != null) a.main.postDelayed(() -> { if (now == a) leave("login done"); }, AFTER_LOGIN_MS);
    }

    /** A page opens or the login failed: whatever happened, the picture is not needed any more. */
    static void leave(String why) {
        final StartupArt a = now;
        if (a == null) return;
        if (Looper.myLooper() != Looper.getMainLooper()) { a.main.post(() -> { if (now == a) leave(why); }); return; }
        now = null;
        a.gone = true;
        a.main.removeCallbacksAndMessages(null);
        final String sizes = a.view == null || a.game == null ? "" : ", " + a.view.getWidth() + "x" + a.view.getHeight() + " over " + a.game.getWidth() + "x" + a.game.getHeight();
        if (a.view != null && a.view.getParent() instanceof ViewGroup) ((ViewGroup) a.view.getParent()).removeView(a.view);
        a.view = null;
        a.art = null;
        Log.i(TAG, "Startup art left after " + (SystemClock.uptimeMillis() - a.start) + " ms: " + why + " (copy " + a.copy + ", difference " + a.difference + sizes + ")");
    }

    private void ready(Bitmap b) {
        if (gone) return;
        if (b == null) { leave("no picture"); return; }
        art = b;
        if (view != null) view.invalidate();
        if (Build.VERSION.SDK_INT >= 24) main.postDelayed(this::look, LOOK_MS);
    }

    private void put(int w, int h) {
        final float unit = w / 720f, across = WIDE * unit / SHAPE_W, down = TALL * unit / SHAPE_H;  // the game stretches it a little
        final float zoom = SHAPE_W / art.getWidth(), high = art.getHeight() * zoom;
        final float top = h - (HANG_SCREEN * h + HANG_UNITS * unit) + (SHAPE_H - high) / 2 * down;
        place.setScale(zoom * across, zoom * down);
        place.postTranslate((w - WIDE * unit) / 2, top);
    }

    /** Is the game showing the picture already? Compares the upper part, where it writes nothing. */
    private void look() {
        if (gone) return;
        try {
            if (view != null && view.getWidth() > 0 && game.getHolder().getSurface().isValid()) {
                final Bitmap seen = Bitmap.createBitmap(W, H, Bitmap.Config.ARGB_8888);
                seen.setHasAlpha(false);  // the game changes the alpha of the screen while its picture appears
                PixelCopy.request(game, seen, result -> {
                    if (gone) return;
                    copy = result;
                    if (result == PixelCopy.SUCCESS && alike(seen)) leave("the game shows it");
                    else main.postDelayed(this::look, LOOK_MS);
                }, main);
                return;
            }
        } catch (RuntimeException ignored) {}  // the surface went away in between
        main.postDelayed(this::look, LOOK_MS);
    }

    private boolean alike(Bitmap seen) {
        final Bitmap mine = Bitmap.createBitmap(W, H, Bitmap.Config.ARGB_8888);
        final Canvas canvas = new Canvas(mine);
        put(view.getWidth(), view.getHeight());
        canvas.scale((float) W / view.getWidth(), (float) H / view.getHeight());
        canvas.drawBitmap(art, place, paint);
        final int rows = H * 6 / 10 / CELL, columns = W / CELL;
        final int[] a = new int[W * H], b = new int[W * H];
        seen.getPixels(a, 0, W, 0, 0, W, H);
        mine.getPixels(b, 0, W, 0, 0, W, H);
        long apart = 0;
        for (int r = 0; r < rows; r++) for (int c = 0; c < columns; c++) for (int shift = 0; shift <= 16; shift += 8) {
            int sum = 0;
            for (int y = 0; y < CELL; y++) for (int x = 0; x < CELL; x++) {
                final int i = (r * CELL + y) * W + c * CELL + x;
                sum += (a[i] >> shift & 255) - (b[i] >> shift & 255);
            }
            apart += Math.abs(sum) / (CELL * CELL);
        }
        difference = (int) (apart / (rows * columns * 3));
        return difference < ALIKE;
    }

    private static SurfaceView surface(View v) {
        if (v instanceof SurfaceView) return (SurfaceView) v;
        if (v instanceof ViewGroup) for (int i = 0; i < ((ViewGroup) v).getChildCount(); i++) {
            final SurfaceView found = surface(((ViewGroup) v).getChildAt(i));
            if (found != null) return found;
        }
        return null;
    }
}
