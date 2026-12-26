// OVERRIDE setup and online/offline switch. Double-click: finds GTA, backs up saves, adds the menu. After that it turns the menu on and off.
// Also: Switch.exe on|off|status|remove|update|autoupdate [--game "folder"] [--saves "folder"] prints the result, for testing.
using System;
using System.Collections.Generic;
using System.ComponentModel;
using System.Diagnostics;
using System.Drawing;
using System.IO;
using System.IO.MemoryMappedFiles;
using System.Linq;
using System.Net;
using System.Reflection;
using System.Security.Cryptography;
using System.Text;
using System.Text.RegularExpressions;
using System.Threading;
using System.Windows.Forms;
using Microsoft.Win32;

[assembly: AssemblyTitle("OVERRIDE")]
[assembly: AssemblyProduct("OVERRIDE story mode menu")]
[assembly: AssemblyVersion("1.4.0.0")]

class Problem : Exception { public Problem(string text) : base(text) { } }

static partial class Mod {
    // A build can add files of its own.
    static partial void ExtraOn(string game);
    static partial void ExtraOff(string game);
    static partial void ExtraLink(LinkLabel link, string game, Action<string> done);
    public static void SetUpLink(LinkLabel link, string game, Action<string> done) { ExtraLink(link, game, done); }
    public const string Exe = "GTA5_Enhanced.exe", Version = "1.0.1158.16", AppName = "OVERRIDE On-Off.exe";
    const string ExeHash = "b48e80f5fc899eb89e5dcc9f3b68e9551cc8dcfac78b2a940b207e569e9987ea";
    static readonly string[] Files = { "ScriptHookV.dll", "dinput8.dll", "NativeTranslation_CE_enhanced-1.0.1158.16.shce.bin", "Override.asi" };
    // Other names mods use to get loaded. The game ships none of these.
    static readonly string[] Loaders = { "dinput8.dll", "ScriptHookV.dll", "dsound.dll", "xinput1_4.dll", "version.dll", "winmm.dll", "winhttp.dll", "wininet.dll", "dxgi.dll", "d3d12.dll" };
    public static string Saves = Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.MyDocuments), "Rockstar Games", "GTAV Enhanced", "Profiles");

    static byte[] Data(string name) {
        using (var s = Assembly.GetExecutingAssembly().GetManifestResourceStream(name)) { var b = new byte[s.Length]; for (int n = 0; n < b.Length;) n += s.Read(b, n, b.Length - n); return b; }
    }
    static string Hash(byte[] data) { using (var sha = SHA256.Create()) return BitConverter.ToString(sha.ComputeHash(data)).Replace("-", ""); }
    static string HashFile(string path) { using (var sha = SHA256.Create()) using (var f = File.OpenRead(path)) return BitConverter.ToString(sha.ComputeHash(f)).Replace("-", "").ToLowerInvariant(); }

    public static string Find() {
        var places = new List<string> { AppDomain.CurrentDomain.BaseDirectory };
        using (var hklm = RegistryKey.OpenBaseKey(RegistryHive.LocalMachine, RegistryView.Registry32)) {
            using (var k = hklm.OpenSubKey(@"SOFTWARE\Rockstar Games\GTAV Enhanced"))
                if (k != null) places.AddRange(k.GetValueNames().Where(n => n.StartsWith("InstallFolder")).Select(n => k.GetValue(n) as string));
            using (var k = hklm.OpenSubKey(@"SOFTWARE\Valve\Steam")) {
                var steam = k == null ? null : k.GetValue("InstallPath") as string;
                if (steam != null) {
                    var list = Path.Combine(steam, "steamapps", "libraryfolders.vdf");
                    var libraries = File.Exists(list) ? Regex.Matches(File.ReadAllText(list), "\"path\"\\s+\"([^\"]+)\"").Cast<Match>().Select(m => m.Groups[1].Value.Replace(@"\\", @"\")) : new[] { steam };
                    places.AddRange(libraries.Select(l => Path.Combine(l, "steamapps", "common", "Grand Theft Auto V Enhanced")));
                }
            }
        }
        var epic = Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.CommonApplicationData), @"Epic\EpicGamesLauncher\Data\Manifests");
        if (Directory.Exists(epic))
            foreach (var item in Directory.GetFiles(epic, "*.item")) {
                var m = Regex.Match(File.ReadAllText(item), "\"InstallLocation\"\\s*:\\s*\"([^\"]+)\"");
                if (m.Success) places.Add(m.Groups[1].Value.Replace(@"\\", @"\"));
            }
        return places.Where(p => !string.IsNullOrEmpty(p)).Select(p => p.TrimEnd('\\')).FirstOrDefault(p => { try { return File.Exists(Path.Combine(p, Exe)); } catch (ArgumentException) { return false; } });
    }
    public static bool IsOn(string game) { return Files.All(f => File.Exists(Path.Combine(game, f))); }
    static bool Ours(string path, string name) { return Hash(File.ReadAllBytes(path)) == Hash(Data(name)); }
    // Only the game in this folder counts. If Windows won't say where a running one is, assume it's this one.
    public static bool Running(string game) {
        return Process.GetProcessesByName("GTA5_Enhanced").Any(p => {
            try { return p.MainModule.FileName.StartsWith(Path.GetFullPath(game).TrimEnd('\\') + "\\", StringComparison.OrdinalIgnoreCase); } catch (Exception) { return true; }
        });
    }
    static void NotRunning(string game) { if (Running(game)) throw new Problem("Close GTA first, then press the button again."); }

    static string BackUp() {
        if (!Directory.Exists(Saves)) return "";
        var root = Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.MyDocuments), "OVERRIDE save backups");
        var target = Path.Combine(root, DateTime.Now.ToString("yyyy-MM-dd HHmm ss"));
        foreach (var file in Directory.GetFiles(Saves, "*", SearchOption.AllDirectories)) {
            var copy = target + file.Substring(Saves.Length);
            Directory.CreateDirectory(Path.GetDirectoryName(copy));
            File.Copy(file, copy, true);
        }
        return Directory.Exists(target) ? " Saves backed up to Documents\\OVERRIDE save backups." : "";
    }
    // A quiet update and a button press must never mix, or menu files could be left behind before you go Online.
    static string Alone(Func<string> job) {
        using (var turn = new Mutex(false, "OVERRIDE menu files")) {
            try { if (!turn.WaitOne(20000)) throw new Problem("The menu is still updating. Try again in a moment."); } catch (AbandonedMutexException) { }
            try { return job(); } finally { turn.ReleaseMutex(); }
        }
    }
    public static string TurnOn(string game) { return Alone(() => TurnOnNow(game)); }
    public static string TurnOff(string game) { return Alone(() => TurnOffNow(game)); }
    static string TurnOnNow(string game) {
        NotRunning(game);
        var exe = Path.Combine(game, Exe);
        if (!File.Exists(exe)) throw new Problem("GTA V Enhanced isn't in that folder.");
        if (HashFile(exe) != ExeHash) {
            var yours = FileVersionInfo.GetVersionInfo(exe).FileVersion;
            throw new Problem(yours == Version ? "Your GTA is the right version but not the same file this menu was made for. It won't work, so nothing was changed."
                : "Your GTA is version " + yours + ". This menu only works on " + Version + ", so nothing was changed.");
        }
        // Someone else's loader can't share the folder with ours, and we won't overwrite it.
        foreach (var f in Files.Where(f => f.EndsWith(".dll"))) {
            var path = Path.Combine(game, f);
            if (File.Exists(path) && !Ours(path, f) && !File.Exists(Path.Combine(game, "Override.asi"))) throw new Problem("You already have another mod loader (" + f + "). Remove it first. Nothing was changed.");
        }
        var saved = BackUp();
        ExtraOn(game);
        foreach (var f in Files) File.WriteAllBytes(Path.Combine(game, f), Data(f));
        File.WriteAllBytes(Path.Combine(game, "Override licenses.txt"), Data("licenses.txt"));
        CopyApp(game);
        return "Menu is on." + saved;
    }
    static void CopyApp(string game) {
        var me = Application.ExecutablePath; var home = Path.Combine(game, AppName);
        if (!string.Equals(me, home, StringComparison.OrdinalIgnoreCase)) File.Copy(me, home, true);
    }
    // Run by a freshly downloaded version: replaces the old one, and leaves the menu on or off as it was.
    public static string Update(string game) {
        return Alone(() => {
            NotRunning(game);
            if (IsOn(game)) return TurnOnNow(game);
            CopyApp(game);
            return "Updated.";
        });
    }
    static string TurnOffNow(string game) {
        NotRunning(game);
        ExtraOff(game);
        // Without Override.asi, any loader in there belongs to another mod. It's last in Files, so a half-done removal can be finished.
        if (File.Exists(Path.Combine(game, "Override.asi")))
            foreach (var f in Files) File.Delete(Path.Combine(game, f));  // settings in Override.ini stay for next time
        return "Menu is off.";
    }
    // Anything else in the game folder that could get someone banned Online.
    public static string[] OtherMods(string game) {
        return Directory.GetFiles(game).Select(Path.GetFileName).Where(f => f.EndsWith(".asi", StringComparison.OrdinalIgnoreCase) || Loaders.Contains(f, StringComparer.OrdinalIgnoreCase)).ToArray();
    }
    public static void Shortcut(string game) {
        dynamic shell = Activator.CreateInstance(Type.GetTypeFromProgID("WScript.Shell"));
        dynamic link = shell.CreateShortcut(ShortcutPath);
        link.TargetPath = Path.Combine(game, AppName); link.WorkingDirectory = game; link.Description = "Turn the GTA menu on or off"; link.Save();
    }
    public static string ShortcutPath { get { return Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.DesktopDirectory), "GTA Menu On-Off.lnk"); } }
    public static string Remove(string game) {
        TurnOff(game);
        foreach (var f in new[] { "Override.ini", "Override licenses.txt", "ScriptHookV-CE.log" }) File.Delete(Path.Combine(game, f));
        var app = Path.Combine(game, AppName);
        if (File.Exists(ShortcutPath)) {            // only ours: it could point at another copy of the game
            dynamic shell = Activator.CreateInstance(Type.GetTypeFromProgID("WScript.Shell"));
            if (string.Equals((string)shell.CreateShortcut(ShortcutPath).TargetPath, app, StringComparison.OrdinalIgnoreCase)) File.Delete(ShortcutPath);
        }
        if (!string.Equals(Application.ExecutablePath, app, StringComparison.OrdinalIgnoreCase)) File.Delete(app);
        return "Everything is removed. Your save backups are still in Documents.";
    }
}

