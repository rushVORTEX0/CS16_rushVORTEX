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
[assembly: AssemblyVersion("1.1.2.0")]

internal sealed class LauncherForm : Form
{
    private const string CurrentVersion = "v1.1.2";
    private const string ReleasesApiUrl = "https://api.github.com/repos/rushVORTEX0/CS16_rushVORTEX/releases/latest";
    private const string ReleasesWebUrl = "https://github.com/rushVORTEX0/CS16_rushVORTEX/releases/latest";
    private const string RepoWebUrl     = "https://github.com/rushVORTEX0/CS16_rushVORTEX";

    private readonly string _baseDir;

    // Header & Tabs
    private readonly Button _langBtn;
    private readonly Button _updateBtn;
    private readonly Button[] _tabBtns = new Button[4];
    private readonly Panel[] _tabPanels = new Panel[4];
    private int _activeTab = 0;

    // Tab 0: PLAY
    private readonly Button _playBtn;
    private readonly Button _srvBtn;
    private readonly Label _quickModesLbl;
    private readonly Label _mapLbl;
    private readonly ComboBox _mapCombo;
    private readonly Button _modeAwpBtn;
    private readonly Button _modeBhopBtn;
    private readonly Button _modeGunGameBtn;
    private readonly Button _modeClutchBtn;
    private readonly Button _modeChaosBtn;
    private readonly Button _modeHideSeekBtn;
    private readonly Label _hintLbl;

    // Tab 1: LAN HUB
    private readonly Label _lanMyIpTitle;
    private readonly Label _lanMyIpVal;
    private readonly Button _copyIpBtn;
    private readonly Label _lanTitleLbl;
    private readonly Label _lanStatusLbl;
    private readonly Button _lanJoinBtn;
    private readonly Button _lanScanBtn;
    private readonly Button _lanHostBtn;

    // Tab 2: SETTINGS & CONFIGS
    private readonly Label _resLbl;
    private readonly ComboBox _resCombo;
    private readonly Label _modeLbl;
    private readonly ComboBox _modeCombo;
    private readonly CheckBox _lowPcChk;
    private readonly CheckBox _perfOverlayChk;
    private readonly CheckBox _highPrioChk;
    private readonly Label _profileLbl;
    private readonly ComboBox _profileCombo;
    private readonly Button _applyProfBtn;
    private readonly Button _exportCfgBtn;
    private readonly Button _importCfgBtn;

    // Tab 3: REPLAYS
    private readonly Label _demoLbl;
    private readonly Label _demoHintLbl;
    private readonly ComboBox _demoCombo;
    private readonly Button _watchBtn;
    private readonly Button _refDemoBtn;

    // Footer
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

    private static readonly Color BgDark      = Color.FromArgb(13, 18, 30);
    private static readonly Color HeaderDark  = Color.FromArgb(17, 24, 39);
    private static readonly Color CardDark    = Color.FromArgb(22, 31, 46);
    private static readonly Color BorderCol   = Color.FromArgb(44, 59, 82);
    private static readonly Color AccentAmber = Color.FromArgb(245, 166, 35);
    private static readonly Color AccentGreen = Color.FromArgb(16, 185, 129);
    private static readonly Color AccentCyan  = Color.FromArgb(56, 189, 248);
    private static readonly Color TextLight   = Color.FromArgb(234, 240, 248);
    private static readonly Color TextMuted   = Color.FromArgb(148, 166, 190);

