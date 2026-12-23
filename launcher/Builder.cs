using System;
using System.IO;
using System.IO.Compression;
using System.Diagnostics;
using System.Net;
using System.Reflection;
using System.Security.Cryptography;
using System.Text;
using System.Linq;

namespace MelusinaSTG {
internal static class Builder {
    internal static readonly string Root = AppDomain.CurrentDomain.BaseDirectory;
    internal static string Home = Path.Combine(Environment.GetFolderPath(
        Environment.SpecialFolder.LocalApplicationData), "MelusinaSTG");
    internal static string PC { get { return Path.Combine(Home, "PC"); } }
    internal static string Game { get { return Path.Combine(PC, "Naious.exe"); } }
    internal static string Log { get { return Path.Combine(Home, "build.log"); } }
    internal static string Tools { get { return Path.Combine(Home, "Tools"); } }
    internal static readonly string[] Disks = Lines("disks.txt");
    internal static readonly string Revision = Lines("revision.txt")[0];
    static readonly string[] Required = {"Naious.exe","SDL2.dll","Naious.map","Naious.rush","Naious.dat"};

    static Stream Resource(string name) {
        return Assembly.GetExecutingAssembly().GetManifestResourceStream(name);
    }
    static string[] Lines(string name) {
        using (var file = new StreamReader(Resource(name)))
            return file.ReadToEnd().Split(new[]{'\n','\r'},StringSplitOptions.RemoveEmptyEntries);
    }
    static string Digest(Stream input) {
        using (var hash = SHA256.Create())
            return BitConverter.ToString(hash.ComputeHash(input)).Replace("-","").ToLowerInvariant();
    }
    static string Digest(string path) {
        using (var file = File.OpenRead(path)) return Digest(file);
    }
    internal static int Detect(string path) {
        var file = new FileInfo(path);
        if (!file.Exists || file.Length != 1261568) return -1;
        return Array.IndexOf(Disks,Digest(path));
    }
    internal static bool Ready() {
        string marker = Path.Combine(PC,"install.txt");
        if (!File.Exists(marker)) return false;
        string[] lines = File.ReadAllLines(marker);
        return lines.Length == Required.Length+1 && lines[0] == Revision &&
            Required.Select((s,i) => File.Exists(Path.Combine(PC,s)) &&
                Digest(Path.Combine(PC,s)) == lines[i+1]).All(v => v);
    }
    internal static bool Running() {
        foreach (Process item in Process.GetProcessesByName("Naious"))
            using (item) {
                try { if (String.Equals(item.MainModule.FileName,Game,StringComparison.OrdinalIgnoreCase)) return true; }
                catch (InvalidOperationException) {}
                catch (System.ComponentModel.Win32Exception) { return true; }
            }
        return false;
    }
    static void Unpack(Stream stream,string destination,bool compiler) {
        using (var zip = new ZipArchive(stream,ZipArchiveMode.Read)) {
            foreach (var item in zip.Entries) {
                if (item.Name.Length==0) continue;
                string name=item.FullName;
                if (compiler) {
                    name=name.Substring(name.IndexOf('/')+1);
                    if (!name.StartsWith("include/") && !name.StartsWith("lib/clang/") &&
                        !name.StartsWith("x86_64-w64-mingw32/lib/") &&
                        !name.StartsWith("bin/")) continue;
                }
                string output=Path.GetFullPath(Path.Combine(destination,name));
                if (!output.StartsWith(destination+Path.DirectorySeparatorChar,StringComparison.OrdinalIgnoreCase))
                    throw new InvalidDataException("Invalid archive entry.");
                Directory.CreateDirectory(Path.GetDirectoryName(output));
                using (var input=item.Open())
                using (var file=new FileStream(output,FileMode.CreateNew,FileAccess.Write))
                    input.CopyTo(file);
            }
        }
    }
    internal static bool HasTools() {
        return Lines("tools.lock").All(line=>{
            var fields=line.Split('|');
            return File.Exists(Path.Combine(Root,"offline",fields[0]+".zip")) ||
                   File.Exists(Path.Combine(Tools,fields[2]+".zip"));
        });
    }
    static void Tool(string line, string work, Action<int> progress) {
        string[] fields=line.Split('|');
        string id=fields[0], target=Path.Combine(work,id);
        string offline=Path.Combine(Root,"offline",id+".zip");
        string file=Path.Combine(Tools,fields[2]+".zip");
        if (File.Exists(offline)) file=offline;
        if (!File.Exists(file) || (file!=offline && Digest(file)!=fields[2])) {
            string temporary=Path.Combine(work,id+".zip");
            using (var client=new WebClient()) {
                client.Headers[HttpRequestHeader.UserAgent]="MelusinaSTG/1.0";
                client.DownloadFile(fields[1],temporary);
            }
            if (Digest(temporary)!=fields[2]) throw new InvalidDataException("Tool download did not match the manifest.");
            File.Copy(temporary,file,true);
        }
        using (var input=File.OpenRead(file)) {
            if (Digest(input)!=fields[2]) throw new InvalidDataException("Unexpected "+id+".zip. Check the offline folder.");
            input.Position=0;
            Unpack(input,target,id=="compiler");
        }
        progress(id=="compiler"?16:20);
    }
    static void Compile(string work, Action<int> progress) {
        string compiler=Path.Combine(work,@"compiler\bin");
        var info=new ProcessStartInfo(Path.Combine(work,@"python\python.exe"),
            "-X utf8 -B -u source\\build.py disk0.xdf disk1.xdf") {
            WorkingDirectory=work, UseShellExecute=false, CreateNoWindow=true,
            RedirectStandardOutput=true, RedirectStandardError=true,
            StandardOutputEncoding=Encoding.UTF8, StandardErrorEncoding=Encoding.UTF8
        };
        info.EnvironmentVariables["MINGW_BIN"]=compiler;
        info.EnvironmentVariables["PATH"]=compiler+";"+Environment.SystemDirectory+";"+Environment.GetFolderPath(Environment.SpecialFolder.Windows);
        using (var log=new StreamWriter(Log,false,Encoding.UTF8){AutoFlush=true})
        using (var child=new Process{StartInfo=info}) {
            DataReceivedEventHandler write=(s,e)=>{
                if (e.Data==null) return;
                int value;
                if (e.Data.StartsWith("PROGRESS ") && int.TryParse(e.Data.Substring(9),out value)) {
                    progress(value); return;
                }
                lock(log) log.WriteLine(e.Data.Replace(work,".").Replace(Home,"<local>"));
            };
            child.OutputDataReceived+=write;
            child.ErrorDataReceived+=write;
            child.Start();
            child.BeginOutputReadLine();
            child.BeginErrorReadLine();
            child.WaitForExit();
            if (child.ExitCode!=0) throw new InvalidDataException("Compilation failed. See build.log.");
        }
    }
    static void CopyTree(string from, string to) {
        if (!Directory.Exists(from)) return;
        Directory.CreateDirectory(to);
        foreach (string f in Directory.GetFiles(from))
            File.Copy(f,Path.Combine(to,Path.GetFileName(f)),true);
        foreach (string d in Directory.GetDirectories(from)) {
            if ((File.GetAttributes(d)&FileAttributes.ReparsePoint)!=0) continue;
            CopyTree(d,Path.Combine(to,Path.GetFileName(d)));
        }
    }
    static bool AlbumReady(string directory) {
        foreach (string row in Lines("BigBand.lock")) {
            string[] item=row.Split('|');
            string path=Path.Combine(directory,item[1]);
            if(!File.Exists(path) || Digest(path)!=item[0])return false;
        }
        return true;
    }
    internal static void EnsureAlbum(string pc) {
        string music=Path.Combine(pc,"Music"),album=Path.Combine(music,"Big Band");
        if(AlbumReady(album))return;
        if(Running())throw new IOException("Close Naious before installing music.");
        Directory.CreateDirectory(music);
        string id=Guid.NewGuid().ToString("N");
        string next=Path.Combine(music,"install-"+id),previous=Path.Combine(music,"previous-"+id);
        try {
            using(var zip=Resource("BigBand.zip"))Unpack(zip,next,false);
            if(!AlbumReady(next))throw new InvalidDataException("Big Band verification failed.");
            if(Directory.Exists(album))Directory.Move(album,previous);
            try { Directory.Move(next,album); }
            catch {
                if(Directory.Exists(previous)&&!Directory.Exists(album))Directory.Move(previous,album);
                throw;
            }
        } finally {
            if(Directory.Exists(next))Directory.Delete(next,true);
        }
    }
    static void Install(string work) {
        if (Running()) throw new IOException("Close Naious before rebuilding.");
        string next=Path.Combine(work,"PC"), old=Path.Combine(Home,"previous-"+Guid.NewGuid().ToString("N"));
        foreach (string name in Required)
            if (!File.Exists(Path.Combine(next,name))) throw new InvalidDataException("Missing "+name);
        foreach (string name in new[]{"display.ini","rankings.txt"}) {
            string path=Path.Combine(PC,name);
            if (File.Exists(path)) File.Copy(path,Path.Combine(next,name));
        }
        foreach (string name in new[]{"Replays","Music"})
            CopyTree(Path.Combine(PC,name),Path.Combine(next,name));
        EnsureAlbum(next);
        File.WriteAllLines(Path.Combine(next,"install.txt"),
            new[]{Revision}.Concat(Required.Select(s=>Digest(Path.Combine(next,s)))));
        if (Directory.Exists(PC)) Directory.Move(PC,old);
        try { Directory.Move(next,PC); }
        catch {
            if (Directory.Exists(old) && !Directory.Exists(PC)) Directory.Move(old,PC);
            throw;
        }
    }
    internal static void Build(string[] files, Action<int> progress) {
        if (Running()) throw new IOException("Close Naious before rebuilding.");
        Directory.CreateDirectory(Tools);
        string work=Path.Combine(Home,"build-"+Guid.NewGuid().ToString("N"));
        Directory.CreateDirectory(work);
        try {
            progress(1);
            for (int i=0;i<2;i++) {
                if (Detect(files[i])!=i) throw new InvalidDataException("Re-select disk "+i+".");
                File.Copy(files[i],Path.Combine(work,"disk"+i+".xdf"));
            }
            using (var source=Resource("source.zip")) Unpack(source,Path.Combine(work,"source"),false);
            progress(3);
            foreach (var line in Lines("tools.lock")) Tool(line,work,progress);
            Compile(work,progress);
            progress(96);
            Install(work);
            progress(100);
        } finally {
            try { Directory.Delete(work,true); }
            catch(IOException) {}
            catch(UnauthorizedAccessException) {}
        }
    }
}
}
