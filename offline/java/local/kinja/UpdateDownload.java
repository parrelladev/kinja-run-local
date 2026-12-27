package local.kinja;

import android.app.Activity;
import android.app.AlertDialog;
import android.app.DownloadManager;
import android.content.BroadcastReceiver;
import android.content.Context;
import android.content.Intent;
import android.content.IntentFilter;
import android.content.SharedPreferences;
import android.content.pm.PackageInfo;
import android.content.pm.PackageManager;
import android.content.pm.Signature;
import android.database.Cursor;
import android.net.Uri;
import android.os.Handler;
import android.os.Looper;
import android.util.Log;
import android.widget.Toast;
import java.io.File;
import java.io.FileInputStream;
import java.io.InputStream;
import java.security.MessageDigest;
import java.util.Arrays;
import java.util.HashSet;
import java.util.Locale;
import org.json.JSONArray;
import org.json.JSONObject;

/**
 * The notice of a new version: download it with Android's own download manager, read what is new on GitHub, or later.
 * The player installs it, by touching the notification of the download or in this notice at the next start; nothing is
 * installed by itself. A file that is not this game, with this signature, is thrown away.
 */
final class UpdateDownload {
    private static final String TAG = "KinjaOffline", APK_TYPE = "application/vnd.android.package-archive";
    private static final String ID = "download_id", VERSION = "download_tag", DIGEST = "download_digest", CHECKED = "download_checked";
    private static boolean listening;

    /** A published version. apk is null when the release has no APK attached. */
    static final class Release {
        final String tag, page, apk, digest;
        final long size;
        Release(String tag, String page, String apk, long size, String digest) {
            this.tag = tag; this.page = page; this.apk = apk; this.size = size; this.digest = digest;
        }
    }

    static Release read(String json, String tag, String page, String prefix) {
        try {
            final JSONArray files = new JSONObject(json).optJSONArray("assets");
            for (int i = 0; files != null && i < files.length(); i++) {
                final JSONObject f = files.getJSONObject(i);
                final String url = f.optString("browser_download_url"), digest = f.optString("digest");
                if (url.startsWith(prefix + "releases/download/") && url.toLowerCase(Locale.ROOT).endsWith(".apk"))
                    return new Release(tag, page, url, f.optLong("size"), digest.startsWith("sha256:") ? digest.substring(7) : "");
            }
        } catch (org.json.JSONException ignored) {}  // the notice still leads to GitHub
        return new Release(tag, page, null, 0, "");
    }

    /** At the start: forgets the file of a version that is already installed, and waits for one still on the way. */
    static void resume(Activity activity, int installed) {
        final SharedPreferences p = prefs(activity);
        final long id = p.getLong(ID, -1);
        if (id < 0) return;
        if (OfflineActivity.parseReleaseVersionCode(p.getString(VERSION, "")) <= installed) forget(activity);
        else if (state(activity) == DownloadManager.STATUS_RUNNING) listen(activity);
        else if (state(activity) == DownloadManager.STATUS_SUCCESSFUL && !p.getBoolean(CHECKED, false)) check(activity);
    }

    static void offer(Activity a, Release r, String current, Runnable later) {
        final boolean mine = r.tag.equals(prefs(a).getString(VERSION, ""));
        final int state = mine ? state(a) : 0;
        if (state == DownloadManager.STATUS_RUNNING) { toast(a, BackupText.UPDATE_STARTED); return; }
        final boolean ready = state == DownloadManager.STATUS_SUCCESSFUL && prefs(a).getBoolean(CHECKED, false);
        final AlertDialog.Builder b = new AlertDialog.Builder(a).setTitle(BackupText.t(BackupText.UPDATE_TITLE))
            .setMessage(String.format(BackupText.t(BackupText.UPDATE_TEXT), r.tag, current))
            .setNegativeButton(BackupText.t(BackupText.UPDATE_LATER), (d, w) -> later.run()).setOnCancelListener(d -> later.run());
        if (r.apk == null) b.setPositiveButton(BackupText.t(BackupText.UPDATE_OPEN), (d, w) -> open(a, r.page));
        else {
            b.setNeutralButton(BackupText.t(BackupText.UPDATE_NEWS), (d, w) -> open(a, r.page));
            if (ready) b.setPositiveButton(BackupText.t(BackupText.UPDATE_INSTALL), (d, w) -> { if (!install(a)) open(a, r.page); });
            else b.setPositiveButton(String.format(BackupText.t(BackupText.UPDATE_GET), (r.size + 500000) / 1000000 + " MB"), (d, w) -> { if (!start(a, r)) open(a, r.page); });
        }
        b.show();
    }

    private static boolean start(Activity a, Release r) {
        try {
            forget(a);
            final DownloadManager.Request q = new DownloadManager.Request(Uri.parse(r.apk)).setTitle("Kinja Run Offline " + r.tag).setMimeType(APK_TYPE)
                .setNotificationVisibility(DownloadManager.Request.VISIBILITY_VISIBLE_NOTIFY_COMPLETED)
                .setDestinationInExternalFilesDir(a, "update", "kinja-run-offline-" + r.tag.replaceAll("[^A-Za-z0-9._-]", "") + ".apk");
            final long id = manager(a).enqueue(q);
            prefs(a).edit().putLong(ID, id).putString(VERSION, r.tag).putString(DIGEST, r.digest).putBoolean(CHECKED, false).apply();
            listen(a);
            toast(a, BackupText.UPDATE_STARTED);
            Log.i(TAG, "Update download started: " + r.tag);
            return true;
        } catch (RuntimeException e) {  // no download manager, no storage
            Log.w(TAG, "Update download refused", e);
            return false;
        }
    }

