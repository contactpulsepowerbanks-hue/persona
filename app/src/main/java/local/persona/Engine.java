package local.persona;
import android.content.Context;
import java.io.*;
import java.nio.charset.StandardCharsets;
final class Engine {
 static { System.loadLibrary("persona"); }
 private static native byte[] generateNative(byte[] path, byte[] system, byte[] user) throws IOException;
 static File model(Context c){return new File(c.getFilesDir(),"model.gguf");}
 static void nativeLog(byte[] bytes){ Trace.log(new String(bytes,StandardCharsets.UTF_8)); }
 static void nativeToken(byte[] bytes){ Trace.token(bytes); }
 static synchronized String generate(Context c,String system,String user)throws IOException {
  Trace.init(c); Trace.resetResponse();
  File f=model(c); Trace.log("Model file: "+f.length()+" bytes; free storage: "+f.getUsableSpace()+" bytes");
  android.app.ActivityManager.MemoryInfo info=new android.app.ActivityManager.MemoryInfo(); c.getSystemService(android.app.ActivityManager.class).getMemoryInfo(info); Trace.log("Available RAM: "+(info.availMem/1048576)+" MiB; ABI: "+android.os.Build.SUPPORTED_ABIS[0]);if(!f.isFile())throw new IOException("Choose a GGUF model first");
  return new String(generateNative(f.getAbsolutePath().getBytes(StandardCharsets.UTF_8),system.getBytes(StandardCharsets.UTF_8),user.getBytes(StandardCharsets.UTF_8)),StandardCharsets.UTF_8);
 }
}
