package local.kinja;

import java.nio.file.Files;
import java.nio.file.Paths;
import java.util.Map;

/** Runs the production BackupStore.decode (format, hash, every validate rule) on a .kinjabak. */
public final class ValidateBackup {
    public static void main(String[] args) throws Exception {
        Map<String, byte[]> files = BackupStore.decode(Files.readAllBytes(Paths.get(args[0])));
        for (Map.Entry<String, byte[]> e : files.entrySet())
            System.out.println(e.getKey() + " " + e.getValue().length + " bytes");
        System.out.println("PASS: BackupStore.decode accepted " + files.size() + " files");
    }
}
