// Optional Windows QA clip, invoked only from our temporary smoke test.
// PrintWindow obtains the app's client bitmap, never the monitor or other apps.
using System;
using System.IO;
using System.IO.Compression;
using System.Diagnostics;
using System.Threading;
using System.Runtime.InteropServices;

public static class NativeReel {
    [StructLayout(LayoutKind.Sequential)]
    struct Rect { public int x,y,r,b; }
    [DllImport("user32.dll")] static extern bool GetWindowRect(IntPtr window,out Rect rect);
    [DllImport("user32.dll")] static extern uint GetWindowThreadProcessId(IntPtr window,out uint pid);
    [DllImport("user32.dll")] static extern bool PrintWindow(IntPtr window,IntPtr dc,uint flags);
    [DllImport("user32.dll")] static extern bool PostMessageW(IntPtr window,uint msg,IntPtr wp,IntPtr lp);
    [DllImport("gdi32.dll")] static extern IntPtr CreateCompatibleDC(IntPtr source);
    [DllImport("gdi32.dll")] static extern IntPtr CreateDIBSection(IntPtr dc,[In] int[] info,uint mode,out IntPtr bits,IntPtr file,uint offset);
    [DllImport("gdi32.dll")] static extern IntPtr SelectObject(IntPtr dc,IntPtr bitmap);
    [DllImport("gdi32.dll")] static extern bool DeleteObject(IntPtr value);
    [DllImport("gdi32.dll")] static extern bool DeleteDC(IntPtr dc);
    [DllImport("gdi32.dll")] static extern bool GdiFlush();

    static void Verify(IntPtr window,int pid) {
        uint owner;
        if(GetWindowThreadProcessId(window,out owner)==0 || owner!=pid)
            throw new InvalidOperationException("Unexpected window owner");
    }

    public static int Record(int pid,IntPtr pet,IntPtr panel,IntPtr play,string path) {
        Verify(pet,pid);Verify(panel,pid);Verify(play,pid);
        byte[] prior=null,frame=null;
        int count=0,next=0;
        using(var file=File.Create(path))
        using(var gz=new GZipStream(file,CompressionLevel.Fastest))
        using(var output=new BinaryWriter(gz)) {
            var clock=Stopwatch.StartNew();
            if(!PostMessageW(panel,0x111,(IntPtr)218,play))throw new IOException("Cannot start the demo");
            while(clock.ElapsedMilliseconds<24100) {
                int wait=next-(int)clock.ElapsedMilliseconds;
                if(wait>0)Thread.Sleep(wait);
                next=Math.Max(next+50,(int)clock.ElapsedMilliseconds+1);
                Verify(pet,pid);
                Rect rect,after;
                if(!GetWindowRect(pet,out rect))throw new IOException("Pet disappeared");
                int w=rect.r-rect.x,h=rect.b-rect.y;
                if(w<=0||h<=0||w>2048||h>2048)throw new IOException("Invalid size");
                int[] info={40,w,-h,0x200001,0,0,0,0,0,0};
                IntPtr dc=CreateCompatibleDC(IntPtr.Zero),bits;
                if(dc==IntPtr.Zero)throw new IOException("No DC");
                IntPtr bitmap=CreateDIBSection(dc,info,0,out bits,IntPtr.Zero,0);
                IntPtr old=IntPtr.Zero;
                try {
                    if(bitmap==IntPtr.Zero||bits==IntPtr.Zero)throw new IOException("No DIB");
                    old=SelectObject(dc,bitmap);
                    if(old==IntPtr.Zero||old==(IntPtr)(-1))throw new IOException("No bitmap selected");
                    if(!PrintWindow(pet,dc,1))continue;
                    GdiFlush();
                    int t=(int)clock.ElapsedMilliseconds;
                    if(!GetWindowRect(pet,out after)||after.r-after.x!=w||after.b-after.y!=h)continue;
                    if(frame==null||frame.Length!=w*h*4){
                        frame=new byte[w*h*4];prior=new byte[frame.Length];
                    }
                    Marshal.Copy(bits,frame,0,frame.Length);
                    int visible=0;
                    for(int i=3;i<frame.Length;i+=4)if(frame[i]>32)visible++;
                    if(visible<100)continue;
                    // Little endian ms, x, y, width, height then premultiplied
                    // BGRA, XOR previous frame (reset when byte count changes).
                    output.Write(t);output.Write(after.x);output.Write(after.y);output.Write(w);output.Write(h);
                    for(int i=0;i<frame.Length;i++){byte b=frame[i];frame[i]^=prior[i];prior[i]=b;}
                    output.Write(frame);count++;
                } finally {
                    if(old!=IntPtr.Zero)SelectObject(dc,old);
                    if(bitmap!=IntPtr.Zero)DeleteObject(bitmap);
                    DeleteDC(dc);
                }
            }
        }
        return count;
    }
}
