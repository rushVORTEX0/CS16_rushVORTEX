using System;
using System.Diagnostics;
using System.IO;
using System.Reflection;

[assembly: AssemblyTitle("CS16_rushVORTEX_Server")]
[assembly: AssemblyDescription("CS16_rushVORTEX Dedicated LAN Server Launcher")]
[assembly: AssemblyProduct("CS16_rushVORTEX")]
[assembly: AssemblyVersion("1.0.0.0")]

internal static class Program
{
    private static void Main(string[] args)
    {
        string baseDir = AppDomain.CurrentDomain.BaseDirectory;
        string enginePath = Path.Combine(baseDir, "xash3d.exe");

        if (!File.Exists(enginePath))
        {
            Console.WriteLine("ERROR: xash3d.exe not found in: " + baseDir);
            Console.WriteLine("Press any key to exit...");
            Console.ReadKey();
            return;
        }

        string extraArgs = args.Length > 0 ? " " + string.Join(" ", args) : "";
        var startInfo = new ProcessStartInfo
        {
            FileName = enginePath,
            Arguments = "-dedicated -game cstrike -port 27015 +maxplayers 16 +map de_dust2 +sv_lan 1 +hostname \"CS 1.6 rushVORTEX LAN\"" + extraArgs,
            WorkingDirectory = baseDir,
            UseShellExecute = false
        };

        using (var proc = Process.Start(startInfo))
        {
            if (proc != null)
            {
                proc.WaitForExit();
                Console.WriteLine();
                Console.WriteLine("Server exited with code: " + proc.ExitCode);
            }
        }
    }
}
