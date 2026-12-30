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
[assembly: AssemblyDescription("CS16_rushVORTEX Modern Tactical Launcher & Auto-Updater")]
[assembly: AssemblyProduct("CS16_rushVORTEX")]
[assembly: AssemblyVersion("1.0.5.0")]

internal sealed class LauncherForm : Form
{
    private const string CurrentVersion = "v1.0.7";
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
    private readonly Button _playBtn;
    private readonly Button _srvBtn;
    private readonly Button _updateBtn;
    private readonly Button _langBtn;
    private readonly Button _watchBtn;
    private readonly Button _modeAwpBtn;
    private readonly Button _modeBhopBtn;
    private readonly Button _modeClutchBtn;
    private readonly Button _modeChaosBtn;
    private readonly Label _resLbl;
    private readonly Label _modeLbl;
    private readonly Label _hintLbl;
    private readonly Label _modesLbl;
    private readonly Label _demoLbl;
    private readonly ProgressBar _updateProgress;
    private readonly LinkLabel _updateLink;

    private bool _isTurkish = false;
    private string _latestTag = "";
    private string _patchDownloadUrl = "";
    private bool _updateReady = false;
    private bool _isUpdating = false;

    private static readonly Color BgDark      = Color.FromArgb(15, 23, 42);
    private static readonly Color CardDark    = Color.FromArgb(22, 31, 45);
    private static readonly Color BorderCol   = Color.FromArgb(43, 58, 80);
    private static readonly Color AccentAmber = Color.FromArgb(245, 166, 35);
    private static readonly Color AccentGreen = Color.FromArgb(16, 185, 129);
    private static readonly Color TextLight   = Color.FromArgb(230, 237, 245);
    private static readonly Color TextMuted   = Color.FromArgb(159, 176, 199);

