package local.persona;
import android.content.Context;
import java.io.*;
import java.nio.charset.StandardCharsets;
import java.text.SimpleDateFormat;
import java.util.*;
final class Trace {
 private static final StringBuilder logs=new StringBuilder();
 private static final ByteArrayOutputStream response=new ByteArrayOutputStream();
 private static Context app; private static long lastSave;
 static synchronized void init(Context c){if(app==null){app=c.getApplicationContext();logs.append(Store.tail(Store.read(app,"diagnostics.txt"),48000));}}
 static synchronized void log(String s){String line=new SimpleDateFormat("HH:mm:ss",Locale.ROOT).format(new Date())+" | "+s.trim(); logs.append(line).append('\n'); if(logs.length()>48000)logs.delete(0,logs.length()-48000); android.util.Log.i("Persona",line); if(app!=null && (System.currentTimeMillis()-lastSave>1000 || s.contains("failed") || s.contains("Cannot") || s.contains("complete"))){lastSave=System.currentTimeMillis();try{Store.write(app,"diagnostics.txt",logs.toString());}catch(Exception ignored){}}}
 static synchronized void resetResponse(){response.reset();}
 static synchronized void token(byte[] b){response.write(b,0,b.length);}
 static synchronized String text(){return new String(response.toByteArray(),StandardCharsets.UTF_8);}
 static synchronized String logs(){return logs.toString();}
}
