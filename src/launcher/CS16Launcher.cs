using System;
using System.Diagnostics;
using System.Drawing;
using System.IO;
using System.Net;
using System.Reflection;
using System.Text.RegularExpressions;
using System.Threading;
using System.Windows.Forms;

[assembly: AssemblyTitle("CS16_rushVORTEX")]
[assembly: AssemblyDescription("CS16_rushVORTEX Modern Tactical Launcher")]
[assembly: AssemblyProduct("CS16_rushVORTEX")]
[assembly: AssemblyVersion("1.0.4.0")]

internal sealed class LauncherForm : Form
{
    private const string CurrentVersion = "v1.0.4";
    private const string ReleasesApiUrl = "https://api.github.com/repos/rushVORTEX0/CS16_rushVORTEX/releases/latest";
    private const string ReleasesWebUrl = "https://github.com/rushVORTEX0/CS16_rushVORTEX/releases/latest";
    private const string RepoWebUrl     = "https://github.com/rushVORTEX0/CS16_rushVORTEX";

    private readonly string _baseDir;
    private readonly ComboBox _resCombo;
    private readonly ComboBox _modeCombo;
    private readonly CheckBox _lowPcChk;
    private readonly CheckBox _perfOverlayChk;
    private readonly CheckBox _highPrioChk;
    private readonly ComboBox _demoCombo;
    private readonly LinkLabel _updateLink;

    private static readonly Color BgDark      = Color.FromArgb(15, 23, 42);
    private static readonly Color CardDark    = Color.FromArgb(22, 31, 45);
    private static readonly Color BorderCol   = Color.FromArgb(43, 58, 80);
    private static readonly Color AccentAmber = Color.FromArgb(245, 166, 35);
    private static readonly Color TextLight   = Color.FromArgb(230, 237, 245);
    private static readonly Color TextMuted   = Color.FromArgb(159, 176, 199);

