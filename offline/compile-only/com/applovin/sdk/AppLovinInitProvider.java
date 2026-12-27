package com.applovin.sdk;

/** Signature only, for the compiler: the real class is in the game. */
public class AppLovinInitProvider extends android.content.ContentProvider {
    @Override public boolean onCreate() { return false; }
    @Override public android.database.Cursor query(android.net.Uri a, String[] b, String c, String[] d, String e) { return null; }
    @Override public String getType(android.net.Uri a) { return null; }
    @Override public android.net.Uri insert(android.net.Uri a, android.content.ContentValues b) { return null; }
    @Override public int delete(android.net.Uri a, String b, String[] c) { return 0; }
    @Override public int update(android.net.Uri a, android.content.ContentValues b, String c, String[] d) { return 0; }
}