    private static void listen(Activity a) {
        if (listening) return;
        listening = true;
        final Context app = a.getApplicationContext();
        final BroadcastReceiver done = new BroadcastReceiver() {
            @Override public void onReceive(Context c, Intent i) {
                if (i.getLongExtra(DownloadManager.EXTRA_DOWNLOAD_ID, -2) != prefs(app).getLong(ID, -1)) return;
                app.unregisterReceiver(this);
                listening = false;
                check(app);
            }
        };
        final IntentFilter filter = new IntentFilter(DownloadManager.ACTION_DOWNLOAD_COMPLETE);
        if (android.os.Build.VERSION.SDK_INT >= 33) app.registerReceiver(done, filter, Context.RECEIVER_EXPORTED);
        else app.registerReceiver(done, filter);
    }

    /** Is the file this game, whole and signed with the key of the installed one? Android checks the key again. */
    private static void check(Context c) {
        final Context app = c.getApplicationContext();
        new Thread(() -> {
            final boolean good = state(app) == DownloadManager.STATUS_SUCCESSFUL && ours(app, file(app));
            Log.i(TAG, "Update download " + (good ? "ready" : "discarded"));
            if (good) prefs(app).edit().putBoolean(CHECKED, true).apply(); else forget(app);
            new Handler(Looper.getMainLooper()).post(() -> toast(app, good ? BackupText.UPDATE_READY : BackupText.UPDATE_FAILED));
        }, "update-check").start();
    }

    @SuppressWarnings("deprecation")  // the replacements need Android 9
    private static boolean ours(Context c, File apk) {
        if (apk == null || !apk.isFile()) return false;
        try {
            final PackageManager m = c.getPackageManager();
            final PackageInfo it = m.getPackageArchiveInfo(apk.getPath(), PackageManager.GET_SIGNATURES);
            final PackageInfo me = m.getPackageInfo(c.getPackageName(), PackageManager.GET_SIGNATURES);
            if (it == null || !me.packageName.equals(it.packageName)) { Log.w(TAG, "Update: another package"); return false; }
            // Some Androids do not read the signature of a file; then the digest and the installer answer for it.
            if (it.signatures != null && it.signatures.length > 0
                && !new HashSet<Signature>(Arrays.asList(me.signatures)).equals(new HashSet<Signature>(Arrays.asList(it.signatures)))) { Log.w(TAG, "Update: another key"); return false; }
            final String wanted = prefs(c).getString(DIGEST, "");
            if (wanted.isEmpty()) return true;
            final MessageDigest sum = MessageDigest.getInstance("SHA-256");
            final byte[] part = new byte[1 << 17];
            try (InputStream in = new FileInputStream(apk)) { for (int n; (n = in.read(part)) > 0; ) sum.update(part, 0, n); }
            final StringBuilder got = new StringBuilder();
            for (byte b : sum.digest()) got.append(String.format("%02x", b));
            return got.toString().equalsIgnoreCase(wanted);
        } catch (Exception e) { Log.w(TAG, "Update not checked", e); return false; }
    }

    private static boolean install(Activity a) {
        try {
            final Uri u = manager(a).getUriForDownloadedFile(prefs(a).getLong(ID, -1));
            if (u == null) return false;
            a.startActivity(new Intent(Intent.ACTION_VIEW).setDataAndType(u, APK_TYPE).addFlags(Intent.FLAG_GRANT_READ_URI_PERMISSION | Intent.FLAG_ACTIVITY_NEW_TASK));
            return true;
        } catch (RuntimeException e) { Log.w(TAG, "Installer not opened", e); return false; }
    }

    private static void open(Activity a, String page) {
        try { a.startActivity(new Intent(Intent.ACTION_VIEW, Uri.parse(page))); } catch (RuntimeException ignored) {}
    }

    /** STATUS_SUCCESSFUL, STATUS_RUNNING (waiting and paused included) or 0. */
    private static int state(Context c) {
        try (Cursor q = manager(c).query(new DownloadManager.Query().setFilterById(prefs(c).getLong(ID, -1)))) {
            if (q == null || !q.moveToFirst()) return 0;
            final int s = q.getInt(q.getColumnIndexOrThrow(DownloadManager.COLUMN_STATUS));
            if (s == DownloadManager.STATUS_FAILED) return 0;
            if (s != DownloadManager.STATUS_SUCCESSFUL) return DownloadManager.STATUS_RUNNING;
            return file(c) == null ? 0 : s;
        } catch (RuntimeException e) { return 0; }
    }

    private static File file(Context c) {
        final File[] all = folder(c) == null ? null : folder(c).listFiles();
        return all == null || all.length != 1 ? null : all[0];
    }

    private static File folder(Context c) { return c.getExternalFilesDir("update"); }

    private static void forget(Context c) {
        final long id = prefs(c).getLong(ID, -1);
        try { if (id >= 0) manager(c).remove(id); } catch (RuntimeException ignored) {}
        final File[] all = folder(c) == null ? null : folder(c).listFiles();
        if (all != null) for (File f : all) f.delete();
        prefs(c).edit().remove(ID).remove(VERSION).remove(DIGEST).remove(CHECKED).apply();
    }

    private static DownloadManager manager(Context c) {
        final DownloadManager m = (DownloadManager) c.getSystemService(Context.DOWNLOAD_SERVICE);
        if (m == null) throw new IllegalStateException("no download manager");
        return m;
    }

    private static SharedPreferences prefs(Context c) { return c.getSharedPreferences("kinja_update", Context.MODE_PRIVATE); }

    private static void toast(Context c, int text) { Toast.makeText(c, BackupText.t(text), Toast.LENGTH_LONG).show(); }

    private UpdateDownload() {}
}
