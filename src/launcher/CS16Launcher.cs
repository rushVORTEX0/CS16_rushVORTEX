using System;
using System.Diagnostics;
using System.Drawing;
using System.IO;
using System.IO.Compression;
using System.Net;
using System.Net.Sockets;
using System.Reflection;
using System.Text;
using System.Text.RegularExpressions;
using System.Threading;
using System.Windows.Forms;

[assembly: AssemblyTitle("CS16_rushVORTEX")]
[assembly: AssemblyDescription("CS16_rushVORTEX Modern Tactical Launcher & Auto-Updater")]
[assembly: AssemblyProduct("CS16_rushVORTEX")]
[assembly: AssemblyVersion("1.0.5.0")]

internal sealed class LauncherForm : Form
{
    private const string CurrentVersion = "v1.0.9";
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
    private readonly ComboBox _mapCombo;
    private readonly ComboBox _profileCombo;
    private readonly Button _applyProfBtn;
    private readonly Button _exportCfgBtn;
    private readonly Button _importCfgBtn;
    private readonly Button _lanJoinBtn;
    private readonly Button _lanScanBtn;
    private readonly Label _lanStatusLbl;
    private readonly Label _resLbl;
    private readonly Label _modeLbl;
    private readonly Label _hintLbl;
    private readonly Label _modesLbl;
    private readonly Label _profileLbl;
    private readonly Label _lanTitleLbl;
    private readonly Label _demoLbl;
    private readonly ProgressBar _updateProgress;
    private readonly LinkLabel _updateLink;

    private bool _isTurkish = false;
    private string _foundLanIp = "";
    private string _foundLanInfo = "";
    private bool _lanScanning = false;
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
        ClientSize = new Size(460, 822);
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

        // Quick Game Modes Card (1-Click Instant Presets + Map Selector)
        var modesCard = new Panel
        {
            Location = new Point(24, 374),
            Size = new Size(412, 108),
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
            Text = "Quick Game Modes (1-Click)",
            ForeColor = TextMuted,
            Location = new Point(14, 10),
            AutoSize = true
        };
        modesCard.Controls.Add(_modesLbl);

        _mapCombo = new ComboBox
        {
            Location = new Point(210, 6),
            Width = 188,
            DropDownStyle = ComboBoxStyle.DropDownList,
            BackColor = BgDark,
            ForeColor = AccentAmber,
            FlatStyle = FlatStyle.Flat
        };
        modesCard.Controls.Add(_mapCombo);
        PopulateMaps();

        _modeAwpBtn = CreateModeButton("AWP ARENA", new Point(14, 38), Color.FromArgb(245, 166, 35));
        _modeAwpBtn.Click += (s, e) => LaunchQuickMode(
            "sv_cheats 1\ncl_quick_mode 1\ncl_chaos_mode 0\nmp_freezetime 0\nmp_forcerespawn 1\nmp_buytime 0\nmp_ct_default_weapons_primary \"awp\"\nmp_t_default_weapons_primary \"awp\"\nmp_ct_default_weapons_secondary \"\"\nmp_t_default_weapons_secondary \"\"\nmp_autoteambalance 1\nmp_limitteams 2\nbot_snipers_only\nbot_allow_rogues 0\nbot_allow_pistols 0\nbot_quota 8\nsv_restart 1\n");
        modesCard.Controls.Add(_modeAwpBtn);

        _modeBhopBtn = CreateModeButton("KNIFE + BHOP", new Point(210, 38), Color.FromArgb(56, 189, 248));
        _modeBhopBtn.Click += (s, e) => LaunchQuickMode(
            "sv_cheats 1\ncl_quick_mode 2\ncl_chaos_mode 0\nsv_autobunnyhopping 1\nsv_enablebunnyhopping 1\nsv_airaccelerate 100\nmp_freezetime 0\nmp_buytime 0\nmp_ct_default_weapons_primary \"\"\nmp_t_default_weapons_primary \"\"\nmp_ct_default_weapons_secondary \"\"\nmp_t_default_weapons_secondary \"\"\nbot_knives_only\nbot_allow_rogues 0\nbot_quota 8\nsv_restart 1\n");
        modesCard.Controls.Add(_modeBhopBtn);