// Looks for a newer release on GitHub. Only in builds that say where to look (update.txt).
static partial class Updates {
    public static string Feed;
    // A build can get its updates from somewhere else.
    static partial void Other(Version mine, ref string file);
    static string Text(string url) {
        // GitHub needs TLS 1.2, which this .NET doesn't pick by itself, and a user agent.
        ServicePointManager.SecurityProtocol = SecurityProtocolType.Tls12;
        using (var web = new WebClient()) { web.Headers[HttpRequestHeader.UserAgent] = "override-menu"; return web.DownloadString(url); }
    }
    static string Field(string json, string name) { var m = Regex.Match(json, "\"" + name + "\"\\s*:\\s*\"([^\"]+)\""); return m.Success ? m.Groups[1].Value : ""; }
    // Returns the path of a checked download, or null when there's nothing newer.
    public static string Get(Action<string> found) {
        var mine = Assembly.GetExecutingAssembly().GetName().Version;
        string other = null;
        Other(mine, ref other);
        if (other != null || Feed == null) return other;
        var json = Text(Feed);
        Version latest;
        if (!Version.TryParse(Field(json, "tag_name").TrimStart('v') + ".0", out latest) || latest <= mine) return null;
        var asset = Regex.Match(json, "\"assets\"\\s*:\\s*\\[(.*)\\]", RegexOptions.Singleline).Groups[1].Value;
        var url = Field(asset, "browser_download_url"); var hash = Field(asset, "digest");
        if (!hash.StartsWith("sha256:") || !(url.StartsWith("https://github.com/") || new Uri(Feed).IsLoopback)) return null;
        found(latest.ToString(3));
        var folder = Path.Combine(Path.GetTempPath(), "override-update-" + Guid.NewGuid().ToString("N"));
        Directory.CreateDirectory(folder);
        var file = Path.Combine(folder, "OVERRIDE update.exe");
        using (var web = new WebClient()) { web.Headers[HttpRequestHeader.UserAgent] = "override-menu"; web.DownloadFile(url, file); }
        using (var sha = SHA256.Create()) using (var f = File.OpenRead(file))
            if (!string.Equals(BitConverter.ToString(sha.ComputeHash(f)).Replace("-", ""), hash.Substring(7), StringComparison.OrdinalIgnoreCase)) throw new IOException("The download was damaged.");
        return file;
    }
}

