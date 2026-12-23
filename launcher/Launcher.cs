using System;
using System.IO;
using System.Linq;
using System.Diagnostics;
using System.Drawing;
using System.Threading;
using System.Threading.Tasks;
using System.Windows.Forms;
using System.Runtime.InteropServices;
using System.Reflection;

[assembly: AssemblyTitle("MelusinaSTG")]
[assembly: AssemblyProduct("MelusinaSTG")]
[assembly: AssemblyCompany("yeiben99")]
[assembly: AssemblyDescription("MelusinaSTG for Windows x64 by yeiben99")]
[assembly: AssemblyMetadata("Author", "yeiben99")]
[assembly: AssemblyVersion("1.0.0.0")]

namespace MelusinaSTG {
sealed partial class Launcher : Form {
    readonly string[] files=new string[2];
    readonly Button[] slot=new Button[2];
    readonly Button start=new Button(), folder=new Button(), languageButton=new Button(), back=new Button();
    int language,issue=-1,percent;
    bool ready,busy,playing,editing,localTools;
    bool Both { get {return files.All(s=>s!=null);} }
    bool Installed { get {return ready && !editing;} }
    string Preference { get { return Path.Combine(Builder.Home,"language.txt"); } }

    Launcher() {
        Text="MelusinaSTG  ·  Naious";
        Icon=Icon.ExtractAssociatedIcon(Application.ExecutablePath);
        AutoScaleMode=AutoScaleMode.None;
        FormBorderStyle=FormBorderStyle.FixedSingle;
        MaximizeBox=false;
        StartPosition=FormStartPosition.CenterScreen;
        DoubleBuffered=true;
        BackColor=Night;
        AllowDrop=true;
        var bounds=Screen.FromPoint(Cursor.Position).WorkingArea;
        using(var g=CreateGraphics()) scale=Math.Min(g.DpiX/96f,Math.Min((bounds.Width-32f)/W,(bounds.Height-52f)/H));
        ClientSize=new Size(Unit(W),Unit(H));
        if(File.Exists(Preference)) {
            int n=Array.IndexOf(Languages,File.ReadAllText(Preference).Trim());
            if(n>=0)language=n;
        }
        ready=Builder.Ready();
        if(ready && !Builder.Running())Builder.EnsureAlbum(Builder.PC);
        localTools=Builder.HasTools();
        for(int i=0;i<2;i++){
            int id=i;
            slot[id]=new Button();
            Configure(slot[id],66+438*i,418,390,44,()=>Choose(id));
        }
        Configure(start,317,548,326,56,Start);
        Configure(folder,44,625,181,38,OpenFolder);
        Configure(languageButton,735,625,181,38,MenuLanguage);
        Configure(back,376,625,208,38,()=>{editing=!editing;files[0]=files[1]=null;issue=-1;RefreshState();});
        AcceptButton=start;
        DragEnter+=(s,e)=>e.Effect=CanDrop(e)?DragDropEffects.Copy:DragDropEffects.None;
        DragDrop+=(s,e)=>{if(CanDrop(e))Import((string[])e.Data.GetData(DataFormats.FileDrop));};
        FormClosing+=(s,e)=>e.Cancel=busy;
        RefreshState();
    }
    bool CanDrop(DragEventArgs e) {
        return !busy && !playing && e.Data.GetDataPresent(DataFormats.FileDrop);
    }
    void RefreshState() {
        for(int i=0;i<2;i++){
            slot[i].Visible=!Installed;
            slot[i].Text=T(files[i]==null?5:6);
            slot[i].Enabled=!busy&&!playing;
        }
        start.Text=playing?T(25):busy?percent+"%":T(Installed?8:7);
        start.Enabled=!busy&&!playing&&(Installed||Both);
        folder.Text=T(9);
        languageButton.Text=Languages[language]+"   ▾";
        back.Text=T(editing?27:26);
        back.Visible=ready&&!busy&&!playing;
        if(!busy && !playing && start.Enabled && ActiveControl==null)ActiveControl=start;
        Invalidate(true);
    }
    int Phase() {
        return percent<3?16:percent<21?17:percent<36?18:percent<63?19:
            percent<86?20:percent<94?18:21;
    }
    void OpenFolder() {
        Directory.CreateDirectory(Builder.Home);
        Process.Start(new ProcessStartInfo(Builder.Home){UseShellExecute=true});
    }
    void MenuLanguage() {
        var menu=new ContextMenuStrip();
        for(int i=0;i<Languages.Length;i++) {
            int id=i;
            var item=new ToolStripMenuItem(Languages[i]){Checked=i==language};
            item.Click+=(s,e)=>{
                language=id;
                Directory.CreateDirectory(Builder.Home);
                File.WriteAllText(Preference,Languages[id]);
                RefreshState();
            };
            menu.Items.Add(item);
        }
        menu.Closed+=(s,e)=>BeginInvoke(new Action(menu.Dispose));
        menu.Show(languageButton,new Point(languageButton.Width,0),ToolStripDropDownDirection.AboveLeft);
    }
    void Choose(int id) {
        using(var dlg=new OpenFileDialog{Title=T(1)+" "+id,Multiselect=true,
            Filter="X68000 (*.xdf, *.img, *.hdm)|*.xdf;*.img;*.hdm|*.*|*.*",RestoreDirectory=true}) {
            if(dlg.ShowDialog(this)==DialogResult.OK)Import(dlg.FileNames);
        }
    }
    void Import(string[] paths) {
        issue=-1;
        var seen=new bool[2];
        foreach(string file in paths) {
            int id=-1;
            try { id=Builder.Detect(file); }
            catch(IOException) {} catch(UnauthorizedAccessException) {} catch(ArgumentException) {}
            if(id<0){issue=13;continue;}
            if(seen[id]||files[id]!=null && files[1-id]==null && paths.Length==1)issue=14;
            seen[id]=true;
            files[id]=Path.GetFullPath(file);
            editing=true;
        }
        RefreshState();
        if(Both && issue<0) start.Focus();
    }
    async void Start() {
        if(busy||playing||(!Installed&&!Both))return;
        if(Builder.Running()){issue=15;RefreshState();return;}
        issue=-1;
        if(!Installed) {
            busy=true;percent=0;RefreshState();
            try {
                await Task.Run(()=>Builder.Build(files,value=>BeginInvoke(new Action(()=>{
                    percent=value;RefreshState();
                }))));
                ready=Builder.Ready();
                if(!ready)throw new IOException("Incomplete installation.");
                editing=false;files[0]=files[1]=null;
            } catch(Exception error) {
                issue=22;
                try {
                    Directory.CreateDirectory(Builder.Home);
                    File.AppendAllText(Builder.Log,Environment.NewLine+error.Message+Environment.NewLine);
                } catch(IOException) {} catch(UnauthorizedAccessException) {}
            } finally {busy=false;localTools=Builder.HasTools();RefreshState();}
            if(issue>=0)return;
        }
        try {
            playing=true;RefreshState();
            using(var game=Process.Start(new ProcessStartInfo(Builder.Game){
                WorkingDirectory=Builder.PC,UseShellExecute=false})) {
                Hide();
                await Task.Run(()=>game.WaitForExit());
                if(game.ExitCode!=0)throw new IOException("Game exited with code "+game.ExitCode);
            }
        } catch(Exception error) {
            issue=22; File.AppendAllText(Builder.Log,Environment.NewLine+error.Message);
        } finally {playing=false;Show();Activate();RefreshState();}
    }

    [DllImport("user32.dll")] static extern bool SetProcessDPIAware();
    [STAThread] static int Main(string[] args) {
        SetProcessDPIAware();
        Application.EnableVisualStyles();
        Application.SetCompatibleTextRenderingDefault(false);
        try {
            bool first;
            using(var gate=new Mutex(true,@"Local\MelusinaSTG",out first)) {
                if(!first)return 4;
                using(var window=new Launcher()){
                    if(args.Length>0)window.Import(args);
                    Application.Run(window);
                }
            }
            return 0;
        } catch(Exception error) {
            MessageBox.Show(error.Message,"MelusinaSTG",MessageBoxButtons.OK,MessageBoxIcon.Error);
            return 1;
        }
    }
}
}