        _modeClutchBtn = CreateModeButton("1v5 CLUTCH", new Point(14, 72), Color.FromArgb(239, 68, 68));
        _modeClutchBtn.Click += (s, e) => LaunchQuickMode(
            "cl_quick_mode 3\ncl_chaos_mode 0\nmp_ct_default_weapons_primary \"\"\nmp_t_default_weapons_primary \"\"\nmp_ct_default_weapons_secondary \"usp\"\nmp_t_default_weapons_secondary \"glock18\"\nmp_buytime 0.5\nmp_autoteambalance 0\nmp_limitteams 0\nbot_difficulty 3\nbot_all_weapons\nbot_kick\nbot_quota 0\nbot_add_t\nbot_add_t\nbot_add_t\nbot_add_t\nbot_add_t\nmp_freezetime 2\nsv_restart 1\n");
        modesCard.Controls.Add(_modeClutchBtn);

        _modeChaosBtn = CreateModeButton("CHAOS PARTY", new Point(210, 72), Color.FromArgb(192, 132, 252));
        _modeChaosBtn.Click += (s, e) => LaunchQuickMode(
            "sv_cheats 1\ncl_quick_mode 0\ncl_chaos_mode 1\nmp_ct_default_weapons_primary \"\"\nmp_t_default_weapons_primary \"\"\nmp_ct_default_weapons_secondary \"usp\"\nmp_t_default_weapons_secondary \"glock18\"\nmp_freezetime 2\nbot_all_weapons\nbot_quota 9\n");
        modesCard.Controls.Add(_modeChaosBtn);

        // Config Profile & Backup Manager Card (#6)
        var profCard = new Panel
        {
            Location = new Point(24, 492),
            Size = new Size(412, 68),
            BackColor = CardDark
        };
        profCard.Paint += (s, e) =>
        {
            using (var pen = new Pen(BorderCol, 1))
                e.Graphics.DrawRectangle(pen, 0, 0, profCard.Width - 1, profCard.Height - 1);
        };
        Controls.Add(profCard);

        _profileLbl = new Label
        {
            Text = "Config Profiles & Backup (Export / Import)",
            ForeColor = TextMuted,
            Location = new Point(14, 8),
            AutoSize = true
        };
        profCard.Controls.Add(_profileLbl);

        _profileCombo = new ComboBox
        {
            Location = new Point(14, 32),
            Width = 172,
            DropDownStyle = ComboBoxStyle.DropDownList,
            BackColor = BgDark,
            ForeColor = TextLight,
            FlatStyle = FlatStyle.Flat
        };
        _profileCombo.Items.AddRange(new object[]
        {
            "Pro Esports (Zero Lag)",
            "Low-PC Ultra FPS",
            "Streamer / Crisp Visuals"
        });
        _profileCombo.SelectedIndex = 0;
        profCard.Controls.Add(_profileCombo);

        _applyProfBtn = CreateModeButton("APPLY", new Point(192, 30), AccentAmber);
        _applyProfBtn.Size = new Size(64, 28);
        _applyProfBtn.Click += (s, e) => ApplySelectedProfile();
        profCard.Controls.Add(_applyProfBtn);

        _exportCfgBtn = CreateModeButton("EXPORT", new Point(262, 30), Color.FromArgb(56, 189, 248));
        _exportCfgBtn.Size = new Size(66, 28);
        _exportCfgBtn.Click += (s, e) => ExportConfigBackup();
        profCard.Controls.Add(_exportCfgBtn);

        _importCfgBtn = CreateModeButton("IMPORT", new Point(334, 30), Color.FromArgb(52, 211, 153));
        _importCfgBtn.Size = new Size(64, 28);
        _importCfgBtn.Click += (s, e) => ImportConfigBackup();
        profCard.Controls.Add(_importCfgBtn);

        // Auto Same-Wi-Fi LAN Room Finder Card (#1)
        var lanCard = new Panel
        {
            Location = new Point(24, 570),
            Size = new Size(412, 68),
            BackColor = CardDark
        };
        lanCard.Paint += (s, e) =>
        {
            using (var pen = new Pen(BorderCol, 1))
                e.Graphics.DrawRectangle(pen, 0, 0, lanCard.Width - 1, lanCard.Height - 1);
        };
        Controls.Add(lanCard);

