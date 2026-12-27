package local.kinja;

import java.io.*;
import java.nio.charset.StandardCharsets;
import java.security.MessageDigest;
import java.util.*;

/** Portable format and crash recovery. No Android or Unity dependencies. */
final class BackupStore {
    static final int LIMIT = 128 * 1024;
    static final String CLIENT = "kinja-1.9.1-7953eb369ba9b8c814c4736dac4a7e3aa116a5583837f6f12d795ea70c20595e/offline-save-1";
    static final String[] FILES = {"seed_player.json", "seed_regions.json", "seed_items.json",
        "seed_equipment.json", "seed_talents.json", "seed_heroes.json", "seed_guide.json",
        "seed_shop_chests.json", "hangup_local_state.json", "shop_daily_claim.json", "local_preferences.json",
        "chapter_rewards.json", "reward_ledger.json", "challenges_state.json", "pacts_state.json", "activity_state.json", "secret_state.json", "primordial_state.json", "hero_shards.json"};
    static final String[] JOURNALS = {"talent_purchase_pending.json", "equip_upgrade_pending",
        "chest_purchase_pending", "hero_pending", "shop_daily_claim_pending.json"};
    interface Disk {
        void syncDirectory(File dir) throws IOException;
        void rename(File from, File to) throws IOException;
        void point(String name) throws IOException;
    }
    interface ExportFile {
        void writeAndSync(byte[] bytes) throws IOException;
        byte[] readBack() throws IOException;
    }
    static void export(byte[] backup, ExportFile target) throws IOException {
        decode(backup);
        target.writeAndSync(backup);
        byte[] written=target.readBack();
        if (!Arrays.equals(backup,written))throw new IOException("O arquivo gravado não passou na conferência.");
        decode(written);
    }
    private final File root;
    private final Disk disk;
    BackupStore(File root, Disk disk) throws IOException { this.root = root.getCanonicalFile(); this.disk = disk; }
    private File at(String name) { return new File(root, name); }
    static IOException invalid() { return new IOException("Backup inválido, incompleto ou incompatível."); }
    static byte[] read(InputStream in, int limit) throws IOException {
        ByteArrayOutputStream out = new ByteArrayOutputStream();
        byte[] buffer = new byte[8192]; int n;
        while ((n = in.read(buffer)) != -1) {
            if (out.size() + n > limit) throw invalid();
            out.write(buffer, 0, n);
        }
        return out.toByteArray();
    }
    static byte[] read(File file) throws IOException {
        try (InputStream in = new FileInputStream(file)) { return read(in, LIMIT * FILES.length); }
    }
    static byte[] hash(byte[] data) throws IOException {
        try { return MessageDigest.getInstance("SHA-256").digest(data); }
        catch (Exception e) { throw new IOException("SHA-256 indisponível.", e); }
    }
    static byte[] encode(Map<String, byte[]> files) throws IOException {
        validate(files);
        ByteArrayOutputStream buffer = new ByteArrayOutputStream();
        DataOutputStream out = new DataOutputStream(buffer);
        out.writeLong(0x4b494e4a41424b50L); // KINJABKP
        out.writeInt(2); out.writeUTF(CLIENT); out.writeInt(files.size());
        for (String name : FILES) if (files.containsKey(name)) {
            byte[] data = files.get(name);
            out.writeUTF(name); out.writeInt(data.length); out.write(data);
        }
        out.flush(); byte[] body = buffer.toByteArray();
        out.write(hash(body)); out.flush(); return buffer.toByteArray();
    }
    static Map<String, byte[]> decode(byte[] data) throws IOException {
        if (data.length < 48 || data.length > LIMIT * FILES.length) throw invalid();
        byte[] body = Arrays.copyOf(data, data.length - 32);
        if (!MessageDigest.isEqual(hash(body), Arrays.copyOfRange(data, body.length, data.length))) throw invalid();
        DataInputStream in = new DataInputStream(new ByteArrayInputStream(body));
        if (in.readLong() != 0x4b494e4a41424b50L) throw invalid();
        if (in.readInt() != 2 || !CLIENT.equals(in.readUTF()))
            throw new IOException("Versão de backup incompatível com este Kinja Run offline 1.9.1.");
        int count = in.readInt(); if (count < 9 || count > FILES.length) throw invalid();
        Map<String, byte[]> files = new LinkedHashMap<>();
        for (int i = 0; i < count; i++) {
            String name = in.readUTF(); int size = in.readInt();
            if (!Arrays.asList(FILES).contains(name) || files.containsKey(name) || size < 2 || size > LIMIT) throw invalid();
            byte[] bytes = new byte[size]; in.readFully(bytes); files.put(name, bytes);
        }
        if (in.available() != 0) throw invalid();
        validate(files); return files;
    }
    static Map<String, byte[]> snapshot(File dir, String preferences) throws IOException {
        // Android filesDir may legitimately traverse /data/user/0 -> /data/data.
        // Resolve the trusted parent once; still reject linked child save files.
        dir = dir.getCanonicalFile();
        for (String journal : JOURNALS) if (new File(dir, journal).exists())
            throw new IOException("Há uma operação de progresso pendente. Feche e reabra o jogo antes do backup.");
        Map<String, byte[]> files = new LinkedHashMap<>();
        for (String name : FILES) {
            if (name.equals("local_preferences.json")) continue;
            File file = new File(dir, name);
            if (file.exists()) {
                if (!file.isFile() || !file.getCanonicalFile().equals(file.getAbsoluteFile())) throw invalid();
                byte[] data = read(file); if (data.length > LIMIT) throw invalid(); files.put(name, data);
            }
        }
        files.put("local_preferences.json", preferences.getBytes(StandardCharsets.UTF_8));
        validate(files); return files;
    }
    private void write(File file, byte[] data) throws IOException {
        disk.point("write:" + file.getName());
        try (FileOutputStream out = new FileOutputStream(file)) {
            out.write(data); out.flush(); out.getFD().sync();
        }
        if (!Arrays.equals(read(file), data)) throw new IOException("Falha ao conferir o arquivo gravado.");
    }
    private void atomic(File file, byte[] data) throws IOException {
        File temp = new File(file.getPath() + ".tmp"); write(temp, data);
        move(temp, file); disk.syncDirectory(file.getParentFile());
    }
    private void move(File from, File to) throws IOException {
        disk.point("rename:" + from.getName());
        disk.rename(from,to);
    }
    private void remove(File file) throws IOException {
        if (!file.exists()) return;
        if (!file.getCanonicalFile().equals(file.getAbsoluteFile())) throw invalid();
        if (file.isDirectory()) {
            File[] children = file.listFiles(); if (children == null) throw invalid();
            for (File child : children) remove(child);
        }
        if (!file.delete()) throw new IOException("Não foi possível limpar uma etapa de recuperação.");
    }
    /** Queue only; the live save is never changed in the running game. */
    void request(byte[] backup) throws IOException {
        decode(backup);
        if (at("manual-import.state").exists() || at("manual-import.request").exists())
            throw new IOException("Já existe uma importação pendente. Reabra o jogo.");
        atomic(at("manual-import.request"), backup);
    }
    private void state(String value) throws IOException {
        atomic(at("manual-import.state"), value.getBytes(StandardCharsets.UTF_8));
    }
    private String phase() throws IOException {
        return at("manual-import.state").exists() ? new String(read(at("manual-import.state")), StandardCharsets.UTF_8) : "";
    }
    boolean applying() throws IOException { return phase().equals("applying"); }
    /** Runs before Unity and native configure. Any unacknowledged bootstrap rolls back. */
    String boot() throws IOException {
        String phase = phase();
        File save = at("offline_save"), previous = at("manual-import.previous"), next = at("manual-import.next");
        if (phase.equals("prepared") || phase.equals("applying")) {
            if (previous.exists()) {
                // Verify recovery bytes BEFORE removing the failed candidate.
                Map<String, byte[]> recovery = decode(read(at("manual-import.recovery")));
                verifyDirectory(previous, recovery, false);
                remove(at("manual-import.failed"));
                if (save.exists()) move(save, at("manual-import.failed"));
                move(previous, save); disk.syncDirectory(root);
            } else if (!save.exists()) throw new IOException("Recuperação necessária: progresso anterior não encontrado.");
            remove(next); remove(at("manual-import.request")); remove(at("manual-import.state")); disk.syncDirectory(root);
            return "A importação foi interrompida. O progresso anterior foi preservado; nenhuma importação foi confirmada.";
        }
        if (phase.equals("committed")) {
            remove(at("manual-import.request")); remove(at("manual-import.state")); disk.syncDirectory(root);
            return "Backup importado e progresso carregado corretamente.";
        }
        if (!phase.isEmpty()) throw invalid();
        if (!at("manual-import.request").exists()) return null;
        Map<String, byte[]> incoming = decode(read(at("manual-import.request")));
        // A second validation occurs against the immutable request, on this cold start.
        String oldPrefs = new String(incoming.get("local_preferences.json"), StandardCharsets.UTF_8); // placeholder; never applied, replaced before any preference mutation
        Map<String, byte[]> current = snapshot(save, oldPrefs);
        atomic(at("manual-import.recovery"), encode(current));
        remove(next); remove(previous); remove(at("manual-import.failed"));
        if (!next.mkdir()) throw new IOException("Sem espaço ou permissão para preparar a importação.");
        for (Map.Entry<String, byte[]> entry : incoming.entrySet()) write(new File(next, entry.getKey()), entry.getValue());
        // Keep destination-only QA idempotency markers. Never transfer them from the portable file.
        File[] markers = save.listFiles(); if (markers == null) throw invalid();
        for (File marker : markers) if (marker.isFile() && marker.getName().startsWith("qa_") && marker.getName().endsWith(".json"))
            write(new File(next, marker.getName()), read(marker));
        verifyDirectory(next, incoming, true); disk.syncDirectory(next);
        state("prepared"); move(save, previous); disk.syncDirectory(root);
        move(next, save); disk.syncDirectory(root); state("applying");
        return null; // Success is reported only after original Unity callbacks acknowledge the import.
    }
    private void verifyDirectory(File dir, Map<String, byte[]> files, boolean preferences) throws IOException {
        for (Map.Entry<String, byte[]> entry : files.entrySet()) {
            if (!preferences && entry.getKey().equals("local_preferences.json")) continue;
            if (!Arrays.equals(read(new File(dir, entry.getKey())), entry.getValue())) throw invalid();
        }
    }
    /** Called on Unity thread before applying the incoming logical preferences. */
    void saveRecoveryPreferences(String json) throws IOException {
        if (!phase().equals("applying")) return;
        Map<String, byte[]> old = decode(read(at("manual-import.recovery")));
        File checkpoint = new File(at("manual-import.previous"), "local_preferences.json");
        if (checkpoint.exists()) {
            // AccountInit can retry in the same process after a failed original
            // callback or a partial preference apply. Its new snapshot may already
            // contain imported values: the first durable recovery is immutable.
            if (!checkpoint.isFile() || !checkpoint.getCanonicalFile().equals(checkpoint.getAbsoluteFile()) ||
                    !Arrays.equals(read(checkpoint), old.get("local_preferences.json")))
                throw new IOException("O checkpoint de recuperação das configurações não passou na conferência.");
            return;
        }
        old.put("local_preferences.json", json.getBytes(StandardCharsets.UTF_8)); validate(old);
        atomic(at("manual-import.recovery"), encode(old));
        atomic(checkpoint, old.get("local_preferences.json"));
    }
    String preferences(String current) throws IOException {
        File checkpoint = new File(at("offline_save"), "local_preferences.json");
        if (!checkpoint.exists()) return "";
        // Save recovery before any original Set/Delete call, including a crash partway through preferences.
        saveRecoveryPreferences(current);
        Map<String,Object> model=obj(new Json(read(checkpoint)).parse());
        StringBuilder out=new StringBuilder("{\"Values\":[");
        for(Object entry:list(model,"Values")) {
            Map<String,Object> v=obj(entry);
            if(out.length()>11)out.append(',');
            out.append("{\"Key\":\"").append(v.get("Key")).append("\",\"Present\":").append(bool(v,"Present"));
            if ("float".equals(v.get("Type"))) out.append(",\"Type\":\"float\"");
            out.append(",\"Value\":").append(num(v,"Value",0,0xffffffffL)).append('}');
        }
        return out.append("]}").toString();
    }
    boolean initialized() throws IOException {
        boolean imported = phase().equals("applying");
        // Checkpoint is replayable until all original initialization callbacks succeed.
        remove(new File(at("offline_save"), "local_preferences.json")); disk.syncDirectory(at("offline_save"));
        if (imported) { state("committed"); remove(at("manual-import.request")); remove(at("manual-import.state")); disk.syncDirectory(root); }
        return imported;
    }

