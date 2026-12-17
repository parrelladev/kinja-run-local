package local.kinja;

import android.content.res.AssetManager;
import android.os.Bundle;
import android.app.AlertDialog;
import android.content.Intent;
import android.net.Uri;
import android.os.ParcelFileDescriptor;
import android.provider.DocumentsContract;
import android.system.Os;
import android.system.OsConstants;
import android.graphics.Bitmap;
import android.graphics.BitmapFactory;
import android.view.Gravity;
import android.view.View;
import android.view.ViewGroup;
import android.webkit.JavascriptInterface;
import android.webkit.WebResourceRequest;
import android.webkit.WebSettings;
import android.webkit.WebView;
import android.webkit.WebViewClient;
import android.widget.FrameLayout;
import android.widget.ImageView;
import java.io.*;
import java.net.HttpURLConnection;
import java.net.URL;
import java.nio.charset.StandardCharsets;
import java.util.regex.Matcher;
import java.util.regex.Pattern;
import com.unity3d.player.UnityPlayerActivity;

/** Launcher subclass retaining all original Unity lifecycle behavior. */
public final class OfflineActivity extends UnityPlayerActivity {
    private static final int CURRENT_VERSION_CODE = 20304; // 2.3.4
    private static final String CURRENT_DISPLAY_VERSION = "2.3.4";
    private static final String GITHUB_LATEST_RELEASE_API = "https://api.github.com/repos/parrelladev/kinja-run-local/releases/latest";
    private static final String GITHUB_RELEASE_PREFIX = "https://github.com/parrelladev/kinja-run-local/";
    private static final long UPDATE_CHECK_INTERVAL_MS = 12L * 60L * 60L * 1000L;
    private static boolean updateCheckStarted;
    private static volatile String latestReleaseTag;
    private static volatile String latestReleaseUrl;
    private static AssetManager assetManager;
    private static OfflineActivity current;
    private static boolean processBootChecked;
    private static volatile boolean nativeBackupVisible;
    private static volatile boolean overlayVisible;
    private static volatile String activeOverlayMode = "";
    private WebView overlayWebView;
    private ImageView tabIconView;
    private ImageView splashView;
    private Bitmap splashBitmap;
    private Runnable splashTimeoutRunnable;
    private Bitmap cupIconBitmap, shopIconBitmap;
    private String pendingOverlayState;
    private String loadedOverlayUrl;
    private boolean overlayPageLoaded;
    private Runnable pendingHideRunnable;
    private BackupStore backups;
    private byte[] snapshot, exporting;
    private String snapshotError;
    private volatile boolean importQueued, busy;
    private static final int EXPORT = 4811, IMPORT = 4812;

    static {
        System.loadLibrary("kinjaoffline");
    }

