// Read-only reader for the portable PDB shipped in the APK.
// Usage: PdbMap <apk> <out.json>
// Emits, per MethodDef RID: source document, first/last line and local variable names,
// plus the document list and whether any source is embedded.
using System.IO.Compression;
using System.Reflection.Metadata;
using System.Reflection.Metadata.Ecma335;
using System.Text.Json;

var apk = args[0];
var outPath = args[1];
using var zip = ZipFile.OpenRead(apk);
var entry = zip.GetEntry("assets/bin/Data/Managed/Assembly-CSharp.pdb");
var ms = new MemoryStream();
using (var s = entry.Open()) s.CopyTo(ms);
ms.Position = 0;
using var prov = MetadataReaderProvider.FromPortablePdbStream(ms);
var r = prov.GetMetadataReader();

var embeddedSourceGuid = new Guid("0E8A571B-6926-466E-B4AD-8AB04611F5FE");
var docs = new List<object>();
int embedded = 0;
foreach (var dh in r.Documents)
{
    var d = r.GetDocument(dh);
    var name = r.GetString(d.Name);
    bool emb = false;
    foreach (var cdi in r.GetCustomDebugInformation(dh))
        if (r.GetGuid(r.GetCustomDebugInformation(cdi).Kind) == embeddedSourceGuid) emb = true;
    if (emb) embedded++;
    docs.Add(new { rid = MetadataTokens.GetRowNumber(dh), name, embedded = emb });
}

// locals per method via LocalScope
var locals = new Dictionary<int, List<string>>();
foreach (var sh in r.LocalScopes)
{
    var sc = r.GetLocalScope(sh);
    int m = MetadataTokens.GetRowNumber(sc.Method);
    foreach (var lh in sc.GetLocalVariables())
    {
        var lv = r.GetLocalVariable(lh);
        if (!locals.TryGetValue(m, out var l)) locals[m] = l = new List<string>();
        l.Add(r.GetString(lv.Name));
    }
}

var methods = new List<object>();
foreach (var mh in r.MethodDebugInformation)
{
    var mdi = r.GetMethodDebugInformation(mh);
    int rid = MetadataTokens.GetRowNumber(mh);
    int docRid = 0, first = 0, last = 0;
    if (!mdi.Document.IsNil) docRid = MetadataTokens.GetRowNumber(mdi.Document);
    if (!mdi.SequencePointsBlob.IsNil)
    {
        foreach (var sp in mdi.GetSequencePoints())
        {
            if (docRid == 0 && !sp.Document.IsNil) docRid = MetadataTokens.GetRowNumber(sp.Document);
            if (sp.IsHidden) continue;
            if (first == 0 || sp.StartLine < first) first = sp.StartLine;
            if (sp.EndLine > last) last = sp.EndLine;
        }
    }
    locals.TryGetValue(rid, out var lv);
    if (docRid == 0 && lv == null) continue;
    methods.Add(new { rid, doc = docRid, first, last, locals = lv });
}

var result = new
{
    methodDebugRows = r.MethodDebugInformation.Count,
    documents = docs.Count,
    embeddedSources = embedded,
    localScopes = r.LocalScopes.Count,
    docs,
    methods,
};
File.WriteAllText(outPath, JsonSerializer.Serialize(result));
Console.WriteLine($"rows={r.MethodDebugInformation.Count} docs={docs.Count} embedded={embedded} scopes={r.LocalScopes.Count} methodsWithInfo={methods.Count}");
