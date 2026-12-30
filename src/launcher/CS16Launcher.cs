using System;
using System.Diagnostics;
using System.IO;
using System.Reflection;
using System.Windows.Forms;

[assembly: AssemblyTitle("CS16_rushVORTEX")]
[assembly: AssemblyDescription("CS16_rushVORTEX Game Launcher")]
[assembly: AssemblyProduct("CS16_rushVORTEX")]
[assembly: AssemblyVersion("1.0.0.0")]

internal static class Program
{
    [STAThread]
    private static void Main(string[] args)
    {
        string baseDir = AppDomain.CurrentDomain.BaseDirectory;
        string enginePath = Path.Combine(baseDir, "xash3d.exe");

        if (!File.Exists(enginePath))
        {
            MessageBox.Show(
                "xash3d.exe could not be found in:\n" + baseDir + "\n\nPlease extract the full game archive before launching.",
                "CS16_rushVORTEX",
                MessageBoxButtons.OK,
                MessageBoxIcon.Error
            );
            return;
        }

        string extraArgs = args.Length > 0 ? " " + string.Join(" ", args) : "";
        var startInfo = new ProcessStartInfo
        {
            FileName = enginePath,
            Arguments = "-game cstrike -console" + extraArgs,
            WorkingDirectory = baseDir,
            UseShellExecute = false
        };

        try
        {
            Process.Start(startInfo);
        }
        catch (Exception ex)
        {
            MessageBox.Show(
                "Failed to launch CS16_rushVORTEX:\n" + ex.Message,
                "CS16_rushVORTEX",
                MessageBoxButtons.OK,
                MessageBoxIcon.Error
            );
        }
    }
}
