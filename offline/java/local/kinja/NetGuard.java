package local.kinja;

import android.util.Log;
import java.io.IOException;
import java.io.InputStream;
import java.io.OutputStream;
import java.net.HttpURLConnection;
import java.net.InetSocketAddress;
import java.net.MalformedURLException;
import java.net.Proxy;
import java.net.ProxySelector;
import java.net.SocketAddress;
import java.net.URI;
import java.net.URL;
import java.net.URLConnection;
import java.net.URLStreamHandler;
import java.net.UnknownHostException;
import java.security.cert.Certificate;
import java.util.Collections;
import java.util.List;
import javax.net.ssl.HttpsURLConnection;

/**
 * Keeps the game off the network. The original carries about ten advertising and statistics tools (Facebook, AppLovin,
 * Unity Ads, AppsFlyer, Firebase...). They stay in the APK, because the game calls them, but to them the phone simply
 * has no internet, which the game has always handled. Only the question about new versions goes out.
 * It is Android that starts this class, before any other tool: see the first provider in prepare_offline_lab.py.
 *
 * Two doors: connections made from a URL never leave (Closed), and the libraries with a network of their own ask the
 * ProxySelector, which sends them to a port of the phone where nobody answers. The selector alone is not enough: when
 * the proxy does not answer, the connections of Android go direct.
 */
public final class NetGuard extends com.applovin.sdk.AppLovinInitProvider {
    private static final String LATEST = "https://api.github.com/repos/parrelladev/kinja-run-local/releases/latest";
    private static URL github;  // made before the door closes: it keeps the way out of the system

    /** The only way out: the last version published. */
    static HttpURLConnection latestRelease() throws IOException {
        return (HttpURLConnection) (github != null ? github : new URL(LATEST)).openConnection();
    }

    static void close() {
        try { github = new URL(LATEST); } catch (MalformedURLException e) { throw new AssertionError(e); }
        ProxySelector.setDefault(new Selector());
        try {
            URL.setURLStreamHandlerFactory(kind -> "https".equals(kind) || "http".equals(kind) ? new Closed() : null);
            Log.i("KinjaOffline", "Network closed, except for the question about new versions");
        } catch (Error taken) { Log.e("KinjaOffline", "Network not closed", taken); }  // only one factory per process
    }

    @Override public boolean onCreate() {
        close();
        return super.onCreate();
    }

    private static final class Selector extends ProxySelector {
        @Override public List<Proxy> select(URI uri) {
            if (uri != null && github != null && github.getHost().equalsIgnoreCase(uri.getHost())) return Collections.singletonList(Proxy.NO_PROXY);
            final boolean plain = uri != null && "socket".equalsIgnoreCase(uri.getScheme());
            return Collections.singletonList(new Proxy(plain ? Proxy.Type.SOCKS : Proxy.Type.HTTP, new InetSocketAddress("127.0.0.1", 9)));
        }
        @Override public void connectFailed(URI uri, SocketAddress where, IOException why) {}
    }

    private static final class Closed extends URLStreamHandler {
        @Override protected URLConnection openConnection(URL url) { return new NoNetwork(url); }
        @Override protected URLConnection openConnection(URL url, Proxy proxy) { return new NoNetwork(url); }
        @Override protected int getDefaultPort() { return 443; }
    }

    /** Fails the way a phone without internet does. */
    private static final class NoNetwork extends HttpsURLConnection {
        NoNetwork(URL url) { super(url); }
        private IOException none() { return new UnknownHostException("Unable to resolve host \"" + url.getHost() + "\": No address associated with hostname"); }
        @Override public void connect() throws IOException { throw none(); }
        @Override public InputStream getInputStream() throws IOException { throw none(); }
        @Override public OutputStream getOutputStream() throws IOException { throw none(); }
        @Override public int getResponseCode() throws IOException { throw none(); }
        @Override public String getResponseMessage() throws IOException { throw none(); }
        @Override public InputStream getErrorStream() { return null; }
        @Override public void disconnect() {}
        @Override public boolean usingProxy() { return false; }
        @Override public String getCipherSuite() { throw new IllegalStateException("no connection"); }
        @Override public Certificate[] getLocalCertificates() { return null; }
        @Override public Certificate[] getServerCertificates() { throw new IllegalStateException("no connection"); }
    }
}