    public LauncherForm(string baseDir)
    {
        _baseDir = baseDir;

        Text = "CS16_rushVORTEX Launcher";
        ClientSize = new Size(460, 540);
        FormBorderStyle = FormBorderStyle.FixedSingle;
        MaximizeBox = false;
        StartPosition = FormStartPosition.CenterScreen;
        BackColor = BgDark;
        ForeColor = TextLight;
        Font = new Font("Segoe UI", 9.5f, FontStyle.Regular);

        string icoPath = Path.Combine(_baseDir, "cstrike", "cstrike.ico");
        if (File.Exists(icoPath))
        {
            try { Icon = new Icon(icoPath); } catch { }
        }

        // Top amber accent strip
        var topBar = new Panel { Dock = DockStyle.Top, Height = 4, BackColor = AccentAmber };
        Controls.Add(topBar);

        // Title & subtitle
        var titleLbl = new Label
        {
            Text = "CS16_rushVORTEX",
            Font = new Font("Segoe UI", 18f, FontStyle.Bold),
            ForeColor = Color.White,
            Location = new Point(24, 20),
            AutoSize = true
        };
        Controls.Add(titleLbl);

        var verLbl = new Label
        {
            Text = CurrentVersion + "  |  Xash3D FWGS  |  Zero Input Lag",
            Font = new Font("Segoe UI", 9f, FontStyle.Regular),
            ForeColor = AccentAmber,
            Location = new Point(26, 54),
            AutoSize = true
        };
        Controls.Add(verLbl);

        // Settings Card
        var card = new Panel
        {
            Location = new Point(24, 86),
            Size = new Size(412, 212),
            BackColor = CardDark
        };
        card.Paint += (s, e) =>
        {
            using (var pen = new Pen(BorderCol, 1))
                e.Graphics.DrawRectangle(pen, 0, 0, card.Width - 1, card.Height - 1);
        };
        Controls.Add(card);

        // Resolution
        card.Controls.Add(new Label
        {
            Text = "Resolution",
            ForeColor = TextMuted,
            Location = new Point(16, 16),
            AutoSize = true
        });
        _resCombo = new ComboBox
        {
            Location = new Point(16, 38),
            Width = 180,
            DropDownStyle = ComboBoxStyle.DropDownList,
            BackColor = BgDark,
            ForeColor = TextLight,
            FlatStyle = FlatStyle.Flat
        };
        _resCombo.Items.AddRange(new object[]
        {
            "Auto (Native)",
            "1920x1080",
            "1600x900",
            "1280x720",
            "1024x768 (4:3)",
            "800x600 (Low-PC)"
        });
        _resCombo.SelectedIndex = 0;
        card.Controls.Add(_resCombo);

        // Display Mode
        card.Controls.Add(new Label
        {
            Text = "Display Mode",
            ForeColor = TextMuted,
            Location = new Point(214, 16),
            AutoSize = true
        });
        _modeCombo = new ComboBox
        {
            Location = new Point(214, 38),
            Width = 180,
            DropDownStyle = ComboBoxStyle.DropDownList,
            BackColor = BgDark,
            ForeColor = TextLight,
            FlatStyle = FlatStyle.Flat
        };
        _modeCombo.Items.AddRange(new object[] { "Fullscreen", "Windowed" });
        _modeCombo.SelectedIndex = 0;
        card.Controls.Add(_modeCombo);

        // Checkboxes
        _lowPcChk = new CheckBox
        {
            Text = "Low-PC Ultra FPS Mode (Max FPS for older GPUs)",
            Location = new Point(18, 84),
            AutoSize = true,
            ForeColor = TextLight,
            Checked = false
        };
        card.Controls.Add(_lowPcChk);

        _perfOverlayChk = new CheckBox
        {
            Text = "Live Perf Overlay (FPS / Frame Time ms / Ping)",
            Location = new Point(18, 118),
            AutoSize = true,
            ForeColor = TextLight,
            Checked = true
        };
        card.Controls.Add(_perfOverlayChk);

        _highPrioChk = new CheckBox
        {
            Text = "High CPU Priority + Raw Mouse Input (Zero Lag)",
            Location = new Point(18, 152),
            AutoSize = true,
            ForeColor = TextLight,
            Checked = true
        };
        card.Controls.Add(_highPrioChk);

        var hintLbl = new Label
        {
            Text = "In-Game Quick Command Menu: press [H] or [INS]",
            Font = new Font("Segoe UI", 8.5f, FontStyle.Italic),
            ForeColor = TextMuted,
            Location = new Point(18, 184),
            AutoSize = true
        };
        card.Controls.Add(hintLbl);

        // Primary Play Button
        var playBtn = new Button
        {
            Text = "PLAY CS 1.6",
            Font = new Font("Segoe UI", 11.5f, FontStyle.Bold),
            Location = new Point(24, 314),
            Size = new Size(256, 46),
            BackColor = AccentAmber,
            ForeColor = Color.FromArgb(15, 23, 42),
            FlatStyle = FlatStyle.Flat,
            Cursor = Cursors.Hand
        };
        playBtn.FlatAppearance.BorderSize = 0;
        playBtn.Click += (s, e) => LaunchGame();
        Controls.Add(playBtn);

        // LAN Server Button
        var srvBtn = new Button
        {
            Text = "LAN SERVER",
            Font = new Font("Segoe UI", 9.5f, FontStyle.Bold),
            Location = new Point(290, 314),
            Size = new Size(146, 46),
            BackColor = CardDark,
            ForeColor = TextLight,
            FlatStyle = FlatStyle.Flat,
            Cursor = Cursors.Hand
        };
        srvBtn.FlatAppearance.BorderColor = BorderCol;
        srvBtn.FlatAppearance.BorderSize = 1;
        srvBtn.Click += (s, e) => LaunchLanServer();
        Controls.Add(srvBtn);

        // Recorded Demos / Replay Card
        var demoCard = new Panel
        {
            Location = new Point(24, 374),
            Size = new Size(412, 86),
            BackColor = CardDark
        };
        demoCard.Paint += (s, e) =>
        {
            using (var pen = new Pen(BorderCol, 1))
                e.Graphics.DrawRectangle(pen, 0, 0, demoCard.Width - 1, demoCard.Height - 1);
        };
        Controls.Add(demoCard);

        demoCard.Controls.Add(new Label
        {
            Text = "Recorded Demos (Replays — 0 FPS Lag)",
            ForeColor = TextMuted,
            Location = new Point(14, 10),
            AutoSize = true
        });

        _demoCombo = new ComboBox
        {
            Location = new Point(14, 36),
            Width = 248,
            DropDownStyle = ComboBoxStyle.DropDownList,
            BackColor = BgDark,
            ForeColor = TextLight,
            FlatStyle = FlatStyle.Flat
        };
        demoCard.Controls.Add(_demoCombo);

        var watchBtn = new Button
        {
            Text = "WATCH",
            Font = new Font("Segoe UI", 8.5f, FontStyle.Bold),
            Location = new Point(270, 34),
            Size = new Size(76, 30),
            BackColor = Color.FromArgb(30, 58, 138),
            ForeColor = Color.White,
            FlatStyle = FlatStyle.Flat,
            Cursor = Cursors.Hand
        };
        watchBtn.FlatAppearance.BorderSize = 0;
        watchBtn.Click += (s, e) => WatchSelectedDemo();
        demoCard.Controls.Add(watchBtn);

        var refBtn = new Button
        {
            Text = "REF",
            Font = new Font("Segoe UI", 8.5f, FontStyle.Bold),
            Location = new Point(352, 34),
            Size = new Size(46, 30),
            BackColor = BgDark,
            ForeColor = TextMuted,
            FlatStyle = FlatStyle.Flat,
            Cursor = Cursors.Hand
        };
        refBtn.FlatAppearance.BorderColor = BorderCol;
        refBtn.FlatAppearance.BorderSize = 1;
        refBtn.Click += (s, e) => RefreshDemos();
        demoCard.Controls.Add(refBtn);

        RefreshDemos();

        // GitHub Auto-Update Status
        _updateLink = new LinkLabel
        {
            Text = "Checking GitHub for updates...",
            Location = new Point(24, 474),
            AutoSize = true,
            LinkColor = TextMuted,
            ActiveLinkColor = AccentAmber,
            VisitedLinkColor = TextMuted,
            LinkBehavior = LinkBehavior.HoverUnderline
        };
        _updateLink.LinkClicked += (s, e) =>
        {
            try { Process.Start(new ProcessStartInfo(ReleasesWebUrl) { UseShellExecute = true }); } catch { }
        };
        Controls.Add(_updateLink);

        var repoLink = new LinkLabel
        {
            Text = "github.com/rushVORTEX0/CS16_rushVORTEX",
            Location = new Point(24, 502),
            AutoSize = true,
            LinkColor = Color.FromArgb(56, 189, 248),
            ActiveLinkColor = Color.White,
            LinkBehavior = LinkBehavior.HoverUnderline
        };
        repoLink.LinkClicked += (s, e) =>
        {
            try { Process.Start(new ProcessStartInfo(RepoWebUrl) { UseShellExecute = true }); } catch { }
        };
        Controls.Add(repoLink);

        AcceptButton = playBtn;
        Shown += (s, e) => CheckForUpdatesAsync();
    }