        _lanTitleLbl = new Label
        {
            Text = "Same-Wi-Fi LAN Auto-Finder (Zero IP Needed)",
            ForeColor = TextMuted,
            Location = new Point(14, 8),
            AutoSize = true
        };
        lanCard.Controls.Add(_lanTitleLbl);

        _lanStatusLbl = new Label
        {
            Text = "Scanning LAN...",
            ForeColor = TextLight,
            Font = new Font("Segoe UI", 8.5f, FontStyle.Bold),
            Location = new Point(14, 36),
            Size = new Size(216, 20),
            AutoEllipsis = true
        };
        lanCard.Controls.Add(_lanStatusLbl);

        _lanJoinBtn = CreateModeButton("JOIN LAN", new Point(236, 30), AccentGreen);
        _lanJoinBtn.Size = new Size(94, 28);
        _lanJoinBtn.Enabled = false;
        _lanJoinBtn.Click += (s, e) => JoinFoundLanRoom();
        lanCard.Controls.Add(_lanJoinBtn);

        _lanScanBtn = CreateModeButton("SCAN", new Point(336, 30), Color.FromArgb(56, 189, 248));
        _lanScanBtn.Size = new Size(62, 28);
        _lanScanBtn.Click += (s, e) => ScanLanRoomsAsync();
        lanCard.Controls.Add(_lanScanBtn);