class Window : Form {
    static readonly Color Back = Color.FromArgb(14, 16, 20), Panel_ = Color.FromArgb(24, 27, 33), Amber = Color.FromArgb(255, 178, 36), Dim = Color.FromArgb(160, 166, 177), White_ = Color.FromArgb(236, 238, 242);
    readonly Label state = new Label(), steps = new Label(), note = new Label();
    readonly Button main = new Button();
    readonly LinkLabel folder = new LinkLabel(), remove = new LinkLabel(), extra = new LinkLabel();
    readonly bool setUp;
    string game;

    public Window(string found, bool setUpNow) {
        game = found; setUp = setUpNow;
        Text = "OVERRIDE"; BackColor = Back; ForeColor = White_; Font = new Font("Segoe UI", 10.5f);
        SuspendLayout();
        FormBorderStyle = FormBorderStyle.FixedSingle; MaximizeBox = false; StartPosition = FormStartPosition.CenterScreen; ClientSize = new Size(520, 516);
        var title = new Label { Text = "OVERRIDE", Font = new Font("Segoe UI Semibold", 22), Location = new Point(24, 16), AutoSize = true };
        var bar = new Panel { BackColor = Amber, Location = new Point(0, 70), Size = new Size(520, 3) };
        state.SetBounds(24, 88, 472, 34); state.Font = new Font("Segoe UI Semibold", 15);
        note.SetBounds(24, 124, 472, 62); note.ForeColor = Dim;
        main.SetBounds(24, 192, 472, 58); main.FlatStyle = FlatStyle.Flat; main.FlatAppearance.BorderSize = 0; main.BackColor = Amber; main.ForeColor = Color.Black; main.Font = new Font("Segoe UI Semibold", 13);
        steps.SetBounds(24, 266, 472, 200); steps.BackColor = Panel_; steps.Padding = new Padding(14, 10, 14, 10);
        foreach (var l in new[] { folder, remove, extra }) { l.LinkColor = Dim; l.ActiveLinkColor = Amber; l.AutoSize = true; }
        folder.Text = "Choose GTA folder"; folder.Location = new Point(24, 480); remove.Text = "Remove everything"; remove.Location = new Point(368, 480); extra.Location = new Point(178, 480);
        Controls.AddRange(new Control[] { title, bar, state, note, main, steps, folder, remove, extra });
        AutoScaleDimensions = new SizeF(96, 96); AutoScaleMode = AutoScaleMode.Dpi;      // last, so it scales everything above
        ResumeLayout(false); PerformLayout();
        AcceptButton = main;
        main.Click += delegate { if (game == null) Pick(); else Do(Mod.IsOn(game) ? "off" : "on"); };
        folder.LinkClicked += delegate { Pick(); };
        remove.LinkClicked += delegate { if (MessageBox.Show(this, "Take the menu and its settings out of GTA?", "OVERRIDE", MessageBoxButtons.YesNo) == DialogResult.Yes) Do("remove"); };
        Draw("");
        Mod.SetUpLink(extra, game, Draw);
        Shown += delegate {
            if (setUpNow && game != null) Do("on");
            ThreadPool.QueueUserWorkItem(delegate { CheckForUpdate(); });
        };
    }
    void Say(string text) { if (IsHandleCreated && !IsDisposed) BeginInvoke((Action)delegate { note.Text = text; }); }
    void CheckForUpdate() {
        try {
            if (game == null || Mod.Running(game)) return;
            var file = Updates.Get(v => Say("Getting version " + v + "..."));
            if (file == null) return;
            Process.Start(new ProcessStartInfo(file, "update --game \"" + game + "\" --saves \"" + Mod.Saves + "\" --wait " + Process.GetCurrentProcess().Id) { UseShellExecute = false });
            BeginInvoke((Action)Close);
        } catch (Exception e) {                 // no internet, GitHub down: the version you have still works
            if (!(e is WebException)) Say("Couldn't update: " + e.Message);
        }
    }
    void Pick() {
        // A file dialog, because people can paste the folder's address into it.
        using (var d = new OpenFileDialog { Title = "Paste the folder here, press Enter, then double-click " + Mod.Exe, Filter = "GTA V|GTA5*.exe" })
            if (d.ShowDialog(this) == DialogResult.OK) {
                var folderPicked = Path.GetDirectoryName(d.FileName);
                if (File.Exists(Path.Combine(folderPicked, Mod.Exe))) { game = folderPicked; if (setUp && !Mod.IsOn(game)) Do("on"); else Draw("Found it."); }
                else Draw("That's the older GTA V Legacy. You need GTA V Enhanced.");
            }
    }
    void Do(string job) {
        main.Enabled = false; main.Text = "Working..."; Refresh();
        string said;
        try {
            said = job == "on" ? Mod.TurnOn(game) : job == "off" ? Mod.TurnOff(game) : Mod.Remove(game);
        } catch (Problem p) { said = p.Message; }
        catch (UnauthorizedAccessException) { said = Program.AsAdmin(job, game) ? "" : "Windows didn't allow changes in the GTA folder, so nothing was changed."; }
        catch (IOException e) { said = "That didn't work: " + e.Message; }
        if (job == "on" && Mod.IsOn(game)) try { Mod.Shortcut(game); } catch (Exception) { said += " Couldn't make a desktop shortcut."; }
        main.Enabled = true; Draw(said);
    }
    void Draw(string said) {
        bool on = game != null && Mod.IsOn(game);
        remove.Visible = folder.Visible = game != null;
        if (game == null) {
            state.Text = "Couldn't find GTA V Enhanced"; note.Text = said != "" ? said : "No problem. Follow the steps below, then click the yellow button."; main.Text = "Choose GTA folder"; 
            steps.Text = "1. Open the folder GTA is in:\n"
                + "    Steam: right-click GTA V Enhanced > Manage > Browse local files\n"
                + "    Epic: Library > ... next to GTA > Manage > folder icon\n"
                + "2. Click the address bar at the top of that folder, press Ctrl+C.\n"
                + "3. Click the yellow \"Choose GTA folder\" button above.\n"
                + "4. Press Ctrl+V, then Enter.\n"
                + "5. Double-click GTA5_Enhanced.exe. The rest is automatic."; return;
        }
        var others = on ? new string[0] : Mod.OtherMods(game);
        state.Text = on ? "OFFLINE: menu is ON" : others.Length > 0 ? "NOT safe for Online yet" : "ONLINE: menu is OFF"; state.ForeColor = on ? Amber : others.Length > 0 ? Color.FromArgb(255, 96, 96) : White_;
        note.Text = said != "" ? said : game;
        main.Text = on ? "Switch to ONLINE (menu off)" : "Switch to OFFLINE (menu on)";
        steps.Text = on
            ? "Never go Online while this says ON. You'd get banned.\n\nTo play story mode with the menu:\n1. Rockstar launcher > Settings > General: BattlEye OFF.\n2. Start GTA and pick STORY.\n3. Press F5, or hold RB for one second."
            : others.Length > 0 ? "Other mods are still in your GTA folder:\n" + string.Join(", ", others.Take(6)) + "\n\nThis app didn't put them there. Take them out before you play Online."
            : "To play Online:\n1. Rockstar launcher > Settings > General: BattlEye ON.\n2. Start GTA.\n\nWant the menu back? Press the button above.";
    }
}

