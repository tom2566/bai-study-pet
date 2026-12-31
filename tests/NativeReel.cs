// Lossless test clip packer. Only reads the scratch data from NativeReel.cpp.
using System;
using System.IO;
using System.IO.Compression;
public static class NativeReel {
    public static int Pack(string source,string path) {
        byte[] prior=null;
        int count=0,last=0;
        using(var input=new BinaryReader(File.OpenRead(source)))
        using(var file=File.Create(path))
        using(var gz=new GZipStream(file,CompressionLevel.Fastest))
        using(var output=new BinaryWriter(gz)) {
            while(input.BaseStream.Position < input.BaseStream.Length){
                int t=input.ReadInt32(),x=input.ReadInt32(),y=input.ReadInt32();
                int w=input.ReadInt32(),h=input.ReadInt32(),alpha=input.ReadInt32();
                if(w<=0||h<=0||w>2048||h>2048||alpha<0||alpha>255||t<last)
                    throw new IOException("Invalid native frame");
                int n=w*h*4;
                byte[] pixels=input.ReadBytes(n);
                if(pixels.Length!=n)throw new EndOfStreamException();
                if(prior==null||prior.Length!=n)prior=new byte[n];
                for(int i=0;i<n;i++){byte b=pixels[i];pixels[i]^=prior[i];prior[i]=b;}
                output.Write(t);output.Write(x);output.Write(y);
                output.Write(w);output.Write(h);output.Write(alpha);output.Write(pixels);
                count++;last=t;
            }
        }
        if(last<23900)throw new IOException("Native demo ended too early: "+last+" ms");
        return count;
    }
}