    @SuppressWarnings("unchecked") static Map<String, Object> obj(Object value) throws IOException {
        if (!(value instanceof Map)) throw invalid(); return (Map<String, Object>)value;
    }
    @SuppressWarnings("unchecked") static List<Object> list(Map<String, Object> value, String key) throws IOException {
        Object result = value.get(key); if (!(result instanceof List)) throw invalid(); return (List<Object>)result;
    }
    static long num(Map<String, Object> value, String key, long min, long max) throws IOException {
        Object result = value.get(key); if (!(result instanceof Long)) throw invalid();
        long n = (Long)result; if (n < min || n > max) throw invalid(); return n;
    }
    static boolean bool(Map<String, Object> value, String key) throws IOException {
        Object result = value.get(key); if (!(result instanceof Boolean)) throw invalid(); return (Boolean)result;
    }
    static void ints(List<Object> values) throws IOException { for (Object n : values) if (!(n instanceof Long) || (Long)n < 0 || (Long)n > Integer.MAX_VALUE) throw invalid(); }
    /** The challenges of a day or a week: the date, which ones (pool &gt; 0), the progress and what was claimed. */
    private static void challengeSlots(Map<String,Object> v, String date, String name, int count, int pool) throws IOException {
        long day=num(v,date,0,99991231); if(day!=0 && day<20000101)throw invalid();
        List<Object> progress=list(v,name+"Progress"), claimed=list(v,name+"Claimed");
        if(progress.size()!=count || claimed.size()!=count)throw invalid();
        ints(progress);
        for(Object b:claimed)if(!(b instanceof Boolean))throw invalid();
        if(pool==0)return;
        List<Object> ids=list(v,name+"Ids"); if(ids.size()!=count)throw invalid(); ints(ids);
        for(Object id:ids)if((Long)id>=pool)throw invalid();
        if(day!=0 && new HashSet<>(ids).size()!=count)throw invalid();
    }
    static void validate(Map<String, byte[]> files) throws IOException {
        Map<String, Map<String, Object>> models = new HashMap<>();
        for (int i = 0; i < FILES.length; i++) {
            byte[] data = files.get(FILES[i]);
            if (data == null) { if (i < 8 || i == 10) throw invalid(); continue; }
            if (data.length < 2 || data.length > LIMIT) throw invalid();
            models.put(FILES[i], obj(new Json(data).parse()));
        }
        if (models.size() != files.size()) throw invalid();
        Map<String, Object> p = models.get(FILES[0]);
        num(p,"Level",1,200); for (String k : new String[]{"Coin","Diamond","Exp","Power","RenameCount","Icon","IconFrame","CumulativeLoginDays","Union","UnionHelpLastTime","RegTime","LastTime"}) num(p,k,0,Long.MAX_VALUE);
        for (String k : new String[]{"Coin","Diamond","Exp","Power"}) num(p,k,0,Integer.MAX_VALUE);
        if (!(p.get("PlayerName") instanceof String) || ((String)p.get("PlayerName")).length() > 256 || !(p.get("Lang") instanceof String)) throw invalid();
        bool(p,"IsNewDay"); List<Object> statuses = list(p,"PlayerStatus"), times = list(p,"PlayerStatusTime");
        if (statuses.size()!=times.size()) throw invalid();
        for (Object s : statuses) if (!(s instanceof String) || !((String)s).matches("[0-9]{1,10}")) throw invalid();
        for (Object t : times) if (!(t instanceof Long) || (Long)t<0) throw invalid();
        Map<String, Object> r = models.get(FILES[1]);
        long maximum=num(r,"MaxRegion",1,Integer.MAX_VALUE), selected=num(r,"SelectRegion",1,Integer.MAX_VALUE);
        num(r,"MaxRegionProgress",0,100000); ints(list(r,"SupportGifts"));
        Set<Long> regions = new HashSet<>();
        for (Object entry : list(r,"RegionsInfo")) {
            Map<String,Object> v=obj(entry); long id=num(v,"RegionId",1,Integer.MAX_VALUE);
            if (!BackupCatalog.has(BackupCatalog.REGIONS,id) || !regions.add(id)) throw invalid(); bool(v,"IsPass"); num(v,"MaxScore",0,Integer.MAX_VALUE); num(v,"ConsecutiveLostCount",0,Integer.MAX_VALUE);
            for(Object b:list(v,"DifficultPass")) if (!(b instanceof Boolean)) throw invalid();
        }
        if (!regions.contains(maximum) || !regions.contains(selected)) throw invalid();
        Set<Long> items = new HashSet<>();
        for(Object entry:list(models.get(FILES[2]),"ItemsInfo")) {
            Map<String,Object> v=obj(entry); long id=num(v,"ItemId",1,Integer.MAX_VALUE); num(v,"Count",0,Integer.MAX_VALUE);
            if (id==101 || id==102 || id==104 || !BackupCatalog.has(BackupCatalog.ITEMS,id) || !items.add(id)) throw invalid();
        }
        Set<Long> uids=new HashSet<>(), worn=new HashSet<>();
        for(Object entry:list(models.get(FILES[3]),"EquipsInfo")) {
            Map<String,Object> v=obj(entry); long uid=num(v,"Uid",1,Integer.MAX_VALUE), part=num(v,"Part",1,6);
            long equip=num(v,"EquipId",1,Integer.MAX_VALUE), level=num(v,v.containsKey("EquipLevel")?"EquipLevel":"Level",1,1000), quality=num(v,"Quality",1,20);
            if(v.containsKey("EquipLevel") && v.containsKey("Level") && num(v,"Level",1,1000)!=level)throw invalid();
            boolean found=false;for(int[] cfg:BackupCatalog.EQUIPS)if(cfg[0]==equip && cfg[1]==part)found=true;if(!found)throw invalid();
            found=false;for(int[] cfg:BackupCatalog.QUALITY)if(cfg[0]==quality && level<=cfg[1])found=true;if(!found)throw invalid();
            if (!uids.add(uid) || (bool(v,"IsWear") && !worn.add(part))) throw invalid();
        }
        Map<String,Object> t=models.get(FILES[4]); num(t,"TalentLevel",0,BackupCatalog.TALENT_MAX); num(t,"ExtraTalentLevel",0,BackupCatalog.EXTRA_MAX);
        Map<String,Object> h=models.get(FILES[5]); long equipped=num(h,"EquipHeroId",1,Integer.MAX_VALUE); Set<Long> heroes=new HashSet<>();
        for(Object entry:list(h,"HerosInfo")) { Map<String,Object> v=obj(entry); long id=num(v,"HeroId",1,Integer.MAX_VALUE); if(!BackupCatalog.has(BackupCatalog.HEROES,id)||!heroes.add(id)) throw invalid(); long level=num(v,"Level",1,100),star=num(v,"Star",1,8); boolean found=false;for(int[] cfg:BackupCatalog.HERO_STARS)if(cfg[0]==id && cfg[1]==star && level<=cfg[2])found=true;if(!found)throw invalid();ints(list(v,"HeroTalent")); }
        if (!heroes.contains(equipped)) throw invalid(); List<Object> guideIds=list(models.get(FILES[6]),"GuideIds"); ints(guideIds); for(Object id:guideIds)if(!BackupCatalog.has(BackupCatalog.GUIDES,(Long)id))throw invalid();
        Map<String,Object> shop=models.get(FILES[7]); num(shop,"LastRefreshTime",0,Long.MAX_VALUE); Set<Long> chests=new HashSet<>();
        for(Object entry:list(shop,"List")) { Map<String,Object> v=obj(entry); if(!chests.add(num(v,"ChestId",1,Integer.MAX_VALUE))) throw invalid(); for(String k:new String[]{"DayRemainNum","NextTime","TotalOpenTimes"})num(v,k,0,Long.MAX_VALUE); List<Object> ids=list(v,"GroupIds"), ns=list(v,"GroupNums"); ints(ids); ints(ns); if(ids.size()!=ns.size())throw invalid(); }
        if (!chests.containsAll(Arrays.asList(101L,108L,115L))) throw invalid();
        if (models.containsKey(FILES[8])) { Map<String,Object> v=models.get(FILES[8]); num(v,"LastClaim",1,Long.MAX_VALUE); num(v,"QuickReturnDay",0,Long.MAX_VALUE); num(v,"QuickReturnCount",0,3); }
        if (models.containsKey(FILES[9])) { Map<String,Object> v=models.get(FILES[9]); num(v,"Date",20000101,99991231); long amount=num(v,"Amount",4000,60000); if(!bool(v,"Claimed") || (amount!=4000 && amount!=30000 && amount!=60000))throw invalid(); }
        if (models.containsKey(FILES[11])) {
            // Chapter first-win/milestone claims: RegionId*100+slot, slot 0..98, unique.
            Map<String,Object> v=models.get(FILES[11]); if(v.size()!=2 || num(v,"Version",1,1)!=1)throw invalid();
            Set<Long> claims=new HashSet<>();
            for(Object c:list(v,"Claims")){ if(!(c instanceof Long))throw invalid(); long claim=(Long)c;
                if(claim<100 || claim%100>98 || !BackupCatalog.has(BackupCatalog.REGIONS,claim/100) || !claims.add(claim))throw invalid(); }
        }
        if (models.containsKey(FILES[12])) {
            // Idempotent reward ledger (level-up rewards, crystal counter). Optional: older backups lack it.
            Map<String,Object> v=models.get(FILES[12]);
            if(v.size()!=5 || num(v,"Version",1,1)!=1)throw invalid();
            num(v,"VictoryCrystalCounter",0,2); num(v,"DefeatPaidCount",0,1000); num(v,"DefeatPaidDay",0,Long.MAX_VALUE/10);
            Set<Object> paid=new HashSet<>(); List<Object> keysPaid=list(v,"Paid"); if(keysPaid.size()>4096)throw invalid();
            for(Object k:keysPaid)if(!(k instanceof String) || !((String)k).matches("(level_up|first_clear):[1-9][0-9]{0,9}") ||
                    Long.parseLong(((String)k).substring(((String)k).indexOf(':')+1))>Integer.MAX_VALUE || !paid.add(k))throw invalid();
        }
        if (models.containsKey(FILES[13])) {
            // Offline Challenges & Achievements state. Version 1 (3 dailies; 39/50 or 43/54 lists) or 2 (5 dailies, 3
            // weeklies). Same rules as parse_challenges_state in challenges.h. Optional: older backups lack it.
            Map<String,Object> v=models.get(FILES[13]);
            boolean v1=num(v,"Version",1,2)==1; int days=v1?3:5;
            if(v.size()!=(v1?9:14)+(v.containsKey("PlayTimeSec")?1:0))throw invalid();
            challengeSlots(v,"DailyDay","Daily",days,v1?0:57); bool(v,"DailyBonusClaimed");
            if(!v1)challengeSlots(v,"WeekDay","Weekly",3,12);
            List<Object> st=list(v,"Stats"); if(v1 ? st.size()!=39 && st.size()!=43 : st.size()!=46)throw invalid();
            for(Object o:st){ if(!(o instanceof Long))throw invalid(); long n=(Long)o; if(n<0 || n>Long.MAX_VALUE/10)throw invalid(); }
            long maxCh=(Long)st.get(18), accLv=(Long)st.get(19);
            if(maxCh<1 || maxCh>1000 || accLv<1 || accLv>200)throw invalid();
            List<Object> wpn=list(v,"WeaponClears"); if(wpn.size()!=8)throw invalid(); ints(wpn);
            List<Object> hero=list(v,"HeroClears"); if(hero.size()!=(v1?3:5))throw invalid(); ints(hero);
            List<Object> ach=list(v,"AchClaimed");
            int[] maxTiers={5,5,5,5,5,5,5,5, 5,4,4,4,4,4,5,5, 4,4,4,4,4,4,4,4, 4,4,4, 3,3,3, 5,5,3,5,5,4,3, 5,5,4,5,5,5,5,4,4, 5,5,5,5, 5,4,4,4, 4,4,5,5,4};
            if(v1 ? ach.size()!=50 && ach.size()!=54 : ach.size()!=maxTiers.length)throw invalid();
            for(int k=0;k<ach.size();k++){ if(!(ach.get(k) instanceof Long))throw invalid(); long tval=(Long)ach.get(k); if(tval<0 || tval>maxTiers[k])throw invalid(); }
            if (v.containsKey("PlayTimeSec")) num(v, "PlayTimeSec", 0, Long.MAX_VALUE / 10);
        }
        if (models.containsKey("primordial_state.json")) {
            // Primordial weapons: {"Version":1,"WeaponMask":0..255}. Optional: older backups lack it.
            Map<String,Object> v=models.get("primordial_state.json");
            if(v.size()!=2 || num(v,"Version",1,1)!=1)throw invalid();
            num(v,"WeaponMask",0,255);
        }
        if (models.containsKey("hero_shards.json")) {
            // Who gets the hero shards: {"Version":1,"HeroId":0 or a hero}. Optional: older backups lack it.
            Map<String,Object> v=models.get("hero_shards.json"); long id=num(v,"HeroId",0,Integer.MAX_VALUE);
            if(v.size()!=2 || num(v,"Version",1,1)!=1 || (id!=0 && !BackupCatalog.has(BackupCatalog.HEROES,id)))throw invalid();
        }
        if (models.containsKey(FILES[14])) {
            // Pactos de Punição: {"Version":1,"ActiveMask":0..31}. Optional: older backups lack it.
            Map<String,Object> v=models.get(FILES[14]);
            if(v.size()!=2 || num(v,"Version",1,1)!=1)throw invalid();
            num(v,"ActiveMask",0,31);
        }
        if (models.containsKey(FILES[15])) {
            // Activity Modes Phase 1 state (Endless Boss, Fugu, Daily Challenge). Optional: older backups lack it.
            Map<String,Object> v=models.get(FILES[15]);
            if(v.size()!=12 || num(v,"Version",1,1)!=1)throw invalid();
            long day=num(v,"Day",0,20991231); if(day!=0 && day<20000101)throw invalid();
            num(v,"FuguTimes",0,100); num(v,"FuguLevel",1,1000);
            num(v,"BossTimes",0,100); num(v,"BossLevel",1,1000);
            num(v,"DailyTimes",0,100); num(v,"DailySelectHard",0,3);
            num(v,"DailyRegionId",2,1000); num(v,"DailyStage",0,1000);
            List<Object> buffs=list(v,"DailyBuffs"); if(buffs.size()!=4)throw invalid(); ints(buffs);
            List<Object> actChests=list(v,"DailyChestStatus"); if(actChests.size()!=3)throw invalid();
            for(Object c:actChests){ if(!(c instanceof Long))throw invalid(); long cv=(Long)c; if(cv<0 || cv>1)throw invalid(); }
        }
        if (models.containsKey(FILES[16])) {
            // Activity Modes Phase 2 state (Small Secret & Big Secret). Optional: older backups lack it.
            Map<String,Object> v=models.get(FILES[16]);
            if(v.size()!=8 || num(v,"Version",1,1)!=1)throw invalid();
            long day=num(v,"Day",0,20991231); if(day!=0 && day<20000101)throw invalid();
            num(v,"BigSecretId",201,220); num(v,"BigMaxStage",0,1000);
            num(v,"BigDailyBuff",0,9999999); num(v,"BigDailyMonsterBuff",0,9999999);
            List<Object> stars=list(v,"SmallStars"); if(stars.size()!=30)throw invalid();
            for(Object s:stars){ if(!(s instanceof Long))throw invalid(); long sv=(Long)s; if(sv<0 || sv>7)throw invalid(); }
            List<Object> claimed=list(v,"SmallClaimed"); if(claimed.size()!=30)throw invalid();
            for(Object c:claimed){ if(!(c instanceof Long))throw invalid(); long cv=(Long)c; if(cv<0 || cv>7)throw invalid(); }
        }
        Set<String> keys=new HashSet<>();
        for(Object entry:list(models.get(FILES[10]),"Values")) {
            Map<String,Object> v=obj(entry); Object key=v.get("Key");
            if(!(key instanceof String) || !((String)key).matches("1fight_fail_count|1drop_die_hint|boxguide_close_1|_manga_state|game_language|sound_volume|music_volume|operation_sensitivity|fail_region_[1-9][0-9]{0,9}") || !keys.add((String)key))throw invalid();
            boolean present=bool(v,"Present");
            boolean floating=key.equals("sound_volume") || key.equals("music_volume") || key.equals("operation_sensitivity");
            if(floating) {
                if(!"float".equals(v.get("Type")))throw invalid();
                long bits=num(v,"Value",0,0xffffffffL); float value=Float.intBitsToFloat((int)bits);
                if(Float.isNaN(value) || Float.isInfinite(value) || value<0 || value>1)throw invalid();
                int defaultBits=Float.floatToRawIntBits(key.equals("operation_sensitivity")?0.33f:1f);
                if(!present && bits!=(defaultBits & 0xffffffffL))throw invalid();
            } else {
                if(v.containsKey("Type"))throw invalid();
                long value=num(v,"Value",0,key.equals("_manga_state")?1:key.equals("game_language")?15:Integer.MAX_VALUE);
                // An absent language key follows the system on disk; retain its effective
                // ConfigTool index separately in Value so this bootstrap can refresh safely.
                if(!present && !key.equals("game_language") && value!=0)throw invalid();
            }
        }
        if (!keys.containsAll(Arrays.asList("1fight_fail_count","1drop_die_hint","boxguide_close_1","_manga_state","game_language","sound_volume","music_volume","operation_sensitivity")) || keys.size()!=8+BackupCatalog.REGIONS.length)throw invalid();
        for(int region:BackupCatalog.REGIONS)if(!keys.contains("fail_region_"+region))throw invalid();
    }