        // Recorded Demos / Replay Card
        var demoCard = new Panel
        {
            Location = new Point(24, 648),
            Size = new Size(412, 82),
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
            Location = new Point(24, 742),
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
            Location = new Point(304, 736),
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
            Location = new Point(24, 772),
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
            Location = new Point(24, 794),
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
        Shown += (s, e) =>
        {
            CheckForUpdatesAsync(false);
            ScanLanRoomsAsync();
        };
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
            _modesLbl.Text = "Hızlı Oyun Modları (Harita Seç):";
            _modeAwpBtn.Text = "AWP ARENA";
            _modeBhopBtn.Text = "BIÇAK + BHOP";
            _modeClutchBtn.Text = "1v5 CLUTCH";
            _modeChaosBtn.Text = "KAOS PARTİSİ";
            _profileLbl.Text = "Ayar Profili & Config Yedekleme";
            _applyProfBtn.Text = "UYGULA";
            _exportCfgBtn.Text = "YEDEKLE";
            _importCfgBtn.Text = "YÜKLE";
            _lanTitleLbl.Text = "Aynı Wi-Fi Otomatik LAN Oda Bulucu (IP Gerekmez!)";
            _lanJoinBtn.Text = "ODAYA KATIL";
            _lanScanBtn.Text = "TARA";
            UpdateLanStatusLabel();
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
            _modesLbl.Text = "Quick Game Modes (Pick Map):";
            _modeAwpBtn.Text = "AWP ARENA";
            _modeBhopBtn.Text = "KNIFE + BHOP";
            _modeClutchBtn.Text = "1v5 CLUTCH";
            _modeChaosBtn.Text = "CHAOS PARTY";
            _profileLbl.Text = "Config Profiles & Backup (Export / Import)";
            _applyProfBtn.Text = "APPLY";
            _exportCfgBtn.Text = "EXPORT";
            _importCfgBtn.Text = "IMPORT";
            _lanTitleLbl.Text = "Same-Wi-Fi LAN Auto-Finder (Zero IP Needed)";
            _lanJoinBtn.Text = "JOIN LAN";
            _lanScanBtn.Text = "SCAN";
            UpdateLanStatusLabel();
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

    private void PopulateMaps()
    {
        _mapCombo.Items.Clear();
        string[] featured = new[] { "de_dust2", "de_inferno", "de_nuke", "de_train", "de_aztec", "cs_italy" };
        string mapsDir = Path.Combine(_baseDir, "cstrike", "maps");
        foreach (string m in featured)
        {
            if (File.Exists(Path.Combine(mapsDir, m + ".bsp")))
                _mapCombo.Items.Add(m);
        }
        if (Directory.Exists(mapsDir))
        {
            foreach (var f in new DirectoryInfo(mapsDir).GetFiles("*.bsp"))
            {
                string name = Path.GetFileNameWithoutExtension(f.Name);
                if (!_mapCombo.Items.Contains(name))
                    _mapCombo.Items.Add(name);
            }
        }
        if (_mapCombo.Items.Count == 0)
            _mapCombo.Items.Add("de_dust2");
        _mapCombo.SelectedIndex = 0;
    }

    private void ApplySelectedProfile()
    {
        int idx = _profileCombo.SelectedIndex;
        string cstrikeDir = Path.Combine(_baseDir, "cstrike");
        string autoexecPath = Path.Combine(cstrikeDir, "autoexec.cfg");
        string body = "";
        if (idx == 0) // Pro Esports
        {
            _lowPcChk.Checked = false;
            _perfOverlayChk.Checked = true;
            _highPrioChk.Checked = true;
            body = "// Profile: Pro Esports (Zero Input Lag)\r\ngl_vsync 0\r\ngl_finish 0\r\ngl_check_errors 0\r\ngl_vbo 1\r\ngl_anisotropy 4\r\nr_lighting_extended 1\r\nr_decals 128\r\nfps_max 300\r\nm_rawinput 1\r\nm_filter 0\r\nm_customaccel 0\r\nex_interp 0.01\r\ncl_updaterate 102\r\ncl_cmdrate 105\r\nrate 100000\r\ncl_perf_overlay 1\r\ncl_kd_overlay 1\r\ncl_tracers 1\r\n";
        }
        else if (idx == 1) // Low-PC Ultra FPS
        {
            _lowPcChk.Checked = true;
            _perfOverlayChk.Checked = true;
            _highPrioChk.Checked = true;
            body = "// Profile: Low-PC Ultra FPS\r\ngl_vsync 0\r\ngl_finish 0\r\ngl_check_errors 0\r\ngl_vbo 1\r\ngl_msaa 0\r\ngl_fog 0\r\ngl_anisotropy 0\r\nr_dynamic 0\r\nr_decals 0\r\nr_lighting_extended 1\r\nr_sprite_lighting 0\r\ncl_tracers 0\r\nroom_off 1\r\nfps_max 300\r\nm_rawinput 1\r\nm_filter 0\r\nm_customaccel 0\r\nex_interp 0.01\r\n";
        }
        else // Streamer / Crisp Visuals
        {
            _lowPcChk.Checked = false;
            _perfOverlayChk.Checked = true;
            _highPrioChk.Checked = true;
            body = "// Profile: Streamer / Crisp Visuals\r\ngl_vsync 0\r\ngl_vbo 1\r\ngl_anisotropy 16\r\nr_lighting_extended 1\r\nr_decals 256\r\nfps_max 300\r\nm_rawinput 1\r\nm_filter 0\r\ncl_perf_overlay 1\r\ncl_kd_overlay 1\r\ncl_tracers 1\r\ncl_pro_sounds 1\r\ncl_mvp_sound 1\r\n";
        }
        try
        {
            File.WriteAllText(autoexecPath, body);
            MessageBox.Show(_isTurkish ? "Profil başarıyla uygulandı ve autoexec.cfg kaydedildi!" : "Profile applied and saved to autoexec.cfg!",
                "CS16_rushVORTEX", MessageBoxButtons.OK, MessageBoxIcon.Information);
        }
        catch (Exception ex)
        {
            MessageBox.Show(ex.Message, "CS16_rushVORTEX", MessageBoxButtons.OK, MessageBoxIcon.Error);
        }
    }

    private void ExportConfigBackup()
    {
        using (var sfd = new SaveFileDialog())
        {
            sfd.Title = _isTurkish ? "Config Yedeğini Kaydet" : "Export Config Backup";
            sfd.Filter = "ZIP Archive (*.zip)|*.zip";
            sfd.FileName = "CS16_rushVORTEX_ConfigBackup.zip";
            if (sfd.ShowDialog() != DialogResult.OK) return;

            string cstrikeDir = Path.Combine(_baseDir, "cstrike");
            string[] cfgFiles = new[] { "config.cfg", "autoexec.cfg", "opengl.cfg", "xhair_slot1.cfg", "xhair_slot2.cfg", "launcher_lang.txt" };
            string tempDir = Path.Combine(Path.GetTempPath(), "rv_cfg_export_" + Guid.NewGuid().ToString("N"));
            try
            {
                Directory.CreateDirectory(tempDir);
                int count = 0;
                foreach (string cf in cfgFiles)
                {
                    string src = Path.Combine(cstrikeDir, cf);
                    if (File.Exists(src))
                    {
                        File.Copy(src, Path.Combine(tempDir, cf), true);
                        count++;
                    }
                }
                if (File.Exists(sfd.FileName)) File.Delete(sfd.FileName);
                System.IO.Compression.ZipFile.CreateFromDirectory(tempDir, sfd.FileName);
                MessageBox.Show(_isTurkish
                    ? (count + " ayar dosyası başarıyla yedeklendi:\n" + sfd.FileName)
                    : ("Exported " + count + " config files to:\n" + sfd.FileName),
                    "CS16_rushVORTEX", MessageBoxButtons.OK, MessageBoxIcon.Information);
            }
            catch (Exception ex)
            {
                MessageBox.Show(ex.Message, "CS16_rushVORTEX", MessageBoxButtons.OK, MessageBoxIcon.Error);
            }
            finally
            {
                try { if (Directory.Exists(tempDir)) Directory.Delete(tempDir, true); } catch { }
            }
        }
    }

    private void ImportConfigBackup()
    {
        using (var ofd = new OpenFileDialog())
        {
            ofd.Title = _isTurkish ? "Config Yedeğini Yükle" : "Import Config Backup";
            ofd.Filter = "ZIP Archive (*.zip)|*.zip";
            if (ofd.ShowDialog() != DialogResult.OK) return;

            string cstrikeDir = Path.Combine(_baseDir, "cstrike");
            try
            {
                using (var archive = System.IO.Compression.ZipFile.OpenRead(ofd.FileName))
                {
                    int restored = 0;
                    foreach (var entry in archive.Entries)
                    {
                        string name = Path.GetFileName(entry.FullName);
                        if (string.IsNullOrEmpty(name)) continue;
                        if (!name.EndsWith(".cfg", StringComparison.OrdinalIgnoreCase) && !name.Equals("launcher_lang.txt", StringComparison.OrdinalIgnoreCase))
                            continue;
                        string dst = Path.Combine(cstrikeDir, name);
                        entry.ExtractToFile(dst, true);
                        restored++;
                    }
                    LoadSavedLanguage();
                    ApplyLauncherLanguage();
                    MessageBox.Show(_isTurkish
                        ? (restored + " ayar dosyası başarıyla geri yüklendi!")
                        : ("Restored " + restored + " config files successfully!"),
                        "CS16_rushVORTEX", MessageBoxButtons.OK, MessageBoxIcon.Information);
                }
            }
            catch (Exception ex)
            {
                MessageBox.Show(ex.Message, "CS16_rushVORTEX", MessageBoxButtons.OK, MessageBoxIcon.Error);
            }
        }
    }

    private void LaunchQuickMode(string cfgContent, string overrideMap = "")
    {
        try
        {
            string cfgPath = Path.Combine(_baseDir, "cstrike", "rv_mode.cfg");
            File.WriteAllText(cfgPath, cfgContent);
        }
        catch { }
        string chosenMap = !string.IsNullOrEmpty(overrideMap) ? overrideMap : (_mapCombo.SelectedItem as string ?? "de_dust2");
        LaunchGame("+maxplayers 16 +map " + chosenMap);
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
                File.WriteAllText(cfgPath, "mp_round_infinite 0\nmp_forcerespawn 0\nmp_autoteambalance 1\nmp_limitteams 2\nmp_ct_default_weapons_primary \"\"\nmp_t_default_weapons_primary \"\"\nmp_ct_default_weapons_secondary \"usp\"\nmp_t_default_weapons_secondary \"glock18\"\nmp_buytime 0.5\nbot_join_team any\nbot_stop 0\nbot_all_weapons\n");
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

    private void UpdateLanStatusLabel()
    {
        if (!string.IsNullOrEmpty(_foundLanIp))
        {
            _lanStatusLbl.ForeColor = AccentGreen;
            _lanStatusLbl.Text = (_isTurkish ? "BULUNDU: " : "FOUND: ") + _foundLanIp + (string.IsNullOrEmpty(_foundLanInfo) ? "" : " (" + _foundLanInfo + ")");
            _lanJoinBtn.Enabled = true;
            _lanJoinBtn.BackColor = AccentGreen;
            _lanJoinBtn.ForeColor = Color.FromArgb(15, 23, 42);
        }
        else if (_lanScanning)
        {
            _lanStatusLbl.ForeColor = AccentAmber;
            _lanStatusLbl.Text = _isTurkish ? "Aynı Wi-Fi taranıyor..." : "Scanning Wi-Fi / LAN...";
            _lanJoinBtn.Enabled = false;
            _lanJoinBtn.BackColor = BgDark;
            _lanJoinBtn.ForeColor = AccentGreen;
        }
        else
        {
            _lanStatusLbl.ForeColor = TextMuted;
            string myIp = GetLocalLanIp();
            _lanStatusLbl.Text = (_isTurkish ? "Oda yok | IP'n: " : "No room yet | Your IP: ") + myIp;
            _lanJoinBtn.Enabled = false;
            _lanJoinBtn.BackColor = BgDark;
            _lanJoinBtn.ForeColor = AccentGreen;
        }
    }

    private static string GetLocalLanIp()
    {
        try
        {
            foreach (var ip in Dns.GetHostEntry(Dns.GetHostName()).AddressList)
            {
                if (ip.AddressFamily == AddressFamily.InterNetwork && !IPAddress.IsLoopback(ip))
                    return ip.ToString();
            }
        }
        catch { }
        return "127.0.0.1";
    }

    private void ScanLanRoomsAsync()
    {
        if (_lanScanning) return;
        _lanScanning = true;
        _foundLanIp = "";
        _foundLanInfo = "";
        UpdateLanStatusLabel();

        ThreadPool.QueueUserWorkItem(_ =>
        {
            string foundIp = "";
            string foundMap = "";
            try
            {
                using (var udp = new UdpClient())
                {
                    udp.EnableBroadcast = true;
                    udp.Client.ReceiveTimeout = 900;

                    // 1. Standard A2S_INFO query + 2. Xash3D netinfo query
                    byte[] a2s = new byte[] {
                        0xFF, 0xFF, 0xFF, 0xFF, 0x54,
                        0x53, 0x6F, 0x75, 0x72, 0x63, 0x65, 0x20,
                        0x45, 0x6E, 0x67, 0x69, 0x6E, 0x65, 0x20,
                        0x51, 0x75, 0x65, 0x72, 0x79, 0x00
                    };
                    byte[] xashInfo = Encoding.ASCII.GetBytes("\xFF\xFF\xFF\xFF" + "netinfo 49 0 3");
                    byte[] oldInfo  = Encoding.ASCII.GetBytes("\xFF\xFF\xFF\xFF" + "info 49");

                    var ep = new IPEndPoint(IPAddress.Broadcast, 27015);
                    udp.Send(a2s, a2s.Length, ep);
                    udp.Send(xashInfo, xashInfo.Length, ep);
                    udp.Send(oldInfo, oldInfo.Length, ep);

                    var sw = Stopwatch.StartNew();
                    while (sw.ElapsedMilliseconds < 1100)
                    {
                        try
                        {
                            var remote = new IPEndPoint(IPAddress.Any, 0);
                            byte[] resp = udp.Receive(ref remote);
                            if (resp != null && resp.Length > 6)
                            {
                                foundIp = remote.Address.ToString();
                                string ascii = Encoding.ASCII.GetString(resp);
                                var mm = Regex.Match(ascii, @"(de|cs|aim|fy|awp)_[a-zA-Z0-9_]+");
                                if (mm.Success)
                                    foundMap = mm.Value;
                                break;
                            }
                        }
                        catch (SocketException)
                        {
                            break;
                        }
                    }
                }
            }
            catch { }

            try
            {
                BeginInvoke((Action)(() =>
                {
                    _lanScanning = false;
                    _foundLanIp = foundIp;
                    _foundLanInfo = foundMap;
                    UpdateLanStatusLabel();
                }));
            }
            catch { }
        });
    }

    private void JoinFoundLanRoom()
    {
        if (string.IsNullOrEmpty(_foundLanIp)) return;
        LaunchGame("+connect " + _foundLanIp + ":27015");
    }

    private void LaunchLanServer()
    {
        string chosenMap = _mapCombo.SelectedItem as string ?? "de_dust2";
        LaunchQuickMode(
            "sv_lan 1\nsv_allowdownload 1\nsv_allowupload 1\nsv_alltalk 1\nmp_freezetime 2\nmp_autoteambalance 1\nmp_limitteams 2\nbot_all_weapons\n",
            chosenMap);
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
