using System;
using System.Drawing;
using System.Runtime.InteropServices;
using System.Windows.Forms;

sealed class SP1Media : NativeWindow, IDisposable
{
    [DllImport("user32.dll", SetLastError=true)]
    static extern bool RegisterHotKey(IntPtr window, int id, uint modifiers, uint key);
    [DllImport("user32.dll")]
    static extern bool UnregisterHotKey(IntPtr window, int id);
    [DllImport("user32.dll")]
    static extern IntPtr GetShellWindow();
    [DllImport("user32.dll")]
    static extern bool PostMessage(IntPtr window, int msg, IntPtr sender, IntPtr value);

    // Ctrl+Alt+Shift+F5..F9: play/pause, previous, next, volume down/up.
    static readonly int[] commands = {14, 12, 11, 9, 10};
    int registered;
    NotifyIcon tray;

    void Start(bool check)
    {
        CreateHandle(new CreateParams { Caption = "SP-1 Media" });
        if (GetShellWindow() == IntPtr.Zero) throw new Exception("Windows desktop not found.");
        for (int i = 0; i < commands.Length; i++) {
            uint flags = 7u | (i < 3 ? 0x4000u : 0u);
            if (!RegisterHotKey(Handle, i + 1, flags, (uint)Keys.F5 + (uint)i))
                throw new Exception("Shortcut unavailable: Ctrl+Alt+Shift+F" + (5+i));
            registered++;
        }
        if (check) return;
        var menu = new ContextMenuStrip();
        menu.Items.Add("Exit SP-1 Media", null, delegate { Application.ExitThread(); });
        tray = new NotifyIcon { Icon = SystemIcons.Application, Text = "SP-1 Media",
                                ContextMenuStrip = menu, Visible = true };
        Application.Run();
    }

    protected override void WndProc(ref Message m)
    {
        if (m.Msg == 0x0312) {
            int i = m.WParam.ToInt32() - 1;
            if (i >= 0 && i < registered)
                PostMessage(GetShellWindow(), 0x0319, Handle, (IntPtr)(commands[i] << 16));
            return;
        }
        base.WndProc(ref m);
    }

    public void Dispose()
    {
        if (tray != null) tray.Dispose();
        while (registered > 0) UnregisterHotKey(Handle, registered--);
        if (Handle != IntPtr.Zero) DestroyHandle();
    }

    [STAThread]
    static int Main(string[] args)
    {
        bool check = Array.IndexOf(args, "--check") >= 0;
        try {
            using (var app = new SP1Media()) app.Start(check);
            return 0;
        } catch (Exception e) {
            if (!check) MessageBox.Show(e.Message, "SP-1 Media");
            return 1;
        }
    }
}