static class Program {
    public static bool AsAdmin(string job, string game) {
        try {
            var p = Process.Start(new ProcessStartInfo(Application.ExecutablePath, job + " --game \"" + game + "\" --saves \"" + Mod.Saves + "\"") { Verb = "runas", UseShellExecute = true });
            p.WaitForExit();
            return p.ExitCode == 0;
        } catch (Win32Exception) { return false; }      // said no to the Windows prompt
    }
    static string Option(string[] a, string name) { int i = Array.IndexOf(a, name); return i >= 0 && i + 1 < a.Length ? a[i + 1].TrimEnd('\\') : null; }
    [STAThread] static int Main(string[] a) {
        Mod.Saves = Option(a, "--saves") ?? Mod.Saves;
        using (var s = Assembly.GetExecutingAssembly().GetManifestResourceStream("update.txt"))
            if (s != null) Updates.Feed = "https://api.github.com/repos/" + new StreamReader(s).ReadToEnd().Trim() + "/releases/latest";
        var feed = Option(a, "--feed");         // for testing, this PC only
        if (feed != null && new Uri(feed).IsLoopback) Updates.Feed = feed;
        int waitFor;
        if (int.TryParse(Option(a, "--wait"), out waitFor)) try { Process.GetProcessById(waitFor).WaitForExit(15000); } catch (ArgumentException) { }
        var game = Option(a, "--game") ?? Mod.Find();
        if (game != null && !File.Exists(Path.Combine(game, Mod.Exe))) game = null;
        var job = a.Length > 0 && !a[0].StartsWith("--") ? a[0] : null;
        if (job != null) {
            if (job == "autoupdate") {      // started by the menu when story mode loads: get it now, put it in after the game closes
                try {
                    var file = Updates.Get(v => { });
                    if (file == null || game == null) return 0;
                    try {                       // tell the menu, so it can tell the player
                        using (var shared = MemoryMappedFile.OpenExisting("OVERRIDE update " + Option(a, "--until"))) using (var view = shared.CreateViewAccessor()) {
                            var text = Encoding.ASCII.GetBytes(Version.Parse(FileVersionInfo.GetVersionInfo(file).FileVersion).ToString(3));
                            for (int i = text.Length - 1; i >= 0; i--) view.Write(i, text[i]);      // first letter last: that's what the menu looks for
                        }
                    } catch (FileNotFoundException) { }
                    try { Process.GetProcessById(int.Parse(Option(a, "--until"))).WaitForExit(); } catch (ArgumentException) { }
                    Process.Start(new ProcessStartInfo(file, "update --quiet --game \"" + game + "\" --saves \"" + Mod.Saves + "\" --wait " + Process.GetCurrentProcess().Id) { UseShellExecute = false });
                    return 0;
                } catch (Exception) { return 1; }       // tries again next time
            }
            if (job == "update") {
                var app = Path.Combine(game ?? "", Mod.AppName);
                string problem = null;
                try { Console.WriteLine(Mod.Update(game)); }
                catch (UnauthorizedAccessException) { if (Array.IndexOf(a, "--admin") >= 0 || Array.IndexOf(a, "--quiet") >= 0) return 1; if (!AsAdmin("update --admin", game)) problem = "Windows didn't allow the update."; }
                catch (Exception e) { problem = e.Message; }
                if (Array.IndexOf(a, "--quiet") < 0 && Array.IndexOf(a, "--admin") < 0) {
                    if (problem != null) MessageBox.Show(problem, "OVERRIDE");
                    if (File.Exists(app)) Process.Start(app);
                }
                return problem == null ? 0 : 1;
            }
            try {
                if (game == null) throw new Problem("GTA V Enhanced not found.");
                Console.WriteLine(job == "on" ? Mod.TurnOn(game) : job == "off" ? Mod.TurnOff(game) : job == "remove" ? Mod.Remove(game)
                    : (Mod.IsOn(game) ? "ON " : "OFF ") + game + " others: " + string.Join(",", Mod.OtherMods(game)));
                return 0;
            } catch (Exception e) { Console.WriteLine(e.Message); return 1; }
        }
        Application.EnableVisualStyles();
        bool home = string.Equals(Path.GetFileName(Application.ExecutablePath), Mod.AppName, StringComparison.OrdinalIgnoreCase);
        Application.Run(new Window(game, !home));       // the downloaded file sets things up right away; the copy in the game folder only switches
        return 0;
    }
}