    public LauncherForm(string baseDir)
    {
        _baseDir = baseDir;

        Text = "CS16_rushVORTEX Launcher";
        ClientSize = new Size(620, 446);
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
        Controls.Add(new Panel { Dock = DockStyle.Top, Height = 3, BackColor = AccentAmber });

        // Header Bar
        var header = new Panel { Location = new Point(0, 3), Size = new Size(620, 62), BackColor = HeaderDark };
        Controls.Add(header);

        header.Controls.Add(new Label
        {
            Text = "CS16_rushVORTEX",
            Font = new Font("Segoe UI", 16f, FontStyle.Bold),
            ForeColor = Color.White,
            Location = new Point(20, 10),
            AutoSize = true
        });

        header.Controls.Add(new Label
        {
            Text = CurrentVersion + "  |  Xash3D FWGS  |  Zero Input Lag",
            Font = new Font("Segoe UI", 8.5f, FontStyle.Regular),
            ForeColor = AccentAmber,
            Location = new Point(22, 38),
            AutoSize = true
        });

        _updateBtn = CreateFlatButton("CHECK UPDATE", new Point(372, 16), new Size(134, 30), CardDark, TextLight, BorderCol);
        _updateBtn.Click += (s, e) =>
        {
            if (_updateReady) StartAutoUpdate();
            else CheckForUpdatesAsync(true);
        };
        header.Controls.Add(_updateBtn);

        _langBtn = CreateFlatButton("LANG: EN", new Point(514, 16), new Size(86, 30), CardDark, AccentAmber, AccentAmber);
        _langBtn.Click += (s, e) => ToggleLanguage();
        header.Controls.Add(_langBtn);

        // Navigation Tab Strip
        var navBar = new Panel { Location = new Point(0, 65), Size = new Size(620, 40), BackColor = Color.FromArgb(15, 21, 34) };
        navBar.Paint += (s, e) =>
        {
            using (var pen = new Pen(BorderCol, 1))
                e.Graphics.DrawLine(pen, 0, navBar.Height - 1, navBar.Width, navBar.Height - 1);
        };
        Controls.Add(navBar);

        string[] initTabNames = { "PLAY", "LAN HUB", "SETTINGS", "REPLAYS" };
        for (int i = 0; i < 4; i++)
        {
            int tabIdx = i;
            var tb = new Button
            {
                Text = initTabNames[i],
                Font = new Font("Segoe UI", 9f, FontStyle.Bold),
                Location = new Point(20 + i * 146, 4),
                Size = new Size(140, 32),
                BackColor = Color.Transparent,
                ForeColor = TextMuted,
                FlatStyle = FlatStyle.Flat,
                Cursor = Cursors.Hand
            };
            tb.FlatAppearance.BorderSize = 0;
            tb.Click += (s, e) => SwitchTab(tabIdx);
            navBar.Controls.Add(tb);
            _tabBtns[i] = tb;

            var tp = new Panel
            {
                Location = new Point(20, 118),
                Size = new Size(580, 276),
                BackColor = BgDark,
                Visible = (i == 0)
            };
            Controls.Add(tp);
            _tabPanels[i] = tp;
        }

        // ==================== TAB 0: PLAY ====================
        var pPlay = _tabPanels[0];

        _playBtn = new Button
        {
            Text = "PLAY CS 1.6",
            Font = new Font("Segoe UI", 12.5f, FontStyle.Bold),
            Location = new Point(0, 0),
            Size = new Size(376, 52),
            BackColor = AccentAmber,
            ForeColor = BgDark,
            FlatStyle = FlatStyle.Flat,
            Cursor = Cursors.Hand
        };
        _playBtn.FlatAppearance.BorderSize = 0;
        _playBtn.Click += (s, e) => LaunchGame();
        pPlay.Controls.Add(_playBtn);

        _srvBtn = CreateFlatButton("HOST LAN SERVER", new Point(388, 0), new Size(192, 52), CardDark, TextLight, BorderCol);
        _srvBtn.Font = new Font("Segoe UI", 10f, FontStyle.Bold);
        _srvBtn.Click += (s, e) => LaunchLanServer();
        pPlay.Controls.Add(_srvBtn);

        var qCard = CreateCard(new Point(0, 66), new Size(580, 166));
        pPlay.Controls.Add(qCard);

        _quickModesLbl = new Label
        {
            Text = "QUICK GAME MODES (1-CLICK LAUNCH)",
            Font = new Font("Segoe UI", 9f, FontStyle.Bold),
            ForeColor = TextLight,
            Location = new Point(16, 14),
            AutoSize = true
        };
        qCard.Controls.Add(_quickModesLbl);

        _mapLbl = new Label
        {
            Text = "Map:",
            ForeColor = TextMuted,
            Location = new Point(332, 14),
            AutoSize = true
        };
        qCard.Controls.Add(_mapLbl);

        _mapCombo = new ComboBox
        {
            Location = new Point(378, 10),
            Width = 184,
            DropDownStyle = ComboBoxStyle.DropDownList,
            BackColor = BgDark,
            ForeColor = AccentAmber,
            FlatStyle = FlatStyle.Flat
        };
        qCard.Controls.Add(_mapCombo);
        PopulateMaps();

        _modeAwpBtn = CreateFlatButton("AWP ARENA", new Point(16, 48), new Size(174, 44), BgDark, AccentAmber, AccentAmber);
        _modeAwpBtn.Click += (s, e) => LaunchQuickMode(
            "sv_cheats 1\ncl_gungame 0\ncl_quick_mode 1\ncl_chaos_mode 0\nmp_freezetime 0\nmp_forcerespawn 1\nmp_buytime 0\nmp_ct_default_weapons_primary \"awp\"\nmp_t_default_weapons_primary \"awp\"\nmp_ct_default_weapons_secondary \"\"\nmp_t_default_weapons_secondary \"\"\nmp_autoteambalance 1\nmp_limitteams 2\nbot_snipers_only\nbot_allow_rogues 0\nbot_allow_pistols 0\nbot_quota 8\nsv_restart 1\n");
        qCard.Controls.Add(_modeAwpBtn);

        _modeBhopBtn = CreateFlatButton("KNIFE + BHOP", new Point(202, 48), new Size(174, 44), BgDark, AccentCyan, AccentCyan);
        _modeBhopBtn.Click += (s, e) => LaunchQuickMode(
            "sv_cheats 1\ncl_gungame 0\ncl_quick_mode 2\ncl_chaos_mode 0\nsv_autobunnyhopping 1\nsv_enablebunnyhopping 1\nsv_airaccelerate 100\nmp_freezetime 0\nmp_buytime 0\nmp_ct_default_weapons_primary \"\"\nmp_t_default_weapons_primary \"\"\nmp_ct_default_weapons_secondary \"\"\nmp_t_default_weapons_secondary \"\"\nbot_knives_only\nbot_allow_rogues 0\nbot_quota 8\nsv_restart 1\n");
        qCard.Controls.Add(_modeBhopBtn);

        _modeGunGameBtn = CreateFlatButton("GUN GAME (20 KILL)", new Point(388, 48), new Size(174, 44), BgDark, AccentGreen, AccentGreen);
        _modeGunGameBtn.Click += (s, e) => LaunchQuickMode(
            "sv_cheats 1\ncl_quick_mode 0\ncl_chaos_mode 0\ncl_gungame 1\nbot_all_weapons\nbot_quota 8\n");
        qCard.Controls.Add(_modeGunGameBtn);

        _modeClutchBtn = CreateFlatButton("1v5 CLUTCH", new Point(16, 104), new Size(174, 44), BgDark, Color.FromArgb(248, 113, 113), Color.FromArgb(239, 68, 68));
        _modeClutchBtn.Click += (s, e) => LaunchQuickMode(
            "cl_gungame 0\ncl_quick_mode 3\ncl_chaos_mode 0\nmp_ct_default_weapons_primary \"\"\nmp_t_default_weapons_primary \"\"\nmp_ct_default_weapons_secondary \"usp\"\nmp_t_default_weapons_secondary \"glock18\"\nmp_buytime 0.5\nmp_autoteambalance 0\nmp_limitteams 0\nbot_difficulty 3\nbot_all_weapons\nbot_kick\nbot_quota 0\nbot_add_t\nbot_add_t\nbot_add_t\nbot_add_t\nbot_add_t\nmp_freezetime 2\nsv_restart 1\n");
        qCard.Controls.Add(_modeClutchBtn);

        _modeChaosBtn = CreateFlatButton("CHAOS PARTY", new Point(202, 104), new Size(174, 44), BgDark, Color.FromArgb(192, 132, 252), Color.FromArgb(192, 132, 252));
        _modeChaosBtn.Click += (s, e) => LaunchQuickMode(
            "sv_cheats 1\ncl_gungame 0\ncl_quick_mode 0\ncl_chaos_mode 1\nmp_ct_default_weapons_primary \"\"\nmp_t_default_weapons_primary \"\"\nmp_ct_default_weapons_secondary \"usp\"\nmp_t_default_weapons_secondary \"glock18\"\nmp_freezetime 2\nbot_all_weapons\nbot_quota 9\n");
        qCard.Controls.Add(_modeChaosBtn);

        _modeHideSeekBtn = CreateFlatButton("HIDE & SEEK", new Point(388, 104), new Size(174, 44), BgDark, Color.FromArgb(251, 146, 60), Color.FromArgb(251, 146, 60));
        _modeHideSeekBtn.Click += (s, e) => LaunchQuickMode(
            "cl_gungame 0\ncl_quick_mode 0\ncl_chaos_mode 0\nsys_timescale 1\nbot_quota 0\nbot_kick\nmp_buytime 0\nmp_flashlight 1\nsv_autobunnyhopping 1\nsv_enablebunnyhopping 1\nsv_airaccelerate 100\nsv_gravity 650\nmp_ct_default_weapons_primary \"\"\nmp_t_default_weapons_primary \"\"\nmp_ct_default_weapons_secondary \"\"\nmp_t_default_weapons_secondary \"\"\nmp_freezetime 5\nmp_roundtime 4\nsv_restart 1\n");
        qCard.Controls.Add(_modeHideSeekBtn);

        _hintLbl = new Label
        {
            Text = "In-Game Quick Command Menu: [H] or [INS]   |   Live Round Info: Hold [ALT]",
            Font = new Font("Segoe UI", 8.5f, FontStyle.Italic),
            ForeColor = TextMuted,
            Location = new Point(2, 246),
            AutoSize = true
        };
        pPlay.Controls.Add(_hintLbl);

        // ==================== TAB 1: LAN HUB ====================
        var pLan = _tabPanels[1];

        var lanFindCard = CreateCard(new Point(0, 0), new Size(580, 126));
        pLan.Controls.Add(lanFindCard);

        _lanTitleLbl = new Label
        {
            Text = "SAME-WI-FI AUTO LAN ROOM FINDER (ZERO IP NEEDED)",
            Font = new Font("Segoe UI", 9f, FontStyle.Bold),
            ForeColor = TextLight,
            Location = new Point(16, 14),
            AutoSize = true
        };
        lanFindCard.Controls.Add(_lanTitleLbl);

        _lanStatusLbl = new Label
        {
            Text = "Scanning Wi-Fi / LAN...",
            Font = new Font("Segoe UI", 10f, FontStyle.Bold),
            ForeColor = AccentAmber,
            Location = new Point(16, 44),
            Size = new Size(540, 24),
            AutoEllipsis = true
        };
        lanFindCard.Controls.Add(_lanStatusLbl);

        _lanJoinBtn = CreateFlatButton("JOIN LAN ROOM", new Point(16, 76), new Size(390, 36), BgDark, AccentGreen, AccentGreen);
        _lanJoinBtn.Enabled = false;
        _lanJoinBtn.Click += (s, e) => JoinFoundLanRoom();
        lanFindCard.Controls.Add(_lanJoinBtn);

        _lanScanBtn = CreateFlatButton("SCAN WI-FI", new Point(418, 76), new Size(144, 36), BgDark, AccentCyan, AccentCyan);
        _lanScanBtn.Click += (s, e) => ScanLanRoomsAsync();
        lanFindCard.Controls.Add(_lanScanBtn);

        var lanHostCard = CreateCard(new Point(0, 140), new Size(580, 126));
        pLan.Controls.Add(lanHostCard);

        _lanMyIpTitle = new Label
        {
            Text = "HOST A LAN ROOM ON YOUR WI-FI",
            Font = new Font("Segoe UI", 9f, FontStyle.Bold),
            ForeColor = TextLight,
            Location = new Point(16, 14),
            AutoSize = true
        };
        lanHostCard.Controls.Add(_lanMyIpTitle);

        _lanMyIpVal = new Label
        {
            Text = "Your Local IP: " + GetLocalLanIp() + ":27015",
            Font = new Font("Segoe UI", 10f, FontStyle.Regular),
            ForeColor = AccentCyan,
            Location = new Point(16, 44),
            AutoSize = true
        };
        lanHostCard.Controls.Add(_lanMyIpVal);

        _lanHostBtn = CreateFlatButton("START LAN SERVER (SELECTED MAP)", new Point(16, 76), new Size(390, 36), AccentAmber, BgDark, AccentAmber);
        _lanHostBtn.Click += (s, e) => LaunchLanServer();
        lanHostCard.Controls.Add(_lanHostBtn);

        _copyIpBtn = CreateFlatButton("COPY IP", new Point(418, 76), new Size(144, 36), BgDark, TextLight, BorderCol);
        _copyIpBtn.Click += (s, e) =>
        {
            try
            {
                Clipboard.SetText(GetLocalLanIp() + ":27015");
                MessageBox.Show(_isTurkish ? "LAN IP adresin kopyalandı:\n" + GetLocalLanIp() + ":27015" : "Copied your LAN IP:\n" + GetLocalLanIp() + ":27015",
                    "CS16_rushVORTEX", MessageBoxButtons.OK, MessageBoxIcon.Information);
            }
            catch { }
        };
        lanHostCard.Controls.Add(_copyIpBtn);

        // ==================== TAB 2: SETTINGS & CONFIGS ====================
        var pSet = _tabPanels[2];

        var dispCard = CreateCard(new Point(0, 0), new Size(580, 174));
        pSet.Controls.Add(dispCard);

        _resLbl = new Label { Text = "Resolution", ForeColor = TextMuted, Location = new Point(16, 14), AutoSize = true };
        dispCard.Controls.Add(_resLbl);
        _resCombo = new ComboBox
        {
            Location = new Point(16, 36),
            Width = 262,
            DropDownStyle = ComboBoxStyle.DropDownList,
            BackColor = BgDark,
            ForeColor = TextLight,
            FlatStyle = FlatStyle.Flat
        };
        _resCombo.Items.AddRange(new object[] { "Auto (Native)", "1920x1080", "1600x900", "1280x720", "1024x768 (4:3)", "800x600 (Low-PC)" });
        _resCombo.SelectedIndex = 0;
        dispCard.Controls.Add(_resCombo);

        _modeLbl = new Label { Text = "Display Mode", ForeColor = TextMuted, Location = new Point(300, 14), AutoSize = true };
        dispCard.Controls.Add(_modeLbl);
        _modeCombo = new ComboBox
        {
            Location = new Point(300, 36),
            Width = 262,
            DropDownStyle = ComboBoxStyle.DropDownList,
            BackColor = BgDark,
            ForeColor = TextLight,
            FlatStyle = FlatStyle.Flat
        };
        _modeCombo.Items.AddRange(new object[] { "Fullscreen", "Windowed" });
        _modeCombo.SelectedIndex = 0;
        dispCard.Controls.Add(_modeCombo);

        _lowPcChk = new CheckBox { Text = "Low-PC Ultra FPS Mode (Max FPS for older GPUs)", Location = new Point(18, 78), AutoSize = true, ForeColor = TextLight };
        dispCard.Controls.Add(_lowPcChk);

        _perfOverlayChk = new CheckBox { Text = "Live Perf Overlay (FPS / Frame Time ms / Ping)", Location = new Point(18, 108), AutoSize = true, ForeColor = TextLight, Checked = true };
        dispCard.Controls.Add(_perfOverlayChk);

        _highPrioChk = new CheckBox { Text = "High CPU Priority + Raw Mouse Input (Zero Lag)", Location = new Point(18, 138), AutoSize = true, ForeColor = TextLight, Checked = true };
        dispCard.Controls.Add(_highPrioChk);

        var profCard = CreateCard(new Point(0, 186), new Size(580, 82));
        pSet.Controls.Add(profCard);

        _profileLbl = new Label { Text = "CONFIG PROFILES & BACKUP (EXPORT / IMPORT)", Font = new Font("Segoe UI", 8.5f, FontStyle.Bold), ForeColor = TextLight, Location = new Point(16, 12), AutoSize = true };
        profCard.Controls.Add(_profileLbl);

        _profileCombo = new ComboBox
        {
            Location = new Point(16, 38),
            Width = 248,
            DropDownStyle = ComboBoxStyle.DropDownList,
            BackColor = BgDark,
            ForeColor = TextLight,
            FlatStyle = FlatStyle.Flat
        };
        _profileCombo.Items.AddRange(new object[] { "Pro Esports (Zero Lag)", "Low-PC Ultra FPS", "Streamer / Crisp Visuals" });
        _profileCombo.SelectedIndex = 0;
        profCard.Controls.Add(_profileCombo);

        _applyProfBtn = CreateFlatButton("APPLY", new Point(274, 36), new Size(88, 30), BgDark, AccentAmber, AccentAmber);
        _applyProfBtn.Click += (s, e) => ApplySelectedProfile();
        profCard.Controls.Add(_applyProfBtn);

        _exportCfgBtn = CreateFlatButton("EXPORT", new Point(370, 36), new Size(92, 30), BgDark, AccentCyan, AccentCyan);
        _exportCfgBtn.Click += (s, e) => ExportConfigBackup();
        profCard.Controls.Add(_exportCfgBtn);

        _importCfgBtn = CreateFlatButton("IMPORT", new Point(470, 36), new Size(92, 30), BgDark, AccentGreen, AccentGreen);
        _importCfgBtn.Click += (s, e) => ImportConfigBackup();
        profCard.Controls.Add(_importCfgBtn);

        // ==================== TAB 3: REPLAYS ====================
        var pDemo = _tabPanels[3];
        var demoCard = CreateCard(new Point(0, 0), new Size(580, 148));
        pDemo.Controls.Add(demoCard);

        _demoLbl = new Label
        {
            Text = "RECORDED MATCH DEMOS (0 FPS LAG REPLAYS)",
            Font = new Font("Segoe UI", 9.5f, FontStyle.Bold),
            ForeColor = TextLight,
            Location = new Point(16, 16),
            AutoSize = true
        };
        demoCard.Controls.Add(_demoLbl);

        _demoHintLbl = new Label
        {
            Text = "Record any match in-game via [H / INS] -> HUD & TOOLS -> Start Demo Recording.",
            ForeColor = TextMuted,
            Location = new Point(16, 42),
            AutoSize = true
        };
        demoCard.Controls.Add(_demoHintLbl);

        _demoCombo = new ComboBox
        {
            Location = new Point(16, 82),
            Width = 356,
            DropDownStyle = ComboBoxStyle.DropDownList,
            BackColor = BgDark,
            ForeColor = TextLight,
            FlatStyle = FlatStyle.Flat
        };
        demoCard.Controls.Add(_demoCombo);

        _watchBtn = CreateFlatButton("WATCH DEMO", new Point(382, 80), new Size(106, 32), Color.FromArgb(30, 58, 138), Color.White, Color.FromArgb(59, 130, 246));
        _watchBtn.Click += (s, e) => WatchSelectedDemo();
        demoCard.Controls.Add(_watchBtn);

        _refDemoBtn = CreateFlatButton("REFRESH", new Point(494, 80), new Size(68, 32), BgDark, TextMuted, BorderCol);
        _refDemoBtn.Click += (s, e) => RefreshDemos();
        demoCard.Controls.Add(_refDemoBtn);

        RefreshDemos();

        // ==================== FOOTER BAR ====================
        var footer = new Panel { Location = new Point(0, 402), Size = new Size(620, 44), BackColor = HeaderDark };
        footer.Paint += (s, e) =>
        {
            using (var pen = new Pen(BorderCol, 1))
                e.Graphics.DrawLine(pen, 0, 0, footer.Width, 0);
        };
        Controls.Add(footer);

        _updateLink = new LinkLabel
        {
            Text = "Checking GitHub for updates...",
            Location = new Point(20, 14),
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
        footer.Controls.Add(_updateLink);

        _updateProgress = new ProgressBar
        {
            Location = new Point(240, 16),
            Size = new Size(170, 12),
            Minimum = 0,
            Maximum = 100,
            Style = ProgressBarStyle.Continuous,
            Visible = false
        };
        footer.Controls.Add(_updateProgress);

        var repoLink = new LinkLabel
        {
            Text = "github.com/rushVORTEX0",
            Location = new Point(448, 14),
            AutoSize = true,
            LinkColor = AccentCyan,
            ActiveLinkColor = Color.White,
            LinkBehavior = LinkBehavior.HoverUnderline
        };
        repoLink.LinkClicked += (s, e) =>
        {
            try { Process.Start(new ProcessStartInfo(RepoWebUrl) { UseShellExecute = true }); } catch { }
        };
        footer.Controls.Add(repoLink);

        LoadSavedLanguage();
        ApplyLauncherLanguage();
        SwitchTab(0);

        AcceptButton = _playBtn;
        Shown += (s, e) =>
        {
            CheckForUpdatesAsync(false);
            ScanLanRoomsAsync();
        };
    }

    private Panel CreateCard(Point loc, Size sz)
    {
        var p = new Panel { Location = loc, Size = sz, BackColor = CardDark };
        p.Paint += (s, e) =>
        {
            using (var pen = new Pen(BorderCol, 1))
                e.Graphics.DrawRectangle(pen, 0, 0, p.Width - 1, p.Height - 1);
        };
        return p;
    }

    private Button CreateFlatButton(string text, Point loc, Size sz, Color bg, Color fg, Color border)
    {
        var b = new Button
        {
            Text = text,
            Font = new Font("Segoe UI", 8.5f, FontStyle.Bold),
            Location = loc,
            Size = sz,
            BackColor = bg,
            ForeColor = fg,
            FlatStyle = FlatStyle.Flat,
            Cursor = Cursors.Hand
        };
        b.FlatAppearance.BorderColor = border;
        b.FlatAppearance.BorderSize = 1;
        return b;
    }

    private void SwitchTab(int idx)
    {
        _activeTab = idx;
        for (int i = 0; i < 4; i++)
        {
            _tabPanels[i].Visible = (i == idx);
            _tabBtns[i].ForeColor = (i == idx) ? AccentAmber : TextMuted;
            _tabBtns[i].BackColor = (i == idx) ? CardDark : Color.Transparent;
        }
        if (idx == 1) ScanLanRoomsAsync();
        if (idx == 3) RefreshDemos();
    }

    private void CheckForUpdatesAsync(bool showUpToDateAlert)
    {
        if (_isUpdating) return;
        _updateBtn.Enabled = false;
        _updateLink.Text = _isTurkish ? "GitHub kontrol ediliyor..." : "Checking GitHub for updates...";

        ThreadPool.QueueUserWorkItem(_ =>
        {
            try
            {
                ServicePointManager.SecurityProtocol = (SecurityProtocolType)3072;
                var req = (HttpWebRequest)WebRequest.Create(ReleasesApiUrl);
                req.UserAgent = "CS16_rushVORTEX-Launcher";
                req.Timeout = 7000;
                using (var resp = (HttpWebResponse)req.GetResponse())
                using (var sr = new StreamReader(resp.GetResponseStream()))
                {
                    string json = sr.ReadToEnd();
                    var mTag = Regex.Match(json, "\"tag_name\"\\s*:\\s*\"([^\"]+)\"");
                    if (!mTag.Success) return;
                    string latest = mTag.Groups[1].Value.Trim();

                    string patchUrl = "";
                    foreach (Match mUrl in Regex.Matches(json, "\"browser_download_url\"\\s*:\\s*\"([^\"]+)\""))
                    {
                        string u = mUrl.Groups[1].Value;
                        if (u.IndexOf("patch.zip", StringComparison.OrdinalIgnoreCase) >= 0)
                        {
                            patchUrl = u;
                            break;
                        }
                    }

                    BeginInvoke((Action)(() =>
                    {
                        _latestTag = latest;
                        _patchDownloadUrl = patchUrl;
                        _updateBtn.Enabled = true;

                        if (!string.Equals(latest, CurrentVersion, StringComparison.OrdinalIgnoreCase))
                        {
                            _updateReady = !string.IsNullOrEmpty(patchUrl);
                            _updateLink.Text = (_isTurkish ? "Yeni sürüm hazır: " : "New update ready: ") + latest;
                            _updateLink.LinkColor = AccentGreen;
                            if (_updateReady)
                            {
                                _updateBtn.Text = (_isTurkish ? "GÜNCELLE " : "UPDATE ") + latest;
                                _updateBtn.BackColor = AccentGreen;
                                _updateBtn.ForeColor = BgDark;
                                _updateBtn.FlatAppearance.BorderColor = AccentGreen;
                            }
                        }
                        else
                        {
                            _updateReady = false;
                            _updateLink.Text = (_isTurkish ? "Güncelsin (" : "Up to date (") + CurrentVersion + ")";
                            _updateLink.LinkColor = TextMuted;
                            _updateBtn.Text = _isTurkish ? "GÜNCELLEME" : "CHECK UPDATE";
                            if (showUpToDateAlert)
                                MessageBox.Show((_isTurkish ? "Zaten en güncel sürümü kullanıyorsun (" : "You are already on the latest version (") + CurrentVersion + ").",
                                    "CS16_rushVORTEX", MessageBoxButtons.OK, MessageBoxIcon.Information);
                        }
                    }));
                }
            }
            catch
            {
                try
                {
                    BeginInvoke((Action)(() =>
                    {
                        _updateBtn.Enabled = true;
                        _updateLink.Text = (_isTurkish ? "Çevrimdışı (" : "Offline (") + CurrentVersion + ")";
                    }));
                }
                catch { }
            }
        });
    }

    private void StartAutoUpdate()
    {
        if (_isUpdating || string.IsNullOrEmpty(_patchDownloadUrl)) return;
        _isUpdating = true;
        _playBtn.Enabled = false;
        _srvBtn.Enabled = false;
        _updateBtn.Enabled = false;
        _updateProgress.Value = 0;
        _updateProgress.Visible = true;
        _updateLink.Text = (_isTurkish ? "İndiriliyor " : "Downloading ") + _latestTag + "...";
        _updateLink.LinkColor = AccentAmber;

        string tempZip = Path.Combine(Path.GetTempPath(), "cs16_rushvortex_patch_" + _latestTag + ".zip");
        string tempDir = Path.Combine(Path.GetTempPath(), "cs16_rushvortex_patch_ext");

        ThreadPool.QueueUserWorkItem(_ =>
        {
            try
            {
                ServicePointManager.SecurityProtocol = (SecurityProtocolType)3072;
                if (File.Exists(tempZip)) File.Delete(tempZip);
                if (Directory.Exists(tempDir)) Directory.Delete(tempDir, true);

                using (var wc = new WebClient())
                {
                    wc.Headers.Add("User-Agent", "CS16_rushVORTEX-Launcher");
                    wc.DownloadProgressChanged += (s, ev) =>
                    {
                        try { BeginInvoke((Action)(() => { _updateProgress.Value = Math.Min(100, ev.ProgressPercentage); })); } catch { }
                    };
                    var done = new ManualResetEvent(false);
                    Exception dlErr = null;
                    wc.DownloadFileCompleted += (s, ev) => { dlErr = ev.Error; done.Set(); };
                    wc.DownloadFileAsync(new Uri(_patchDownloadUrl), tempZip);
                    done.WaitOne();
                    if (dlErr != null) throw dlErr;
                }

                BeginInvoke((Action)(() => { _updateLink.Text = _isTurkish ? "Kuruluyor..." : "Installing update..."; }));
                ZipFile.ExtractToDirectory(tempZip, tempDir);
                BeginInvoke((Action)(() => ApplyExtractedPatchAndRestart(tempDir, tempZip)));
            }
            catch (Exception ex)
            {
                try
                {
                    BeginInvoke((Action)(() =>
                    {
                        _isUpdating = false;
                        _playBtn.Enabled = true;
                        _srvBtn.Enabled = true;
                        _updateBtn.Enabled = true;
                        _updateProgress.Visible = false;
                        MessageBox.Show("Auto-update error:\n" + ex.Message, "CS16_rushVORTEX", MessageBoxButtons.OK, MessageBoxIcon.Warning);
                    }));
                }
                catch { }
            }
        });
    }

    private void ApplyExtractedPatchAndRestart(string extractedDir, string zipFile)
    {
        try
        {
            foreach (var p in Process.GetProcessesByName("xash3d"))
                try { p.Kill(); p.WaitForExit(1500); } catch { }

            string helperBat = Path.Combine(Path.GetTempPath(), "cs16_rushvortex_apply_update.bat");
            string exePath = Path.Combine(_baseDir, "CS16_rushVORTEX.exe");
            string script =
                "@echo off\r\n" +
                "timeout /t 1 /nobreak >nul\r\n" +
                "xcopy /E /Y /Q \"" + extractedDir + "\\*\" \"" + _baseDir.TrimEnd('\\') + "\\\" >nul\r\n" +
                "rmdir /S /Q \"" + extractedDir + "\" >nul 2>&1\r\n" +
                "del /Q \"" + zipFile + "\" >nul 2>&1\r\n" +
                "start \"\" \"" + exePath + "\"\r\n" +
                "del \"%~f0\"\r\n";
            File.WriteAllText(helperBat, script);
            Process.Start(new ProcessStartInfo { FileName = "cmd.exe", Arguments = "/c \"" + helperBat + "\"", WindowStyle = ProcessWindowStyle.Hidden, CreateNoWindow = true, UseShellExecute = false });
            Close();
        }
        catch (Exception ex)
        {
            _isUpdating = false;
            _playBtn.Enabled = true;
            _srvBtn.Enabled = true;
            _updateBtn.Enabled = true;
            MessageBox.Show(ex.Message, "CS16_rushVORTEX", MessageBoxButtons.OK, MessageBoxIcon.Error);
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
        try { File.WriteAllText(Path.Combine(_baseDir, "cstrike", "launcher_lang.txt"), _isTurkish ? "tr" : "en"); } catch { }
        ApplyLauncherLanguage();
    }

    private void ApplyLauncherLanguage()
    {
        if (_isTurkish)
        {
            _langBtn.Text = "DİL: TR";
            _tabBtns[0].Text = "OYNA";
            _tabBtns[1].Text = "LAN ODASI";
            _tabBtns[2].Text = "AYARLAR";
            _tabBtns[3].Text = "DEMOLAR";

            _playBtn.Text = "CS 1.6 OYNA";
            _srvBtn.Text = "LAN ODASI KUR";
            _quickModesLbl.Text = "HIZLI OYUN MODLARI (TEK TIK)";
            _mapLbl.Text = "Harita:";
            _modeAwpBtn.Text = "AWP ARENA";
            _modeBhopBtn.Text = "BIÇAK + BHOP";
            _modeGunGameBtn.Text = "SİLAH YARIŞI (20)";
            _modeClutchBtn.Text = "1v5 CLUTCH";
            _modeChaosBtn.Text = "KAOS PARTİSİ";
            _modeHideSeekBtn.Text = "SAKLAMBAÇ";
            _hintLbl.Text = "Oyun İçi Komut Menüsü: [H] veya [INS]   |   Raund Bilgisi: [ALT] Basılı Tut";

            _lanTitleLbl.Text = "AYNI WI-FI OTOMATİK LAN ODA BULUCU (IP GEREKMEZ)";
            _lanJoinBtn.Text = "LAN ODASINA KATIL";
            _lanScanBtn.Text = "WI-FI TARA";
            _lanMyIpTitle.Text = "KENDİ WI-FI LAN ODANI KUR";
            _lanMyIpVal.Text = "Yerel IP Adresin: " + GetLocalLanIp() + ":27015";
            _lanHostBtn.Text = "LAN SUNUCUSU BAŞLAT (SEÇİLİ HARİTA)";
            _copyIpBtn.Text = "IP KOPYALA";

            _resLbl.Text = "Çözünürlük";
            _modeLbl.Text = "Ekran Modu";
            _lowPcChk.Text = "Eski PC Ultra FPS Modu (Maksimum FPS)";
            _perfOverlayChk.Text = "Canlı FPS / ms / Ping Göstergesi";
            _highPrioChk.Text = "Yüksek CPU Önceliği + Raw Mouse (Sıfır Gecikme)";
            _profileLbl.Text = "AYAR PROFİLİ & CONFİG YEDEKLEME";
            _applyProfBtn.Text = "UYGULA";
            _exportCfgBtn.Text = "YEDEKLE";
            _importCfgBtn.Text = "YÜKLE";

            _demoLbl.Text = "KAYITLI MAÇ DEMOLARI (0 FPS KAYBI)";
            _demoHintLbl.Text = "Maç içi kayıt için: [H / INS] -> HUD & ARAÇLAR -> Demo Kaydını Başlat.";
            _watchBtn.Text = "DEMOYU İZLE";
            _refDemoBtn.Text = "YENİLE";

            if (!_updateReady && !_isUpdating) _updateBtn.Text = "GÜNCELLEME";
        }
        else
        {
            _langBtn.Text = "LANG: EN";
            _tabBtns[0].Text = "PLAY";
            _tabBtns[1].Text = "LAN HUB";
            _tabBtns[2].Text = "SETTINGS";
            _tabBtns[3].Text = "REPLAYS";

            _playBtn.Text = "PLAY CS 1.6";
            _srvBtn.Text = "HOST LAN SERVER";
            _quickModesLbl.Text = "QUICK GAME MODES (1-CLICK LAUNCH)";
            _mapLbl.Text = "Map:";
            _modeAwpBtn.Text = "AWP ARENA";
            _modeBhopBtn.Text = "KNIFE + BHOP";
            _modeGunGameBtn.Text = "GUN GAME (20 KILL)";
            _modeClutchBtn.Text = "1v5 CLUTCH";
            _modeChaosBtn.Text = "CHAOS PARTY";
            _modeHideSeekBtn.Text = "HIDE & SEEK";
            _hintLbl.Text = "In-Game Quick Command Menu: [H] or [INS]   |   Live Round Info: Hold [ALT]";

            _lanTitleLbl.Text = "SAME-WI-FI AUTO LAN ROOM FINDER (ZERO IP NEEDED)";
            _lanJoinBtn.Text = "JOIN LAN ROOM";
            _lanScanBtn.Text = "SCAN WI-FI";
            _lanMyIpTitle.Text = "HOST A LAN ROOM ON YOUR WI-FI";
            _lanMyIpVal.Text = "Your Local IP: " + GetLocalLanIp() + ":27015";
            _lanHostBtn.Text = "START LAN SERVER (SELECTED MAP)";
            _copyIpBtn.Text = "COPY IP";

            _resLbl.Text = "Resolution";
            _modeLbl.Text = "Display Mode";
            _lowPcChk.Text = "Low-PC Ultra FPS Mode (Max FPS for older GPUs)";
            _perfOverlayChk.Text = "Live Perf Overlay (FPS / Frame Time ms / Ping)";
            _highPrioChk.Text = "High CPU Priority + Raw Mouse Input (Zero Lag)";
            _profileLbl.Text = "CONFIG PROFILES & BACKUP (EXPORT / IMPORT)";
            _applyProfBtn.Text = "APPLY";
            _exportCfgBtn.Text = "EXPORT";
            _importCfgBtn.Text = "IMPORT";

            _demoLbl.Text = "RECORDED MATCH DEMOS (0 FPS LAG REPLAYS)";
            _demoHintLbl.Text = "Record any match in-game via [H / INS] -> HUD & TOOLS -> Start Demo Recording.";
            _watchBtn.Text = "WATCH DEMO";
            _refDemoBtn.Text = "REFRESH";

            if (!_updateReady && !_isUpdating) _updateBtn.Text = "CHECK UPDATE";
        }
        UpdateLanStatusLabel();
    }

    private void PopulateMaps()
    {
        _mapCombo.Items.Clear();
        string[] featured = { "de_dust2", "de_inferno", "de_nuke", "de_train", "de_aztec", "cs_italy" };
        string mapsDir = Path.Combine(_baseDir, "cstrike", "maps");
        foreach (string m in featured)
            if (File.Exists(Path.Combine(mapsDir, m + ".bsp"))) _mapCombo.Items.Add(m);
        if (Directory.Exists(mapsDir))
        {
            foreach (var f in new DirectoryInfo(mapsDir).GetFiles("*.bsp"))
            {
                string name = Path.GetFileNameWithoutExtension(f.Name);
                if (!_mapCombo.Items.Contains(name)) _mapCombo.Items.Add(name);
            }
        }
        if (_mapCombo.Items.Count == 0) _mapCombo.Items.Add("de_dust2");
        _mapCombo.SelectedIndex = 0;
    }

    private void ApplySelectedProfile()
    {
        int idx = _profileCombo.SelectedIndex;
        string autoexecPath = Path.Combine(_baseDir, "cstrike", "autoexec.cfg");
        string body;
        if (idx == 0)
        {
            _lowPcChk.Checked = false; _perfOverlayChk.Checked = true; _highPrioChk.Checked = true;
            body = "// Profile: Pro Esports (Zero Input Lag)\r\ngl_vsync 0\r\ngl_finish 0\r\ngl_check_errors 0\r\ngl_vbo 1\r\ngl_anisotropy 4\r\nr_lighting_extended 1\r\nr_decals 128\r\nfps_max 300\r\nm_rawinput 1\r\nm_filter 0\r\nm_customaccel 0\r\nex_interp 0.01\r\ncl_updaterate 102\r\ncl_cmdrate 105\r\nrate 100000\r\ncl_perf_overlay 1\r\ncl_kd_overlay 1\r\ncl_tracers 1\r\n";
        }
        else if (idx == 1)
        {
            _lowPcChk.Checked = true; _perfOverlayChk.Checked = true; _highPrioChk.Checked = true;
            body = "// Profile: Low-PC Ultra FPS\r\ngl_vsync 0\r\ngl_finish 0\r\ngl_check_errors 0\r\ngl_vbo 1\r\ngl_msaa 0\r\ngl_fog 0\r\ngl_anisotropy 0\r\nr_dynamic 0\r\nr_decals 0\r\nr_lighting_extended 1\r\nr_sprite_lighting 0\r\ncl_tracers 0\r\nroom_off 1\r\nfps_max 300\r\nm_rawinput 1\r\nm_filter 0\r\nm_customaccel 0\r\nex_interp 0.01\r\n";
        }
        else
        {
            _lowPcChk.Checked = false; _perfOverlayChk.Checked = true; _highPrioChk.Checked = true;
            body = "// Profile: Streamer / Crisp Visuals\r\ngl_vsync 0\r\ngl_vbo 1\r\ngl_anisotropy 16\r\nr_lighting_extended 1\r\nr_decals 256\r\nfps_max 300\r\nm_rawinput 1\r\nm_filter 0\r\ncl_perf_overlay 1\r\ncl_kd_overlay 1\r\ncl_tracers 1\r\ncl_pro_sounds 1\r\ncl_mvp_sound 1\r\n";
        }
        try
        {
            File.WriteAllText(autoexecPath, body);
            MessageBox.Show(_isTurkish ? "Profil başarıyla uygulandı!" : "Profile applied successfully!", "CS16_rushVORTEX", MessageBoxButtons.OK, MessageBoxIcon.Information);
        }
        catch (Exception ex) { MessageBox.Show(ex.Message, "CS16_rushVORTEX", MessageBoxButtons.OK, MessageBoxIcon.Error); }
    }

    private void ExportConfigBackup()
    {
        using (var sfd = new SaveFileDialog { Title = _isTurkish ? "Config Yedeğini Kaydet" : "Export Config Backup", Filter = "ZIP Archive (*.zip)|*.zip", FileName = "CS16_rushVORTEX_ConfigBackup.zip" })
        {
            if (sfd.ShowDialog() != DialogResult.OK) return;
            string cstrikeDir = Path.Combine(_baseDir, "cstrike");
            string[] cfgFiles = { "config.cfg", "autoexec.cfg", "opengl.cfg", "xhair_slot1.cfg", "xhair_slot2.cfg", "launcher_lang.txt" };
            string tempDir = Path.Combine(Path.GetTempPath(), "rv_cfg_export_" + Guid.NewGuid().ToString("N"));
            try
            {
                Directory.CreateDirectory(tempDir);
                int count = 0;
                foreach (string cf in cfgFiles)
                {
                    string src = Path.Combine(cstrikeDir, cf);
                    if (File.Exists(src)) { File.Copy(src, Path.Combine(tempDir, cf), true); count++; }
                }
                if (File.Exists(sfd.FileName)) File.Delete(sfd.FileName);
                ZipFile.CreateFromDirectory(tempDir, sfd.FileName);
                MessageBox.Show(_isTurkish ? (count + " ayar dosyası yedeklendi!") : ("Exported " + count + " config files!"), "CS16_rushVORTEX", MessageBoxButtons.OK, MessageBoxIcon.Information);
            }
            catch (Exception ex) { MessageBox.Show(ex.Message, "CS16_rushVORTEX", MessageBoxButtons.OK, MessageBoxIcon.Error); }
            finally { try { if (Directory.Exists(tempDir)) Directory.Delete(tempDir, true); } catch { } }
        }
    }

    private void ImportConfigBackup()
    {
        using (var ofd = new OpenFileDialog { Title = _isTurkish ? "Config Yedeğini Yükle" : "Import Config Backup", Filter = "ZIP Archive (*.zip)|*.zip" })
        {
            if (ofd.ShowDialog() != DialogResult.OK) return;
            string cstrikeDir = Path.Combine(_baseDir, "cstrike");
            try
            {
                using (var archive = ZipFile.OpenRead(ofd.FileName))
                {
                    int restored = 0;
                    foreach (var entry in archive.Entries)
                    {
                        string name = Path.GetFileName(entry.FullName);
                        if (string.IsNullOrEmpty(name)) continue;
                        if (!name.EndsWith(".cfg", StringComparison.OrdinalIgnoreCase) && !name.Equals("launcher_lang.txt", StringComparison.OrdinalIgnoreCase)) continue;
                        entry.ExtractToFile(Path.Combine(cstrikeDir, name), true);
                        restored++;
                    }
                    LoadSavedLanguage();
                    ApplyLauncherLanguage();
                    MessageBox.Show(_isTurkish ? (restored + " ayar dosyası geri yüklendi!") : ("Restored " + restored + " config files!"), "CS16_rushVORTEX", MessageBoxButtons.OK, MessageBoxIcon.Information);
                }
            }
            catch (Exception ex) { MessageBox.Show(ex.Message, "CS16_rushVORTEX", MessageBoxButtons.OK, MessageBoxIcon.Error); }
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
                _demoCombo.Items.Add(Path.GetFileNameWithoutExtension(f.Name) + " (" + (f.Length / (1024.0 * 1024.0)).ToString("0.0") + " MB)");
        }
        if (_demoCombo.Items.Count == 0)
            _demoCombo.Items.Add(_isTurkish ? "Henüz demo kaydı yok" : "No demos recorded yet");
        _demoCombo.SelectedIndex = 0;
    }

    private void WatchSelectedDemo()
    {
        string sel = _demoCombo.SelectedItem as string ?? "";
        if (string.IsNullOrEmpty(sel) || sel.StartsWith("No demos") || sel.StartsWith("Henüz")) return;
        string demoName = sel.Split(' ')[0].Trim();
        LaunchGame("+playdemo " + demoName);
    }

    private void UpdateLanStatusLabel()
    {
        if (!string.IsNullOrEmpty(_foundLanIp))
        {
            _lanStatusLbl.ForeColor = AccentGreen;
            _lanStatusLbl.Text = (_isTurkish ? "AKTİF ODA BULUNDU: " : "ACTIVE ROOM FOUND: ") + _foundLanIp + (string.IsNullOrEmpty(_foundLanInfo) ? "" : "  (" + _foundLanInfo + ")");
            _lanJoinBtn.Enabled = true;
            _lanJoinBtn.BackColor = AccentGreen;
            _lanJoinBtn.ForeColor = BgDark;
        }
        else if (_lanScanning)
        {
            _lanStatusLbl.ForeColor = AccentAmber;
            _lanStatusLbl.Text = _isTurkish ? "Aynı Wi-Fi ağı taranıyor..." : "Scanning Wi-Fi / LAN...";
            _lanJoinBtn.Enabled = false;
            _lanJoinBtn.BackColor = BgDark;
            _lanJoinBtn.ForeColor = AccentGreen;
        }
        else
        {
            _lanStatusLbl.ForeColor = TextMuted;
            _lanStatusLbl.Text = _isTurkish ? "Şu an açık LAN odası bulunamadı. (Arkadaşın oda açınca TARA'ya bas)" : "No open LAN room found yet. (Click SCAN once friend hosts)";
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
                if (ip.AddressFamily == AddressFamily.InterNetwork && !IPAddress.IsLoopback(ip)) return ip.ToString();
        }
        catch { }
        return "127.0.0.1";
    }

    private void ScanLanRoomsAsync()
    {
        if (_lanScanning) return;
        _lanScanning = true; _foundLanIp = ""; _foundLanInfo = "";
        UpdateLanStatusLabel();

        ThreadPool.QueueUserWorkItem(_ =>
        {
            string foundIp = "", foundMap = "";
            try
            {
                using (var udp = new UdpClient { EnableBroadcast = true })
                {
                    udp.Client.ReceiveTimeout = 900;
                    byte[] a2s = { 0xFF,0xFF,0xFF,0xFF,0x54,0x53,0x6F,0x75,0x72,0x63,0x65,0x20,0x45,0x6E,0x67,0x69,0x6E,0x65,0x20,0x51,0x75,0x65,0x72,0x79,0x00 };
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
                                var mm = Regex.Match(Encoding.ASCII.GetString(resp), @"(de|cs|aim|fy|awp)_[a-zA-Z0-9_]+");
                                if (mm.Success) foundMap = mm.Value;
                                break;
                            }
                        }
                        catch (SocketException) { break; }
                    }
                }
            }
            catch { }

            try { BeginInvoke((Action)(() => { _lanScanning = false; _foundLanIp = foundIp; _foundLanInfo = foundMap; UpdateLanStatusLabel(); })); } catch { }
        });
    }

    private void JoinFoundLanRoom()
    {
        if (!string.IsNullOrEmpty(_foundLanIp))
            LaunchGame("+connect " + _foundLanIp + ":27015");
    }

    private void LaunchLanServer()
    {
        string chosenMap = _mapCombo.SelectedItem as string ?? "de_dust2";
        LaunchQuickMode("sv_lan 1\nsv_allowdownload 1\nsv_allowupload 1\nsv_alltalk 1\nmp_freezetime 2\nmp_autoteambalance 0\nmp_limitteams 0\nbot_all_weapons\n", chosenMap);
    }

    private void LaunchQuickMode(string cfgContent, string overrideMap = "")
    {
        try { File.WriteAllText(Path.Combine(_baseDir, "cstrike", "rv_mode.cfg"), cfgContent); } catch { }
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
                File.WriteAllText(Path.Combine(_baseDir, "cstrike", "rv_mode.cfg"),
                    "mp_round_infinite 0\nmp_forcerespawn 0\nmp_autoteambalance 1\nmp_limitteams 2\nmp_ct_default_weapons_primary \"\"\nmp_t_default_weapons_primary \"\"\nmp_ct_default_weapons_secondary \"usp\"\nmp_t_default_weapons_secondary \"glock18\"\nmp_buytime 0.5\nbot_join_team any\nbot_stop 0\nbot_all_weapons\n");
            }
            catch { }
        }

        string args = "-game cstrike -console -noforcemparms -noforcemaccel -noforcemspd +exec autoexec.cfg +sys_timescale 1";
        if (string.IsNullOrEmpty(extraArgs)) args += " +cl_chaos_mode 0";
        args += (_modeCombo.SelectedIndex == 0) ? " -fullscreen" : " -windowed";

        string resSel = _resCombo.SelectedItem as string ?? "";
        var rm = Regex.Match(resSel, @"(\d+)x(\d+)");
        if (rm.Success) args += " -width " + rm.Groups[1].Value + " -height " + rm.Groups[2].Value;

        args += _perfOverlayChk.Checked ? " +cl_perf_overlay 1" : " +cl_perf_overlay 0";
        args += _isTurkish ? " +cl_lang 1" : " +cl_lang 0";
        if (_lowPcChk.Checked)
            args += " +gl_vsync 0 +gl_check_errors 0 +gl_vbo 1 +gl_msaa 0 +gl_fog 0 +gl_anisotropy 0 +r_dynamic 0 +r_decals 0 +cl_tracers 0 +room_off 1 +fps_max 300";
        if (!string.IsNullOrEmpty(extraArgs)) args += " " + extraArgs;

        try
        {
            var proc = Process.Start(new ProcessStartInfo { FileName = enginePath, Arguments = args, WorkingDirectory = _baseDir, UseShellExecute = false });
            if (proc != null && _highPrioChk.Checked) { try { proc.PriorityClass = ProcessPriorityClass.High; } catch { } }
            Close();
        }
        catch (Exception ex) { MessageBox.Show("Failed to launch game:\n" + ex.Message, "CS16_rushVORTEX", MessageBoxButtons.OK, MessageBoxIcon.Error); }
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
                var p = Process.Start(new ProcessStartInfo { FileName = enginePath, Arguments = "-game cstrike -console -noforcemparms -noforcemaccel -noforcemspd +exec autoexec.cfg", WorkingDirectory = baseDir, UseShellExecute = false });
                if (p != null) { try { p.PriorityClass = ProcessPriorityClass.High; } catch { } }
            }
            return;
        }
        Application.EnableVisualStyles();
        Application.SetCompatibleTextRenderingDefault(false);
        Application.Run(new LauncherForm(baseDir));
    }
}