    /** Strict JSON subset used by the bridge: UTF-8, duplicate rejection, bounded depth, integer numbers. */
    private static final class Json {
        final String s; int i;
        Json(byte[] bytes) throws IOException {
            try { s=StandardCharsets.UTF_8.newDecoder().decode(java.nio.ByteBuffer.wrap(bytes)).toString(); }
            catch(Exception e){throw invalid();}
        }
        Object parse() throws IOException { Object v=value(0); ws(); if(i!=s.length())throw invalid(); return v; }
        void ws(){while(i<s.length() && " \r\n\t".indexOf(s.charAt(i))>=0)i++;}
        boolean take(char c){ws();if(i<s.length()&&s.charAt(i)==c){i++;return true;}return false;}
        Object value(int depth)throws IOException {
            if(depth>24)throw invalid(); ws(); if(i==s.length())throw invalid(); char c=s.charAt(i);
            if(c=='{'){i++; Map<String,Object> m=new LinkedHashMap<>(); if(take('}'))return m; do{ws();String k=str();if(k.startsWith("$")||m.containsKey(k)||!take(':'))throw invalid();m.put(k,value(depth+1));}while(take(','));if(!take('}'))throw invalid();return m;}
            if(c=='['){i++;List<Object>a=new ArrayList<>();if(take(']'))return a;do{a.add(value(depth+1));if(a.size()>16384)throw invalid();}while(take(','));if(!take(']'))throw invalid();return a;}
            if(c=='"')return str();
            for(String literal:new String[]{"true","false","null"})if(s.startsWith(literal,i)){i+=literal.length();return literal.equals("null")?null:Boolean.valueOf(literal);}
            int start=i;if(c=='-')i++;if(i>=s.length()||s.charAt(i)<'0'||s.charAt(i)>'9')throw invalid();
            if(s.charAt(i)=='0')i++;else while(i<s.length()&&s.charAt(i)>='0'&&s.charAt(i)<='9')i++;
            try{return Long.valueOf(s.substring(start,i));}catch(Exception e){throw invalid();}
        }
        String str()throws IOException {
            if(i>=s.length()||s.charAt(i++)!='"')throw invalid();StringBuilder b=new StringBuilder();
            while(i<s.length()){char c=s.charAt(i++);if(c=='"'){for(int j=0;j<b.length();j++){char u=b.charAt(j);if(Character.isHighSurrogate(u)){if(++j>=b.length()||!Character.isLowSurrogate(b.charAt(j)))throw invalid();}else if(Character.isLowSurrogate(u))throw invalid();}return b.toString();}if(c<32)throw invalid();if(c=='\\'){if(i==s.length())throw invalid();c=s.charAt(i++);int at="\"\\/bfnrt".indexOf(c);if(at>=0)c="\"\\/\b\f\n\r\t".charAt(at);else if(c=='u'){if(i+4>s.length())throw invalid();for(int j=i;j<i+4;j++)if(Character.digit(s.charAt(j),16)<0)throw invalid();try{c=(char)Integer.parseInt(s.substring(i,i+4),16);}catch(Exception e){throw invalid();}i+=4;}else throw invalid();}b.append(c);if(b.length()>65536)throw invalid();}throw invalid();
        }
    }
}