    private void CheckForUpdatesAsync()
    {
        ThreadPool.QueueUserWorkItem(_ =>
        {
            try
            {
                ServicePointManager.SecurityProtocol = (SecurityProtocolType)3072; // TLS 1.2
                var req = (HttpWebRequest)WebRequest.Create(ReleasesApiUrl);
                req.UserAgent = "CS16_rushVORTEX-Launcher";
                req.Timeout = 5000;
                using (var resp = (HttpWebResponse)req.GetResponse())
                using (var reader = new StreamReader(resp.GetResponseStream()))
                {
                    string json = reader.ReadToEnd();
                    var m = Regex.Match(json, "\"tag_name\"\\s*:\\s*\"([^\"]+)\"");
                    if (m.Success)
                    {
                        string latest = m.Groups[1].Value.Trim();
                        bool isNewer = !string.Equals(latest, CurrentVersion, StringComparison.OrdinalIgnoreCase);
                        BeginInvoke((Action)(() =>
                        {
                            if (isNewer)
                            {
                                _updateLink.Text = "Update available: " + latest + " — Click to download on GitHub";
                                _updateLink.LinkColor = AccentAmber;
                            }
                            else
                            {
                                _updateLink.Text = "Up to date (" + CurrentVersion + ")";
                                _updateLink.LinkColor = Color.FromArgb(34, 197, 94);
                            }
                        }));
                        return;
                    }
                }
            }
            catch
            {
                // Offline or rate-limited — fail silently
            }

            try
            {
                BeginInvoke((Action)(() =>
                {
                    _updateLink.Text = "Version " + CurrentVersion + " (View Releases on GitHub)";
                    _updateLink.LinkColor = TextMuted;
                }));
            }
            catch { }
        });
    }

    private void LaunchGame()
    {
        string enginePath = Path.Combine(_baseDir, "xash3d.exe");
        if (!File.Exists(enginePath))
        {
            MessageBox.Show("xash3d.exe not found in:\n" + _baseDir, "CS16_rushVORTEX", MessageBoxButtons.OK, MessageBoxIcon.Error);
            return;
        }

        string args = "-game cstrike -console -noforcemparms -noforcemaccel -noforcemspd +exec autoexec.cfg";
        args += (_modeCombo.SelectedIndex == 0) ? " -fullscreen" : " -windowed";

        string resSel = _resCombo.SelectedItem as string ?? "";
        var rm = Regex.Match(resSel, @"(\d+)x(\d+)");
        if (rm.Success)
            args += " -width " + rm.Groups[1].Value + " -height " + rm.Groups[2].Value;

        args += _perfOverlayChk.Checked ? " +cl_perf_overlay 1" : " +cl_perf_overlay 0";

        if (_lowPcChk.Checked)
            args += " +gl_vsync 0 +gl_check_errors 0 +gl_vbo 1 +gl_msaa 0 +gl_fog 0 +gl_anisotropy 0 +r_dynamic 0 +r_decals 0 +cl_tracers 0 +room_off 1 +fps_max 300";

        try
        {
            var proc = Process.Start(new ProcessStartInfo
            {
                FileName = enginePath,
                Arguments = args,
                WorkingDirectory = _baseDir,
                UseShellExecute = false
            });
            if (proc != null && _highPrioChk.Checked)
            {
                try { proc.PriorityClass = ProcessPriorityClass.High; } catch { }
            }
            Close();
        }
        catch (Exception ex)
        {
            MessageBox.Show("Failed to launch game:\n" + ex.Message, "CS16_rushVORTEX", MessageBoxButtons.OK, MessageBoxIcon.Error);
        }
    }