    private static native void configure(String filesDirectory, AssetManager manager);
    private static native void closeBackupWindow() throws IOException;
    private static native String handleChallengesAction(int action, int arg);

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        current = this;
        BackupText.set(getSharedPreferences("kinja_backup", MODE_PRIVATE).getInt("language", -1));
        String notice = null;
        try {
        backups = new BackupStore(getFilesDir(), new BackupStore.Disk() {
            public void syncDirectory(File dir) throws IOException {
                java.io.FileDescriptor fd = null;
                try { fd = Os.open(dir.getAbsolutePath(), OsConstants.O_RDONLY, 0); Os.fsync(fd); }
                catch (Exception e) { throw new IOException("Não foi possível confirmar a gravação local.", e); }
                finally { if (fd != null) try { Os.close(fd); } catch (Exception ignored) {} }
            }
            public void point(String name) {} // fault injection exists only in host fixtures
            public void rename(File from,File to) throws IOException {
                try { Os.rename(from.getAbsolutePath(),to.getAbsolutePath()); }
                catch(Exception e){throw new IOException("Não foi possível substituir o progresso com segurança.",e);}
            }
        });
        if(!processBootChecked){notice = backups.boot();processBootChecked=true;}
        }
        catch (IOException e) {
            // Fail closed: do not start the bridge or Unity on an uncertain save.
            android.widget.Toast.makeText(this,BackupText.t(BackupText.BACKUP)+": "+BackupText.error(e.getMessage())+" "+BackupText.t(BackupText.BOOT_BLOCKED),android.widget.Toast.LENGTH_LONG).show();
            android.os.Process.killProcess(android.os.Process.myPid());
            throw new IllegalStateException("Backup recovery blocked Unity startup",e);
        }
        assetManager = getAssets();
        configure(getFilesDir().getAbsolutePath(), assetManager);
        super.onCreate(savedInstanceState);
        showStartupSplash();
        if (notice != null) message(BackupText.t(BackupText.NOTICE_TITLE), BackupText.error(notice));
        if (!updateCheckStarted) {
            updateCheckStarted = true;
            checkGithubUpdateAsync();
        }
    }

    /** Called by native NGUI actions on UnityMain; the snapshot cannot interleave game writes. */
    public static synchronized void backupAction(String payload) {
        OfflineActivity a=current;if(a==null || payload==null || payload.length()<2)return;
        int action=payload.charAt(0)-'0';
        if(action==5){
            // Current game language (ConfigTool.CurrentLanguageIndex) for these dialogs; kept for the next boot.
            try{int language=Integer.parseInt(payload.substring(2).trim());BackupText.set(language);
                a.getSharedPreferences("kinja_backup",MODE_PRIVATE).edit().putInt("language",language).apply();}catch(NumberFormatException ignored){}
            return;
        }
        if(action==0 || action==1){nativeBackupVisible=action==1;return;}
        if(action==4){a.message(BackupText.t(BackupText.UNAVAILABLE),payload.substring(2));return;}
        if(a.busy || a.importQueued)return;
        a.busy=true;
        if(action==2){
            try{
                a.snapshot=BackupStore.encode(BackupStore.snapshot(new File(a.getFilesDir(),"offline_save"),payload.substring(2)));
                a.snapshotError=null;a.runOnUiThread(()->a.startExport());
            }catch(IOException e){a.busy=false;a.message(BackupText.t(BackupText.EXPORT_FAILED),BackupText.error(e.getMessage()));}
        }else if(action==3)a.runOnUiThread(()->a.startImport());
        else a.busy=false;
    }
    private boolean queueOnUnityThread(Runnable task) {
        try {
            java.lang.reflect.Field field = UnityPlayerActivity.class.getDeclaredField("mUnityPlayer");
            field.setAccessible(true);
            Object player = field.get(this);
            java.lang.reflect.Method queue = player.getClass().getDeclaredMethod("queueGLThreadEvent", Runnable.class);
            queue.setAccessible(true);
            queue.invoke(player, task);
            return true;
        } catch (Exception ignored) {
            return false;
        }
    }

    private void closeNativeBackup(){
        if (!queueOnUnityThread(()->{try{closeBackupWindow();}catch(IOException e){message(BackupText.t(BackupText.BACKUP),BackupText.error(e.getMessage()));}})) {
            message(BackupText.t(BackupText.BACKUP),BackupText.t(BackupText.CLOSE_HINT));
        }
    }

    public static void dismissSplash() {
        OfflineActivity a = current;
        if (a == null || a.isFinishing() || a.isDestroyed()) return;
        a.runOnUiThread(a::hideSplashUi);
    }

    private void showStartupSplash() {
        try {
            ViewGroup content = findViewById(android.R.id.content);
            if (content == null || splashView != null) return;
            Bitmap bmp;
            try (InputStream is = getAssets().open("ui/splash_offline.jpg")) {
                bmp = BitmapFactory.decodeStream(is);
            }
            if (bmp == null) return;
            ImageView iv = new ImageView(this);
            iv.setImageBitmap(bmp);
            iv.setScaleType(ImageView.ScaleType.CENTER_CROP);
            iv.setBackgroundColor(0xFF0A1A3A);
            iv.setClickable(true);
            iv.setFocusable(true);
            iv.setElevation(200f);
            content.addView(iv, new FrameLayout.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.MATCH_PARENT));
            iv.bringToFront();
            splashView = iv;
            splashBitmap = bmp;
            splashTimeoutRunnable = this::hideSplashUi;
            iv.postDelayed(splashTimeoutRunnable, 12000);
        } catch (Exception ignored) {}
    }

    private void scheduleSplashFallbackDismiss(long delayMs) {
        if (splashView == null) return;
        if (splashTimeoutRunnable != null) splashView.removeCallbacks(splashTimeoutRunnable);
        splashTimeoutRunnable = this::hideSplashUi;
        splashView.postDelayed(splashTimeoutRunnable, delayMs);
    }

    private void hideSplashUi() {
        final ImageView iv = splashView;
        if (iv == null) return;
        splashView = null;
        if (splashTimeoutRunnable != null) {
            iv.removeCallbacks(splashTimeoutRunnable);
            splashTimeoutRunnable = null;
        }
        final Bitmap bmp = splashBitmap;
        splashBitmap = null;
        iv.animate().alpha(0f).setDuration(300).withEndAction(() -> {
            try {
                ViewGroup parent = (ViewGroup) iv.getParent();
                if (parent != null) parent.removeView(iv);
            } catch (Exception ignored) {}
            iv.setImageDrawable(null);
            if (bmp != null && !bmp.isRecycled()) bmp.recycle();
        }).start();
    }

    /** Unified single-WebView overlay serving Challenges, Shop, and Backup HTML screens. */
    public static void openOverlay(String mode, String stateJson, int bottomMarginPx, int unityScreenW, int unityScreenH,
                                   int iconX, int iconY, int iconW, int iconH) {
        OfflineActivity a = current;
        if (a == null || a.isFinishing() || a.isDestroyed()) return;
        a.runOnUiThread(() -> a.showOverlayUi(mode, stateJson, bottomMarginPx, unityScreenW, unityScreenH, iconX, iconY, iconW, iconH));
    }

    public static void closeOverlay(boolean animated) {
        OfflineActivity a = current;
        if (a == null || a.isFinishing() || a.isDestroyed()) return;
        a.runOnUiThread(() -> a.closeOverlayUi(animated));
    }

    public static void pushOverlayState(String stateJson) {
        OfflineActivity a = current;
        if (a == null || a.isFinishing() || a.isDestroyed() || stateJson == null) return;
        a.runOnUiThread(() -> a.evalOverlayStateUi(stateJson));
    }

    private Bitmap loadTabIconBitmap(String mode) {
        if ("shop".equals(mode)) {
            if (shopIconBitmap == null) {
                try (InputStream is = getAssets().open("ui/icon_shop.png")) { shopIconBitmap = BitmapFactory.decodeStream(is); }
                catch (Exception ignored) {}
            }
            return shopIconBitmap;
        }
        if ("challenges".equals(mode)) {
            if (cupIconBitmap == null) {
                try (InputStream is = getAssets().open("ui/icon_challenges.png")) { cupIconBitmap = BitmapFactory.decodeStream(is); }
                catch (Exception ignored) {}
            }
            return cupIconBitmap;
        }
        return null;
    }

    private String enrichBackupStateJson(String stateJson) {
        if (stateJson == null || latestReleaseTag == null || latestReleaseUrl == null) return stateJson;
        int end = stateJson.lastIndexOf('}');
        if (end < 0) return stateJson;
        String escTag = latestReleaseTag.replace("\\", "\\\\").replace("\"", "\\\"");
        String escUrl = latestReleaseUrl.replace("\\", "\\\\").replace("\"", "\\\"");
        return stateJson.substring(0, end) + ",\"hasUpdate\":true,\"updateTag\":\"" + escTag + "\",\"updateUrl\":\"" + escUrl + "\"}";
    }

    private void showOverlayUi(String mode, String stateJson, int bottomMarginPx, int unityScreenW, int unityScreenH,
                               int iconX, int iconY, int iconW, int iconH) {
        if (mode == null) mode = "challenges";
        boolean instantEnter = false;
        if ("shop_instant".equals(mode)) {
            mode = "shop";
            instantEnter = true;
        }
        String targetUrl;
        if ("shop".equals(mode)) targetUrl = "file:///android_asset/ui/shop.html";
        else if ("backup".equals(mode)) targetUrl = "file:///android_asset/ui/backup.html";
        else if ("settings".equals(mode)) targetUrl = "file:///android_asset/ui/settings.html";
        else targetUrl = "file:///android_asset/ui/challenges.html";

        String finalJson = "backup".equals(mode) ? enrichBackupStateJson(stateJson) : stateJson;
        pendingOverlayState = finalJson;
        ViewGroup content = findViewById(android.R.id.content);
        int viewW = (content != null) ? content.getWidth() : 0;
        int viewH = (content != null) ? content.getHeight() : 0;
        float scaleX = (unityScreenW > 0 && viewW > 0) ? ((float) viewW / unityScreenW) : 1f;
        float scaleY = (unityScreenH > 0 && viewH > 0) ? ((float) viewH / unityScreenH) : 1f;
        int safeMargin = ("backup".equals(mode) || "settings".equals(mode)) ? 0 : Math.max(0, Math.round(bottomMarginPx * scaleY));
        boolean wasVisible = overlayVisible && mode.equals(activeOverlayMode);
        activeOverlayMode = mode;
        overlayVisible = true;
        if (overlayWebView != null && pendingHideRunnable != null) {
            overlayWebView.removeCallbacks(pendingHideRunnable);
            pendingHideRunnable = null;
        }
        if (overlayWebView == null) {
            WebView wv = new WebView(this);
            wv.setBackgroundColor(0x00000000);
            WebSettings ws = wv.getSettings();
            ws.setJavaScriptEnabled(true);
            ws.setDomStorageEnabled(false);
            ws.setAllowFileAccess(true);
            ws.setAllowContentAccess(false);
            ws.setBlockNetworkLoads(true);
            wv.addJavascriptInterface(new OverlayJsBridge(), "KinjaBridge");
            wv.setWebViewClient(new WebViewClient() {
                @Override public boolean shouldOverrideUrlLoading(WebView view, WebResourceRequest request) {
                    return true;
                }
                @Override public void onPageFinished(WebView view, String url) {
                    overlayPageLoaded = true;
                    if (pendingOverlayState != null) evalOverlayStateUi(pendingOverlayState);
                    if (overlayVisible) {
                        view.evaluateJavascript("if(window.KinjaUI&&window.KinjaUI.enter){window.KinjaUI.enter();}", null);
                    }
                }
            });
            if (content == null) return;
            FrameLayout.LayoutParams lp = new FrameLayout.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.MATCH_PARENT);
            lp.bottomMargin = safeMargin;
            content.addView(wv, lp);
            overlayWebView = wv;
            loadedOverlayUrl = targetUrl;
            overlayPageLoaded = false;
            wv.loadUrl(targetUrl);
        } else {
            ViewGroup.LayoutParams raw = overlayWebView.getLayoutParams();
            if (raw instanceof FrameLayout.LayoutParams) {
                FrameLayout.LayoutParams lp = (FrameLayout.LayoutParams) raw;
                if (lp.bottomMargin != safeMargin) {
                    lp.bottomMargin = safeMargin;
                    overlayWebView.setLayoutParams(lp);
                }
            }
            overlayWebView.onResume();
            overlayWebView.setTranslationX(0f);
            overlayWebView.setAlpha(1f);
            overlayWebView.setVisibility(View.VISIBLE);
            overlayWebView.bringToFront();
            if (!targetUrl.equals(loadedOverlayUrl)) {
                loadedOverlayUrl = targetUrl;
                overlayPageLoaded = false;
                overlayWebView.loadUrl(targetUrl);
            } else if (overlayPageLoaded) {
                if (pendingOverlayState != null) evalOverlayStateUi(pendingOverlayState);
                if (instantEnter) {
                    overlayWebView.evaluateJavascript("if(window.KinjaUI&&window.KinjaUI.enterInstant){window.KinjaUI.enterInstant();}", null);
                } else if (!wasVisible) {
                    overlayWebView.evaluateJavascript("if(window.KinjaUI&&window.KinjaUI.enter){window.KinjaUI.enter();}", null);
                }
            }
        }
        // Floating non-clickable active tab icon above the WebView with FIT_CENTER (zero distortion).
        Bitmap iconBmp = loadTabIconBitmap(mode);
        if (content != null && iconBmp != null && iconW > 0 && iconH > 0) {
            int fx = Math.round(iconX * scaleX);
            int fy = Math.round(iconY * scaleY);
            int fw = Math.round(iconW * scaleX);
            int fh = Math.round(iconH * scaleY);
            if (tabIconView == null) {
                ImageView iv = new ImageView(this);
                iv.setImageBitmap(iconBmp);
                iv.setScaleType(ImageView.ScaleType.FIT_CENTER);
                iv.setClickable(false);
                iv.setFocusable(false);
                iv.setElevation(100f);
                FrameLayout.LayoutParams ilp = new FrameLayout.LayoutParams(fw, fh, Gravity.TOP | Gravity.START);
                ilp.leftMargin = fx;
                ilp.topMargin = fy;
                content.addView(iv, ilp);
                tabIconView = iv;
            } else {
                tabIconView.setImageBitmap(iconBmp);
                tabIconView.setScaleType(ImageView.ScaleType.FIT_CENTER);
                FrameLayout.LayoutParams ilp = (FrameLayout.LayoutParams) tabIconView.getLayoutParams();
                if (ilp.leftMargin != fx || ilp.topMargin != fy || ilp.width != fw || ilp.height != fh) {
                    ilp.leftMargin = fx; ilp.topMargin = fy; ilp.width = fw; ilp.height = fh;
                    tabIconView.setLayoutParams(ilp);
                }
                tabIconView.setVisibility(View.VISIBLE);
                tabIconView.bringToFront();
            }
        } else if (tabIconView != null) {
            tabIconView.setVisibility(View.GONE);
        }
    }

    private void closeOverlayUi(boolean animated) {
        if (!overlayVisible && (overlayWebView == null || overlayWebView.getVisibility() != View.VISIBLE)) {
            return;
        }
        overlayVisible = false;
        activeOverlayMode = "";
        if (tabIconView != null) {
            tabIconView.setVisibility(View.GONE);
        }
        if (overlayWebView == null) return;
        final WebView wv = overlayWebView;
        if (pendingHideRunnable != null) {
            wv.removeCallbacks(pendingHideRunnable);
            pendingHideRunnable = null;
        }
        if (!animated || !overlayPageLoaded) {
            wv.setVisibility(View.GONE);
            wv.onPause();
            return;
        }
        wv.evaluateJavascript("if(window.KinjaUI&&window.KinjaUI.leave){window.KinjaUI.leave();}", null);
        pendingHideRunnable = () -> {
            pendingHideRunnable = null;
            if (!overlayVisible && wv == overlayWebView) {
                wv.setVisibility(View.GONE);
                wv.onPause();
            }
        };
        wv.postDelayed(pendingHideRunnable, 230);
    }

    private void closeOverlayBack() {
        boolean isModal = "backup".equals(activeOverlayMode) || "settings".equals(activeOverlayMode);
        closeOverlayUi(true);
        if (!isModal) {
            dispatchOverlayAction(99, 0);
        }
    }

    private void evalOverlayStateUi(String stateJson) {
        pendingOverlayState = stateJson;
        if (overlayWebView == null || !overlayPageLoaded || stateJson == null) return;
        String escaped = stateJson.replace("\\", "\\\\").replace("'", "\\'")
            .replace("\n", "\\n").replace("\r", "");
        overlayWebView.evaluateJavascript(
            "if(window.KinjaUI&&window.KinjaUI.setState){window.KinjaUI.setState('" + escaped + "');}", null);
    }

    private final class OverlayJsBridge {
        @JavascriptInterface public void close() {
            runOnUiThread(() -> closeOverlayBack());
        }
        @JavascriptInterface public void playClick() {
            dispatchOverlayAction(98, 0);
        }
        @JavascriptInterface public void claimDaily(int slot) {
            dispatchOverlayAction(1, slot);
        }
        @JavascriptInterface public void claimDailyBonus() {
            dispatchOverlayAction(2, 0);
        }
        @JavascriptInterface public void claimAchievement(int index) {
            dispatchOverlayAction(3, index);
        }
        @JavascriptInterface public void claimAll(String scope) {
            dispatchOverlayAction("achievements".equals(scope) ? 5 : 4, 0);
        }
        @JavascriptInterface public void shopBuyChest(int chestId) {
            dispatchOverlayAction(101, chestId);
        }
        @JavascriptInterface public void shopClaimDaily() {
            dispatchOverlayAction(102, 0);
        }
        @JavascriptInterface public void shopExchangeGold(int pack) {
            dispatchOverlayAction(103, pack);
        }
        @JavascriptInterface public void backupExport() {
            dispatchOverlayAction(201, 0);
        }
        @JavascriptInterface public void backupImport() {
            backupAction("3\n");
        }
        @JavascriptInterface public void settingsSetSound(int pct) {
            dispatchOverlayAction(301, pct);
        }
        @JavascriptInterface public void settingsSetMusic(int pct) {
            dispatchOverlayAction(302, pct);
        }
        @JavascriptInterface public void settingsSetSensitivity(int pct) {
            dispatchOverlayAction(303, pct);
        }
        @JavascriptInterface public void settingsSetLanguage(int langIdx) {
            dispatchOverlayAction(304, langIdx);
        }
        @JavascriptInterface public void settingsOpenBackup() {
            dispatchOverlayAction(305, 0);
        }
        @JavascriptInterface public void openBugReport() {
            runOnUiThread(() -> {
                try {
                    startActivity(new Intent(Intent.ACTION_VIEW, Uri.parse("https://t.me/+qQOFTsU3Vyw0YWFh")));
                } catch (Exception ignored) {}
            });
        }
        @JavascriptInterface public void openUpdateUrl(String url) {
            if (url == null || !url.startsWith(GITHUB_RELEASE_PREFIX)) return;
            runOnUiThread(() -> {
                try { startActivity(new Intent(Intent.ACTION_VIEW, Uri.parse(url))); }
                catch (Exception ignored) {}
            });
        }
    }

    private void dispatchOverlayAction(final int action, final int arg) {
        queueOnUnityThread(() -> {
            String updated = handleChallengesAction(action, arg);
            if (updated != null && !updated.isEmpty()) {
                pushOverlayState(updated);
            }
        });
    }

    @Override public boolean onKeyDown(int key,android.view.KeyEvent event){
        if(key==android.view.KeyEvent.KEYCODE_BACK && (overlayVisible || nativeBackupVisible))return true;
        return super.onKeyDown(key,event);
    }
    @Override public boolean onKeyUp(int key,android.view.KeyEvent event){
        if(key==android.view.KeyEvent.KEYCODE_BACK){
            if(overlayVisible){runOnUiThread(()->closeOverlayBack());return true;}
            if(nativeBackupVisible){closeNativeBackup();return true;}
        }
        return super.onKeyUp(key,event);
    }
    @Override public void onBackPressed(){
        if(overlayVisible)runOnUiThread(()->closeOverlayBack());
        else if(nativeBackupVisible)closeNativeBackup();
        else super.onBackPressed();
    }
    /** Original preference APIs are invoked by C++ on Unity thread, never by the UI worker. */
    public static String preparePreferences(String currentPreferences) throws IOException {
        if(current==null)throw new IOException("Activity indisponível.");
        return current.backups.preferences(currentPreferences);
    }
    public static void bootstrapComplete() throws IOException {
        OfflineActivity a=current;if(a==null)throw new IOException("Activity indisponível.");
        a.runOnUiThread(() -> a.scheduleSplashFallbackDismiss(1800));
        if(a.backups.initialized())a.runOnUiThread(()->a.message(BackupText.t(BackupText.IMPORTED),BackupText.t(BackupText.IMPORTED_TEXT)));
    }
    public static void bootstrapFailed() {
        OfflineActivity a=current;if(a==null)return;
        a.runOnUiThread(a::hideSplashUi);
        try {
            if(a.backups.applying())a.runOnUiThread(()->new AlertDialog.Builder(a).setTitle(BackupText.t(BackupText.NOT_FINISHED))
                .setMessage(BackupText.t(BackupText.NOT_FINISHED_TEXT))
                .setCancelable(false).setPositiveButton(BackupText.t(BackupText.CLOSE_RECOVER),(d,w)->a.closeProcess()).show());
        } catch(IOException e){a.message(BackupText.t(BackupText.IMPORT_ERROR),BackupText.t(BackupText.IMPORT_ERROR_TEXT));}
    }
    private void message(String title,String text){runOnUiThread(()->new AlertDialog.Builder(this).setTitle(title).setMessage(text).setPositiveButton(BackupText.t(BackupText.OK),null).show());}
    private void startExport(){
        if(snapshot==null){message(BackupText.t(BackupText.EXPORT_FAILED),snapshotError==null?BackupText.t(BackupText.REOPEN_CAPTURE):BackupText.error(snapshotError));return;}
        exporting=snapshot.clone();busy=true;
        try{
            Intent i=new Intent(Intent.ACTION_CREATE_DOCUMENT).setType("application/octet-stream").addCategory(Intent.CATEGORY_OPENABLE)
                .putExtra(Intent.EXTRA_LOCAL_ONLY,true).putExtra(Intent.EXTRA_TITLE,"Kinja-Run-"+new java.text.SimpleDateFormat("yyyyMMdd-HHmmss",java.util.Locale.ROOT).format(new java.util.Date())+".kinjabak");
            startActivityForResult(i,EXPORT);
        }catch(Exception e){busy=false;exporting=null;message(BackupText.t(BackupText.EXPORT_FAILED),BackupText.t(BackupText.NO_PICKER));}
    }
    private void startImport(){
        busy=true;
        try{startActivityForResult(new Intent(Intent.ACTION_OPEN_DOCUMENT).setType("*/*").addCategory(Intent.CATEGORY_OPENABLE).putExtra(Intent.EXTRA_LOCAL_ONLY,true),IMPORT);}
        catch(Exception e){busy=false;message(BackupText.t(BackupText.IMPORT_FAILED),BackupText.t(BackupText.NO_PICKER));}
    }
    @Override protected void onActivityResult(int request,int result,Intent data){
        super.onActivityResult(request,result,data);
        if(request!=EXPORT && request!=IMPORT)return;
        if(result!=RESULT_OK || data==null || data.getData()==null){busy=false;exporting=null;return;}
        final Uri uri=data.getData();final byte[] frozen=exporting;exporting=null;
        new Thread(()->{
            try{
                if(request==EXPORT){
                    if(frozen==null)throw new IOException("A captura foi perdida. Reabra as Configurações.");
                    BackupStore.export(frozen,new BackupStore.ExportFile(){
                        public void writeAndSync(byte[] bytes)throws IOException{
                            ParcelFileDescriptor fd=getContentResolver().openFileDescriptor(uri,"rwt");
                            if(fd==null)throw new IOException("Não foi possível abrir o destino.");
                            try(ParcelFileDescriptor.AutoCloseOutputStream out=new ParcelFileDescriptor.AutoCloseOutputStream(fd)){out.write(bytes);out.flush();out.getFD().sync();}
                        }
                        public byte[] readBack()throws IOException{
                            try(InputStream in=getContentResolver().openInputStream(uri)){if(in==null)throw new IOException("Não foi possível conferir o destino.");return BackupStore.read(in,BackupStore.LIMIT*BackupStore.FILES.length);}
                        }
                    });
                    message(BackupText.t(BackupText.EXPORTED),BackupText.t(BackupText.EXPORTED_TEXT));
                }else{
                    byte[] bytes;
                    try(InputStream in=getContentResolver().openInputStream(uri)){if(in==null)throw BackupStore.invalid();bytes=BackupStore.read(in,BackupStore.LIMIT*BackupStore.FILES.length);}
                    BackupStore.decode(bytes);
                    final byte[] validated=bytes;
                    runOnUiThread(()->new AlertDialog.Builder(this).setTitle(BackupText.t(BackupText.REPLACE_TITLE))
                        .setMessage(BackupText.t(BackupText.REPLACE_TEXT))
                        .setNegativeButton(BackupText.t(BackupText.CANCEL),null).setPositiveButton(BackupText.t(BackupText.REPLACE),(d,w)->queueImport(validated)).show());
                }
            }catch(Exception e){
                if(request==EXPORT)try{DocumentsContract.deleteDocument(getContentResolver(),uri);}catch(Exception ignored){}
                message(BackupText.t(request==EXPORT?BackupText.NOT_EXPORTED:BackupText.NOT_IMPORTED),e instanceof IOException?BackupText.error(e.getMessage()):BackupText.t(BackupText.ACCESS_FAILED));
            }finally{runOnUiThread(()->busy=false);}
        },"KinjaManualBackup").start();
    }
    private void queueImport(byte[] backup){
        if(importQueued)return;busy=true;
        new Thread(()->{
            try{backups.request(backup);importQueued=true;runOnUiThread(()->closeProcess());}
            catch(IOException e){message(BackupText.t(BackupText.NOT_QUEUED),BackupText.error(e.getMessage())+" "+BackupText.t(BackupText.PRESERVED));runOnUiThread(()->busy=false);}
        },"KinjaImportRequest").start();
    }
    private void closeProcess(){finishAndRemoveTask();android.os.Process.killProcess(android.os.Process.myPid());}

    static int parseReleaseVersionCode(String tag) {
        if (tag == null) return -1;
        String trimmed = tag.trim();
        Matcher semver3 = Pattern.compile("^[vV]?(\\d+)\\.(\\d+)\\.(\\d+)(?:$|[^0-9.])").matcher(trimmed);
        if (semver3.find()) {
            try {
                int major = Integer.parseInt(semver3.group(1));
                int minor = Integer.parseInt(semver3.group(2));
                int patch = Integer.parseInt(semver3.group(3));
                if (major >= 0 && minor >= 0 && minor < 100 && patch >= 0 && patch < 100)
                    return major * 10000 + minor * 100 + patch;
            } catch (NumberFormatException ignored) {}
        }
        Matcher semver2 = Pattern.compile("^[vV]?(\\d+)\\.(\\d+)(?:$|[^0-9.])").matcher(trimmed);
        if (semver2.find()) {
            try {
                int major = Integer.parseInt(semver2.group(1));
                int minor = Integer.parseInt(semver2.group(2));
                if (major >= 0 && minor >= 0 && minor < 100)
                    return major * 10000 + minor * 100;
            } catch (NumberFormatException ignored) {}
        }
        return -1;
    }

    static String extractJsonString(String json, String key) {
        if (json == null || key == null) return null;
        String token = "\"" + key + "\"";
        int idx = json.indexOf(token);
        if (idx < 0) return null;
        int colon = json.indexOf(':', idx + token.length());
        if (colon < 0) return null;
        int start = json.indexOf('"', colon + 1);
        if (start < 0) return null;
        StringBuilder out = new StringBuilder();
        for (int i = start + 1; i < json.length(); i++) {
            char c = json.charAt(i);
            if (c == '\\' && i + 1 < json.length()) {
                char next = json.charAt(++i);
                if (next == '"' || next == '\\' || next == '/') out.append(next);
                else if (next == 'n') out.append('\n');
                else if (next == 'r') out.append('\r');
                else if (next == 't') out.append('\t');
            } else if (c == '"') {
                return out.toString();
            } else {
                out.append(c);
            }
        }
        return null;
    }

    private void checkGithubUpdateAsync() {
        final android.content.SharedPreferences prefs = getSharedPreferences("kinja_update", MODE_PRIVATE);
        final long now = System.currentTimeMillis();
        final long last = prefs.getLong("last_check_ms", 0L);
        if (last > 0L && now >= last && now - last < UPDATE_CHECK_INTERVAL_MS) return;
        Thread worker = new Thread(() -> {
            HttpURLConnection conn = null;
            try {
                conn = (HttpURLConnection) new URL(GITHUB_LATEST_RELEASE_API).openConnection();
                conn.setRequestMethod("GET");
                conn.setConnectTimeout(4000);
                conn.setReadTimeout(4000);
                conn.setRequestProperty("Accept", "application/vnd.github+json");
                conn.setRequestProperty("User-Agent", "KinjaRunOffline/" + CURRENT_DISPLAY_VERSION);
                if (conn.getResponseCode() != 200) return;
                byte[] body = BackupStore.read(conn.getInputStream(), 65536);
                prefs.edit().putLong("last_check_ms", System.currentTimeMillis()).apply();
                String json = new String(body, StandardCharsets.UTF_8);
                final String tag = extractJsonString(json, "tag_name");
                final String htmlUrl = extractJsonString(json, "html_url");
                if (tag == null || htmlUrl == null || !htmlUrl.startsWith(GITHUB_RELEASE_PREFIX)) return;
                int remoteVersion = parseReleaseVersionCode(tag);
                if (remoteVersion <= CURRENT_VERSION_CODE) return;
                latestReleaseTag = tag;
                latestReleaseUrl = htmlUrl;
                if (tag.equals(prefs.getString("ignored_tag", ""))) return;
                runOnUiThread(() -> {
                    if (isFinishing() || isDestroyed()) return;
                    String text = String.format(BackupText.t(BackupText.UPDATE_TEXT), tag, CURRENT_DISPLAY_VERSION);
                    new AlertDialog.Builder(this)
                        .setTitle(BackupText.t(BackupText.UPDATE_TITLE))
                        .setMessage(text)
                        .setPositiveButton(BackupText.t(BackupText.UPDATE_OPEN), (d, w) -> {
                            try { startActivity(new Intent(Intent.ACTION_VIEW, Uri.parse(htmlUrl))); }
                            catch (Exception ignored) {}
                        })
                        .setNeutralButton(BackupText.t(BackupText.UPDATE_IGNORE), (d, w) ->
                            prefs.edit().putString("ignored_tag", tag).apply())
                        .setNegativeButton(BackupText.t(BackupText.UPDATE_LATER), null)
                        .show();
                });
            } catch (Exception ignored) {
                // Offline-first: fail silently if there is no network or GitHub is unreachable.
            } finally {
                if (conn != null) conn.disconnect();
            }
        }, "KinjaUpdateCheck");
        worker.setDaemon(true);
        worker.start();
    }
}