    public LauncherForm(string baseDir)
    {
        _baseDir = baseDir;

        Text = "CS16_rushVORTEX Launcher";
        ClientSize = new Size(460, 682);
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

        // Top-right Language Switcher Button (EN / TR)
        _langBtn = new Button
        {
            Text = "EN | TR",
            Font = new Font("Segoe UI", 8.5f, FontStyle.Bold),
            Location = new Point(358, 22),
            Size = new Size(78, 30),
            BackColor = CardDark,
            ForeColor = AccentAmber,
            FlatStyle = FlatStyle.Flat,
            Cursor = Cursors.Hand
        };
        _langBtn.FlatAppearance.BorderColor = AccentAmber;
        _langBtn.FlatAppearance.BorderSize = 1;
        _langBtn.Click += (s, e) => ToggleLanguage();
        Controls.Add(_langBtn);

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
        _resLbl = new Label
        {
            Text = "Resolution",
            ForeColor = TextMuted,
            Location = new Point(16, 16),
            AutoSize = true
        };
        card.Controls.Add(_resLbl);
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
        _modeLbl = new Label
        {
            Text = "Display Mode",
            ForeColor = TextMuted,
            Location = new Point(214, 16),
            AutoSize = true
        };
        card.Controls.Add(_modeLbl);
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

        _hintLbl = new Label
        {
            Text = "In-Game Quick Command Menu: press [H] or [INS]",
            Font = new Font("Segoe UI", 8.5f, FontStyle.Italic),
            ForeColor = TextMuted,
            Location = new Point(18, 184),
            AutoSize = true
        };
        card.Controls.Add(_hintLbl);

        // Primary Play Button
        _playBtn = new Button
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
        _playBtn.FlatAppearance.BorderSize = 0;
        _playBtn.Click += (s, e) => LaunchGame();
        Controls.Add(_playBtn);

        // LAN Server Button
        _srvBtn = new Button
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
        _srvBtn.FlatAppearance.BorderColor = BorderCol;
        _srvBtn.FlatAppearance.BorderSize = 1;
        _srvBtn.Click += (s, e) => LaunchLanServer();
        Controls.Add(_srvBtn);

        // Quick Game Modes Card (1-Click Instant Presets)
        var modesCard = new Panel
        {
            Location = new Point(24, 374),
            Size = new Size(412, 104),
            BackColor = CardDark
        };
        modesCard.Paint += (s, e) =>
        {
            using (var pen = new Pen(BorderCol, 1))
                e.Graphics.DrawRectangle(pen, 0, 0, modesCard.Width - 1, modesCard.Height - 1);
        };
        Controls.Add(modesCard);

        _modesLbl = new Label
        {
            Text = "Quick Game Modes (1-Click Instant Launch)",
            ForeColor = TextMuted,
            Location = new Point(14, 8),
            AutoSize = true
        };
        modesCard.Controls.Add(_modesLbl);

        _modeAwpBtn = CreateModeButton("AWP ARENA", new Point(14, 30), Color.FromArgb(245, 166, 35));
        _modeAwpBtn.Click += (s, e) => LaunchQuickMode(
            "sv_cheats 1\ncl_quick_mode 1\ncl_chaos_mode 0\nmp_freezetime 0\nmp_forcerespawn 1\nmp_buytime 0\nmp_ct_default_weapons_primary \"awp\"\nmp_t_default_weapons_primary \"awp\"\nmp_ct_default_weapons_secondary \"\"\nmp_t_default_weapons_secondary \"\"\nmp_autoteambalance 1\nmp_limitteams 2\nbot_snipers_only\nbot_allow_rogues 0\nbot_allow_pistols 0\nbot_quota 8\nsv_restart 1\n");
        modesCard.Controls.Add(_modeAwpBtn);

        _modeBhopBtn = CreateModeButton("KNIFE + BHOP", new Point(210, 30), Color.FromArgb(56, 189, 248));
        _modeBhopBtn.Click += (s, e) => LaunchQuickMode(
            "sv_cheats 1\ncl_quick_mode 2\ncl_chaos_mode 0\nsv_autobunnyhopping 1\nsv_enablebunnyhopping 1\nsv_airaccelerate 100\nmp_freezetime 0\nmp_buytime 0\nmp_ct_default_weapons_primary \"\"\nmp_t_default_weapons_primary \"\"\nmp_ct_default_weapons_secondary \"\"\nmp_t_default_weapons_secondary \"\"\nbot_knives_only\nbot_allow_rogues 0\nbot_quota 8\nsv_restart 1\n");
        modesCard.Controls.Add(_modeBhopBtn);

        _modeClutchBtn = CreateModeButton("1v5 CLUTCH", new Point(14, 66), Color.FromArgb(239, 68, 68));
        _modeClutchBtn.Click += (s, e) => LaunchQuickMode(
            "cl_quick_mode 3\ncl_chaos_mode 0\nmp_ct_default_weapons_primary \"\"\nmp_t_default_weapons_primary \"\"\nmp_ct_default_weapons_secondary \"usp\"\nmp_t_default_weapons_secondary \"glock18\"\nmp_buytime 0.5\nmp_autoteambalance 0\nmp_limitteams 0\nbot_difficulty 3\nbot_all_weapons\nbot_kick\nbot_quota 0\nbot_add_t\nbot_add_t\nbot_add_t\nbot_add_t\nbot_add_t\nmp_freezetime 2\nsv_restart 1\n");
        modesCard.Controls.Add(_modeClutchBtn);

        _modeChaosBtn = CreateModeButton("CHAOS PARTY", new Point(210, 66), Color.FromArgb(192, 132, 252));
        _modeChaosBtn.Click += (s, e) => LaunchQuickMode(
            "sv_cheats 1\ncl_quick_mode 0\ncl_chaos_mode 1\nmp_ct_default_weapons_primary \"\"\nmp_t_default_weapons_primary \"\"\nmp_ct_default_weapons_secondary \"usp\"\nmp_t_default_weapons_secondary \"glock18\"\nmp_freezetime 2\nbot_all_weapons\nbot_quota 9\n");
        modesCard.Controls.Add(_modeChaosBtn);

        // Recorded Demos / Replay Card
        var demoCard = new Panel
        {
            Location = new Point(24, 488),
            Size = new Size(412, 86),
            BackColor = CardDark
        };
        demoCard.Paint += (s, e) =>
        {
            using (var pen = new Pen(BorderCol, 1))
                e.Graphics.DrawRectangle(pen, 0, 0, demoCard.Width - 1, demoCard.Height - 1);
        };
        Controls.Add(demoCard);

        _demoLbl = new Label
        {
            Text = "Recorded Demos (Replays — 0 FPS Lag)",
            ForeColor = TextMuted,
            Location = new Point(14, 10),
            AutoSize = true
        };
        demoCard.Controls.Add(_demoLbl);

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

        _watchBtn = new Button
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
        _watchBtn.FlatAppearance.BorderSize = 0;
        _watchBtn.Click += (s, e) => WatchSelectedDemo();
        demoCard.Controls.Add(_watchBtn);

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

        // GitHub 1-Click Auto-Update Row
        _updateLink = new LinkLabel
        {
            Text = "Checking GitHub for updates...",
            Location = new Point(24, 590),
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

        _updateBtn = new Button
        {
            Text = "CHECK UPDATE",
            Font = new Font("Segoe UI", 8.5f, FontStyle.Bold),
            Location = new Point(304, 584),
            Size = new Size(132, 30),
            BackColor = CardDark,
            ForeColor = TextLight,
            FlatStyle = FlatStyle.Flat,
            Cursor = Cursors.Hand,
            Visible = true
        };
        _updateBtn.FlatAppearance.BorderColor = BorderCol;
        _updateBtn.FlatAppearance.BorderSize = 1;
        _updateBtn.Click += (s, e) =>
        {
            if (_updateReady)
                StartAutoUpdate();
            else
                CheckForUpdatesAsync(true);
        };
        Controls.Add(_updateBtn);

        _updateProgress = new ProgressBar
        {
            Location = new Point(24, 620),
            Size = new Size(412, 12),
            Minimum = 0,
            Maximum = 100,
            Style = ProgressBarStyle.Continuous,
            Visible = false
        };
        Controls.Add(_updateProgress);

        var repoLink = new LinkLabel
        {
            Text = "github.com/rushVORTEX0/CS16_rushVORTEX",
            Location = new Point(24, 644),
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

        LoadSavedLanguage();
        ApplyLauncherLanguage();

        AcceptButton = _playBtn;
        Shown += (s, e) => CheckForUpdatesAsync(false);
    }

    private void CheckForUpdatesAsync(bool manualClick)
    {
        if (_isUpdating) return;
        if (manualClick)
        {
            _updateLink.Text = "Checking GitHub for updates...";
            _updateLink.LinkColor = TextMuted;
            _updateBtn.Enabled = false;
        }
        ThreadPool.QueueUserWorkItem(_ =>
        {
            try
            {
                ServicePointManager.SecurityProtocol = (SecurityProtocolType)3072; // TLS 1.2
                var req = (HttpWebRequest)WebRequest.Create(ReleasesApiUrl);
                req.UserAgent = "CS16_rushVORTEX-Launcher";
                req.Timeout = 6000;
                using (var resp = (HttpWebResponse)req.GetResponse())
                using (var reader = new StreamReader(resp.GetResponseStream()))
                {
                    string json = reader.ReadToEnd();
                    var tagMatch = Regex.Match(json, "\"tag_name\"\\s*:\\s*\"([^\"]+)\"");
                    if (tagMatch.Success)
                    {
                        string latest = tagMatch.Groups[1].Value.Trim();
                        bool isNewer = !string.Equals(latest, CurrentVersion, StringComparison.OrdinalIgnoreCase);

                        // Prefer fast -patch.zip asset for 1-click auto-update, fallback to any .zip
                        string patchUrl = "";
                        foreach (Match am in Regex.Matches(json, "\"browser_download_url\"\\s*:\\s*\"([^\"]+\\.zip)\""))
                        {
                            string u = am.Groups[1].Value;
                            if (u.IndexOf("patch", StringComparison.OrdinalIgnoreCase) >= 0)
                            {
                                patchUrl = u;
                                break;
                            }
                            if (string.IsNullOrEmpty(patchUrl))
                                patchUrl = u;
                        }

                        _latestTag = latest;
                        _patchDownloadUrl = patchUrl;
                        _updateReady = isNewer;

                        BeginInvoke((Action)(() =>
                        {
                            _updateBtn.Enabled = true;
                            if (isNewer)
                            {
                                _updateLink.Text = "Update available: " + latest;
                                _updateLink.LinkColor = AccentAmber;
                                _updateBtn.Text = "UPDATE " + latest;
                                _updateBtn.BackColor = AccentGreen;
                                _updateBtn.ForeColor = Color.White;
                                _updateBtn.FlatAppearance.BorderSize = 0;
                            }
                            else
                            {
                                _updateLink.Text = "Up to date (" + CurrentVersion + ")";
                                _updateLink.LinkColor = AccentGreen;
                                _updateBtn.Text = "CHECK UPDATE";
                                _updateBtn.BackColor = CardDark;
                                _updateBtn.ForeColor = TextLight;
                                _updateBtn.FlatAppearance.BorderColor = BorderCol;
                                _updateBtn.FlatAppearance.BorderSize = 1;
                            }
                        }));
                        return;
                    }
                }
            }
            catch
            {
                // Offline or rate-limited
            }

            try
            {
                BeginInvoke((Action)(() =>
                {
                    _updateBtn.Enabled = true;
                    _updateLink.Text = "Version " + CurrentVersion + " (Offline)";
                    _updateLink.LinkColor = TextMuted;
                }));
            }
            catch { }
        });
    }

    private void StartAutoUpdate()
    {
        if (_isUpdating) return;

        if (string.IsNullOrEmpty(_patchDownloadUrl))
        {
            // No zip patch attached to latest release — open GitHub release page
            try { Process.Start(new ProcessStartInfo(ReleasesWebUrl) { UseShellExecute = true }); } catch { }
            return;
        }

        _isUpdating = true;
        _playBtn.Enabled = false;
        _srvBtn.Enabled = false;
        _updateBtn.Enabled = false;
        _updateBtn.Text = "UPDATING...";
        _updateProgress.Value = 0;
        _updateProgress.Visible = true;
        _updateLink.Text = "Downloading " + _latestTag + "...";
        _updateLink.LinkColor = AccentAmber;

        string tempZip = Path.Combine(Path.GetTempPath(), "CS16_rushVORTEX_update_" + _latestTag + ".zip");
        try { if (File.Exists(tempZip)) File.Delete(tempZip); } catch { }

        ServicePointManager.SecurityProtocol = (SecurityProtocolType)3072;
        var wc = new WebClient();
        wc.Headers.Add("User-Agent", "CS16_rushVORTEX-Launcher");
        wc.DownloadProgressChanged += (s, e) =>
        {
            try
            {
                BeginInvoke((Action)(() =>
                {
                    _updateProgress.Value = Math.Max(0, Math.Min(100, e.ProgressPercentage));
                    double rxMB = e.BytesReceived / (1024.0 * 1024.0);
                    double totMB = e.TotalBytesToReceive > 0 ? e.TotalBytesToReceive / (1024.0 * 1024.0) : 0.0;
                    _updateLink.Text = totMB > 0
                        ? string.Format("Downloading {0}... {1}% ({2:0.1} / {3:0.1} MB)", _latestTag, e.ProgressPercentage, rxMB, totMB)
                        : string.Format("Downloading {0}... {1:0.1} MB", _latestTag, rxMB);
                }));
            }
            catch { }
        };
        wc.DownloadFileCompleted += (s, e) =>
        {
            wc.Dispose();
            if (e.Error != null)
            {
                BeginInvoke((Action)(() =>
                {
                    _isUpdating = false;
                    _playBtn.Enabled = true;
                    _srvBtn.Enabled = true;
                    _updateBtn.Enabled = true;
                    _updateBtn.Text = "UPDATE " + _latestTag;
                    _updateProgress.Visible = false;
                    _updateLink.Text = "Update failed — click to open GitHub";
                    MessageBox.Show("Auto-update download failed:\n" + e.Error.Message, "CS16_rushVORTEX Updater", MessageBoxButtons.OK, MessageBoxIcon.Warning);
                }));
                return;
            }

            BeginInvoke((Action)(() => ApplyDownloadedPatch(tempZip)));
        };

        try
        {
            wc.DownloadFileAsync(new Uri(_patchDownloadUrl), tempZip);
        }
        catch (Exception ex)
        {
            wc.Dispose();
            _isUpdating = false;
            _playBtn.Enabled = true;
            _srvBtn.Enabled = true;
            _updateBtn.Enabled = true;
            _updateProgress.Visible = false;
            MessageBox.Show("Failed to start update:\n" + ex.Message, "CS16_rushVORTEX Updater", MessageBoxButtons.OK, MessageBoxIcon.Error);
        }
    }

    private void ApplyDownloadedPatch(string tempZip)
    {
        _updateLink.Text = "Installing " + _latestTag + " & restarting...";
        _updateProgress.Value = 100;

        // Close running game if open so DLLs can be replaced cleanly
        try
        {
            foreach (var p in Process.GetProcessesByName("xash3d"))
            {
                try { p.Kill(); p.WaitForExit(1500); } catch { }
            }
        }
        catch { }

        string gameDir = _baseDir.TrimEnd('\\', '/');
        string launcherExe = Path.Combine(gameDir, "CS16_rushVORTEX.exe");
        string helperBat = Path.Combine(Path.GetTempPath(), "rv_apply_update.cmd");

        // Self-deleting helper waits for Launcher to exit, extracts patch directly into game folder,
        // preserves user config.cfg & xhair_slot*.cfg, and relaunches updated CS16_rushVORTEX.exe!
        string batContent =
            "@echo off\r\n" +
            "timeout /t 1 /nobreak >nul\r\n" +
            "tar.exe -xf \"" + tempZip + "\" -C \"" + gameDir + "\"\r\n" +
            "del /f /q \"" + tempZip + "\" >nul 2>&1\r\n" +
            "start \"\" \"" + launcherExe + "\"\r\n" +
            "del /f /q \"%~f0\" >nul 2>&1\r\n";

        try
        {
            File.WriteAllText(helperBat, batContent);
            Process.Start(new ProcessStartInfo
            {
                FileName = "cmd.exe",
                Arguments = "/c \"" + helperBat + "\"",
                WindowStyle = ProcessWindowStyle.Hidden,
                CreateNoWindow = true,
                UseShellExecute = false
            });
            Close();
        }
        catch (Exception ex)
        {
            _isUpdating = false;
            _playBtn.Enabled = true;
            _srvBtn.Enabled = true;
            _updateBtn.Enabled = true;
            MessageBox.Show("Failed to apply update:\n" + ex.Message, "CS16_rushVORTEX Updater", MessageBoxButtons.OK, MessageBoxIcon.Error);
        }
    }

    private void LoadSavedLanguage()
    {
        try
        {
            string p = Path.Combine(_baseDir, "cstrike", "launcher_lang.txt");
            if (File.Exists(p))
                _isTurkish = File.ReadAllText(p).Trim().Equals("tr", StringComparison.OrdinalIgnoreCase);
        }
        catch { }
    }

    private void ToggleLanguage()
    {
        _isTurkish = !_isTurkish;
        try
        {
            string p = Path.Combine(_baseDir, "cstrike", "launcher_lang.txt");
            File.WriteAllText(p, _isTurkish ? "tr" : "en");
        }
        catch { }
        ApplyLauncherLanguage();
    }

    private Button CreateModeButton(string label, Point loc, Color accent)
    {
        var b = new Button
        {
            Text = label,
            Font = new Font("Segoe UI", 8.5f, FontStyle.Bold),
            Location = loc,
            Size = new Size(188, 28),
            BackColor = BgDark,
            ForeColor = accent,
            FlatStyle = FlatStyle.Flat,
            Cursor = Cursors.Hand
        };
        b.FlatAppearance.BorderColor = accent;
        b.FlatAppearance.BorderSize = 1;
        return b;
    }

    private void ApplyLauncherLanguage()
    {
        if (_isTurkish)
        {
            _langBtn.Text = "DİL: TR";
            _resLbl.Text = "Çözünürlük";
            _modeLbl.Text = "Ekran Modu";
            _lowPcChk.Text = "Eski PC Ultra FPS Modu (Maksimum FPS)";
            _perfOverlayChk.Text = "Canlı FPS / ms / Ping Göstergesi";
            _highPrioChk.Text = "Yüksek CPU Önceliği + Raw Mouse (Sıfır Gecikme)";
            _hintLbl.Text = "Oyun İçi Hızlı Komut Menüsü: [H] veya [INS]  |  Raund Bilgisi: [ALT]";
            _playBtn.Text = "CS 1.6 OYNA";
            _srvBtn.Text = "LAN SUNUCU";
            _modesLbl.Text = "Hızlı Oyun Modları (Tek Tıkla Direkt Maça Gir)";
            _modeAwpBtn.Text = "AWP ARENA";
            _modeBhopBtn.Text = "BIÇAK + BHOP";
            _modeClutchBtn.Text = "1v5 CLUTCH";
            _modeChaosBtn.Text = "KAOS PARTİSİ";
            _demoLbl.Text = "Kayıtlı Demolar (Tekrar İzle — 0 FPS Kaybı)";
            _watchBtn.Text = "İZLE";
            if (!_updateReady && !_isUpdating)
                _updateBtn.Text = "GÜNCELLEME KONTROL";
        }
        else
        {
            _langBtn.Text = "LANG: EN";
            _resLbl.Text = "Resolution";
            _modeLbl.Text = "Display Mode";
            _lowPcChk.Text = "Low-PC Ultra FPS Mode (Max FPS for older GPUs)";
            _perfOverlayChk.Text = "Live Perf Overlay (FPS / Frame Time ms / Ping)";
            _highPrioChk.Text = "High CPU Priority + Raw Mouse Input (Zero Lag)";
            _hintLbl.Text = "In-Game Quick Command Menu: [H] or [INS]  |  Round Info: [ALT]";
            _playBtn.Text = "PLAY CS 1.6";
            _srvBtn.Text = "LAN SERVER";
            _modesLbl.Text = "Quick Game Modes (1-Click Instant Launch)";
            _modeAwpBtn.Text = "AWP ARENA";
            _modeBhopBtn.Text = "KNIFE + BHOP";
            _modeClutchBtn.Text = "1v5 CLUTCH";
            _modeChaosBtn.Text = "CHAOS PARTY";
            _demoLbl.Text = "Recorded Demos (Replays — 0 FPS Lag)";
            _watchBtn.Text = "WATCH";
            if (!_updateReady && !_isUpdating)
                _updateBtn.Text = "CHECK UPDATE";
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

    private void LaunchQuickMode(string cfgContent)
    {
        try
        {
            string cfgPath = Path.Combine(_baseDir, "cstrike", "rv_mode.cfg");
            File.WriteAllText(cfgPath, cfgContent);
        }
        catch { }
        LaunchGame("+maxplayers 16 +map de_dust2");
    }

    private void LaunchGame(string extraArgs = "")
    {
        string enginePath = Path.Combine(_baseDir, "xash3d.exe");
        if (!File.Exists(enginePath))
        {
            MessageBox.Show("xash3d.exe not found in:\n" + _baseDir, "CS16_rushVORTEX", MessageBoxButtons.OK, MessageBoxIcon.Error);
            return;
        }

        if (string.IsNullOrEmpty(extraArgs))
        {
            try
            {
                string cfgPath = Path.Combine(_baseDir, "cstrike", "rv_mode.cfg");
                File.WriteAllText(cfgPath, "mp_ct_default_weapons_primary \"\"\nmp_t_default_weapons_primary \"\"\nmp_ct_default_weapons_secondary \"usp\"\nmp_t_default_weapons_secondary \"glock18\"\nmp_buytime 0.5\nbot_all_weapons\n");
            }
            catch { }
        }

        string args = "-game cstrike -console -noforcemparms -noforcemaccel -noforcemspd +exec autoexec.cfg +sys_timescale 1";
        if (string.IsNullOrEmpty(extraArgs))
            args += " +cl_chaos_mode 0";
        args += (_modeCombo.SelectedIndex == 0) ? " -fullscreen" : " -windowed";

        string resSel = _resCombo.SelectedItem as string ?? "";
        var rm = Regex.Match(resSel, @"(\d+)x(\d+)");
        if (rm.Success)
            args += " -width " + rm.Groups[1].Value + " -height " + rm.Groups[2].Value;

        args += _perfOverlayChk.Checked ? " +cl_perf_overlay 1" : " +cl_perf_overlay 0";
        args += _isTurkish ? " +cl_lang 1" : " +cl_lang 0";

        if (_lowPcChk.Checked)
            args += " +gl_vsync 0 +gl_check_errors 0 +gl_vbo 1 +gl_msaa 0 +gl_fog 0 +gl_anisotropy 0 +r_dynamic 0 +r_decals 0 +cl_tracers 0 +room_off 1 +fps_max 300";

        if (!string.IsNullOrEmpty(extraArgs))
            args += " " + extraArgs;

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
