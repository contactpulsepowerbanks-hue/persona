package local.persona;
import android.content.Context;
import java.io.*;
import java.nio.charset.StandardCharsets;
final class Engine {
 static { System.loadLibrary("persona"); }
 private static native byte[] generateNative(byte[] path, byte[] system, byte[] user) throws IOException;
 static File model(Context c){return new File(c.getFilesDir(),"model.gguf");}
 static String generate(Context c,String system,String user)throws IOException {
  File f=model(c);if(!f.isFile())throw new IOException("Choose a GGUF model first");
  return new String(generateNative(f.getAbsolutePath().getBytes(StandardCharsets.UTF_8),system.getBytes(StandardCharsets.UTF_8),user.getBytes(StandardCharsets.UTF_8)),StandardCharsets.UTF_8);
 }
}
