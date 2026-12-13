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
import java.io.*;
import com.unity3d.player.UnityPlayerActivity;

/** Launcher subclass retaining all original Unity lifecycle behavior. */
public final class OfflineActivity extends UnityPlayerActivity {
    private static AssetManager assetManager;
    private static OfflineActivity current;
    private static boolean processBootChecked;
    private static volatile boolean nativeBackupVisible;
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
        if (notice != null) message(BackupText.t(BackupText.NOTICE_TITLE), BackupText.error(notice));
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
    private void closeNativeBackup(){
        try{
            java.lang.reflect.Field field=UnityPlayerActivity.class.getDeclaredField("mUnityPlayer");field.setAccessible(true);
            Object player=field.get(this);
            java.lang.reflect.Method queue=player.getClass().getDeclaredMethod("queueGLThreadEvent",Runnable.class);queue.setAccessible(true);
            queue.invoke(player,(Runnable)()->{try{closeBackupWindow();}catch(IOException e){message(BackupText.t(BackupText.BACKUP),BackupText.error(e.getMessage()));}});
        }catch(Exception e){message(BackupText.t(BackupText.BACKUP),BackupText.t(BackupText.CLOSE_HINT));}
    }
    @Override public boolean onKeyDown(int key,android.view.KeyEvent event){
        if(key==android.view.KeyEvent.KEYCODE_BACK && nativeBackupVisible)return true;
        return super.onKeyDown(key,event);
    }
    @Override public boolean onKeyUp(int key,android.view.KeyEvent event){
        if(key==android.view.KeyEvent.KEYCODE_BACK && nativeBackupVisible){closeNativeBackup();return true;}
        return super.onKeyUp(key,event);
    }
    @Override public void onBackPressed(){if(nativeBackupVisible)closeNativeBackup();else super.onBackPressed();}
    /** Original preference APIs are invoked by C++ on Unity thread, never by the UI worker. */
    public static String preparePreferences(String currentPreferences) throws IOException {
        if(current==null)throw new IOException("Activity indisponível.");
        return current.backups.preferences(currentPreferences);
    }
    public static void bootstrapComplete() throws IOException {
        OfflineActivity a=current;if(a==null)throw new IOException("Activity indisponível.");
        if(a.backups.initialized())a.runOnUiThread(()->a.message(BackupText.t(BackupText.IMPORTED),BackupText.t(BackupText.IMPORTED_TEXT)));
    }
    public static void bootstrapFailed() {
        OfflineActivity a=current;if(a==null)return;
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
                            try(InputStream in=getContentResolver().openInputStream(uri)){if(in==null)throw new IOException("Não foi possível conferir o destino.");return BackupStore.read(in,BackupStore.LIMIT*12);}
                        }
                    });
                    message(BackupText.t(BackupText.EXPORTED),BackupText.t(BackupText.EXPORTED_TEXT));
                }else{
                    byte[] bytes;
                    try(InputStream in=getContentResolver().openInputStream(uri)){if(in==null)throw BackupStore.invalid();bytes=BackupStore.read(in,BackupStore.LIMIT*12);}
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
}
