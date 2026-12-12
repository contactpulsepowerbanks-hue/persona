package local.persona;
import android.content.*; import java.io.*; import java.nio.charset.StandardCharsets; import java.nio.file.Files;
final class Store {
 static SharedPreferences prefs(Context c){return c.getSharedPreferences("settings",0);}
 static synchronized String read(Context c,String name){try{return new String(Files.readAllBytes(new File(c.getFilesDir(),name).toPath()),StandardCharsets.UTF_8);}catch(IOException e){return "";}}
 static synchronized void write(Context c,String name,String value)throws IOException {File f=new File(c.getFilesDir(),name), t=new File(c.getFilesDir(),name+".tmp"); try(FileOutputStream s=new FileOutputStream(t)){s.write(value.getBytes(StandardCharsets.UTF_8));s.getFD().sync();} if(!t.renameTo(f))throw new IOException("Cannot save "+name);}
 static String tail(String s,int n){return s.length()>n?s.substring(s.length()-n):s;}
}