    private void RefreshDemos()
    {
        _demoCombo.Items.Clear();
        string cstrikeDir = Path.Combine(_baseDir, "cstrike");
        if (Directory.Exists(cstrikeDir))
        {
            var files = new DirectoryInfo(cstrikeDir).GetFiles("*.dem");
            Array.Sort(files, (a, b) => b.LastWriteTime.CompareTo(a.LastWriteTime));
            foreach (var f in files)
            {
                double mb = f.Length / (1024.0 * 1024.0);
                _demoCombo.Items.Add(Path.GetFileNameWithoutExtension(f.Name) + " (" + mb.ToString("0.0") + " MB)");
            }
        }
        if (_demoCombo.Items.Count == 0)
            _demoCombo.Items.Add("No demos yet (Record via H / INS in-game)");
        _demoCombo.SelectedIndex = 0;
    }

    private void WatchSelectedDemo()
    {
        string sel = _demoCombo.SelectedItem as string ?? "";
        if (string.IsNullOrEmpty(sel) || sel.StartsWith("No demos"))
        {
            MessageBox.Show("No recorded demos found yet.\nPress [H] or [INS] in-game -> PRACTICE / BHOP / FUN -> Start Demo Recording.", "CS16_rushVORTEX", MessageBoxButtons.OK, MessageBoxIcon.Information);
            return;
        }
        string demoName = sel.Split(' ')[0].Trim();
        string enginePath = Path.Combine(_baseDir, "xash3d.exe");
        if (!File.Exists(enginePath)) return;

        string args = "-game cstrike -console +exec autoexec.cfg +playdemo " + demoName;
        args += (_modeCombo.SelectedIndex == 0) ? " -fullscreen" : " -windowed";
        try
        {
            Process.Start(new ProcessStartInfo
            {
                FileName = enginePath,
                Arguments = args,
                WorkingDirectory = _baseDir,
                UseShellExecute = false
            });
            Close();
        }
        catch (Exception ex)
        {
            MessageBox.Show("Failed to play demo:\n" + ex.Message, "CS16_rushVORTEX", MessageBoxButtons.OK, MessageBoxIcon.Error);
        }
    }

    private void LaunchLanServer()
    {
        string srvPath = Path.Combine(_baseDir, "CS16_rushVORTEX_Server.exe");
        string target = File.Exists(srvPath) ? srvPath : Path.Combine(_baseDir, "xash3d.exe");
        string args = File.Exists(srvPath) ? "" : "-dedicated -game cstrike -port 27015 +maxplayers 16 +map de_dust2 +sv_lan 1 +hostname \"CS 1.6 rushVORTEX LAN\"";

        try
        {
            Process.Start(new ProcessStartInfo
            {
                FileName = target,
                Arguments = args,
                WorkingDirectory = _baseDir,
                UseShellExecute = true
            });
        }
        catch (Exception ex)
        {
            MessageBox.Show("Failed to start LAN server:\n" + ex.Message, "CS16_rushVORTEX", MessageBoxButtons.OK, MessageBoxIcon.Error);
        }
    }
}

internal static class Program
{
    [STAThread]
    private static void Main(string[] args)
    {
        string baseDir = AppDomain.CurrentDomain.BaseDirectory;

        // Allow instant bypass via --direct CLI flag if needed
        if (args.Length > 0 && string.Equals(args[0], "--direct", StringComparison.OrdinalIgnoreCase))
        {
            string enginePath = Path.Combine(baseDir, "xash3d.exe");
            if (File.Exists(enginePath))
            {
                var p = Process.Start(new ProcessStartInfo
                {
                    FileName = enginePath,
                    Arguments = "-game cstrike -console -noforcemparms -noforcemaccel -noforcemspd +exec autoexec.cfg",
                    WorkingDirectory = baseDir,
                    UseShellExecute = false
                });
                if (p != null) { try { p.PriorityClass = ProcessPriorityClass.High; } catch { } }
            }
            return;
        }

        Application.EnableVisualStyles();
        Application.SetCompatibleTextRenderingDefault(false);
        Application.Run(new LauncherForm(baseDir));
    }
}
