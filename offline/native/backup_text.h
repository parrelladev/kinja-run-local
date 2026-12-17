#pragma once
// Texts of the native Backup panel in the 16 game languages, indexed by the
// original ConfigTool.CurrentLanguageIndex (LanguageType 0..15, the same order
// as the LanguageCfg columns). The game has no translation for this offline
// feature: these strings are written for the bridge and still need review by
// native speakers. Pure header for host tests.
namespace kinja {

constexpr const char* kOfflineDisplayVersion = "2.4.11";

enum class BackupText { kMenuButton, kTitle, kDescription, kExport, kImport, kFooter, kCaptureFailed, kVersionPrefix, kRevive, kCount };
constexpr int kBackupLanguageCount = 16;
constexpr int kBackupLanguageEnglish = 2;

// Order: zh-CN, zh-TW, en, ko, ja, de, fr, es, pt, ru, it, id, th, vi, ar, tr.
inline const char* backup_text(BackupText key, int language) {
    static const char* const table[static_cast<int>(BackupText::kCount)][kBackupLanguageCount] = {
        {"备份", "備份", "Backup", "백업", "バックアップ", "Sicherung", "Sauvegarde", "Copia",
         "Backup", "Резерв", "Backup", "Cadangan", "สำรอง", "Sao lưu", "نسخ احتياطي", "Yedek"},
        {"备份", "備份", "BACKUP", "백업", "バックアップ", "SICHERUNG", "SAUVEGARDE", "COPIA DE SEGURIDAD",
         "BACKUP", "РЕЗЕРВНАЯ КОПИЯ", "BACKUP", "CADANGAN", "สำรองข้อมูล", "SAO LƯU", "النسخ الاحتياطي", "YEDEKLEME"},
        {"保存并恢复你的\n游戏进度。", "儲存並還原你的\n遊戲進度。", "Save and restore your\nprogress data.",
         "진행 데이터를 저장하고\n복원하세요.", "進行データを保存して\n復元します。",
         "Speichere deinen Fortschritt\nund stelle ihn wieder her.", "Sauvegardez et restaurez\nvotre progression.",
         "Guarda y restaura tus\ndatos de progreso.", "Salve e restaure seus dados\nde progresso.",
         "Сохраняйте и восстанавливайте\nсвой прогресс.", "Salva e ripristina i dati\ndei tuoi progressi.",
         "Simpan dan pulihkan data\nprogresmu.", "บันทึกและกู้คืน\nข้อมูลความคืบหน้า", "Lưu và khôi phục\ndữ liệu tiến trình.",
         "احفظ بيانات تقدمك\nواستعدها.", "İlerleme verilerini\nkaydet ve geri yükle."},
        {"导出", "匯出", "Export", "내보내기", "エクスポート", "Exportieren", "Exporter", "Exportar",
         "Exportar", "Экспорт", "Esporta", "Ekspor", "ส่งออก", "Xuất", "تصدير", "Dışa aktar"},
        {"导入", "匯入", "Import", "가져오기", "インポート", "Importieren", "Importer", "Importar",
         "Importar", "Импорт", "Importa", "Impor", "นำเข้า", "Nhập", "استيراد", "İçe aktar"},
        {"导出备份以保存进度，\n导入备份以恢复进度。", "匯出備份以儲存進度，\n匯入備份以還原進度。",
         "Export a backup to save your\nprogress and import it to restore it.",
         "백업을 내보내 진행 상황을 저장하고\n가져오기로 복원하세요.", "バックアップをエクスポートして保存し、\nインポートで復元します。",
         "Exportiere eine Sicherung, um deinen\nFortschritt zu speichern, und importiere sie zum Wiederherstellen.",
         "Exportez une sauvegarde pour conserver\nvotre progression et importez-la pour la restaurer.",
         "Exporta una copia para guardar tu\nprogreso e impórtala para restaurarlo.",
         "Exporte um backup para salvar seu\nprogresso e importe para restaurá-lo.",
         "Экспортируйте копию, чтобы сохранить\nпрогресс, и импортируйте её для восстановления.",
         "Esporta un backup per salvare i tuoi\nprogressi e importalo per ripristinarli.",
         "Ekspor cadangan untuk menyimpan\nprogres dan impor untuk memulihkannya.",
         "ส่งออกข้อมูลสำรองเพื่อบันทึกความคืบหน้า\nและนำเข้าเพื่อกู้คืน",
         "Xuất bản sao lưu để lưu tiến trình\nvà nhập để khôi phục.",
         "صدّر نسخة احتياطية لحفظ تقدمك\nواستوردها لاستعادته.",
         "İlerlemeni kaydetmek için yedeği dışa aktar,\ngeri yüklemek için içe aktar."},
        {"无法读取游戏进度。", "無法讀取遊戲進度。", "Could not capture the game progress.",
         "게임 진행 상황을 가져올 수 없습니다.", "ゲームの進行状況を取得できませんでした。",
         "Der Spielfortschritt konnte nicht erfasst werden.", "Impossible de capturer la progression du jeu.",
         "No se pudo capturar el progreso del juego.", "Não foi possível capturar o progresso do jogo.",
         "Не удалось получить прогресс игры.", "Impossibile acquisire i progressi del gioco.",
         "Tidak dapat mengambil progres permainan.", "ไม่สามารถอ่านความคืบหน้าของเกมได้",
         "Không thể lấy tiến trình trò chơi.", "تعذر التقاط تقدم اللعبة.", "Oyun ilerlemesi alınamadı."},
        {"离线版本 ", "離線版本 ", "Offline version ", "오프라인 버전 ", "オフライン版 ",
         "Offline-Version ", "Version hors ligne ", "Versión sin conexión ", "Offline versão ",
         "Офлайн-версия ", "Versione offline ", "Versi offline ", "เวอร์ชันออฟไลน์ ",
         "Phiên bản ngoại tuyến ", "الإصدار دون اتصال ", "Çevrimdışı sürüm "},
        {"复活", "復活", "Revive", "부활", "復活", "Wiederbeleben", "Réanimer", "Revivir",
         "Reviver", "Воскреснуть", "Rianima", "Hidupkan lagi", "คืนชีพ", "Hồi sinh", "إحياء", "Diril"},
    };
    const int k = static_cast<int>(key);
    if (k < 0 || k >= static_cast<int>(BackupText::kCount)) return "";
    if (language < 0 || language >= kBackupLanguageCount) language = kBackupLanguageEnglish;
    return table[k][language];
}

}  // namespace kinja
