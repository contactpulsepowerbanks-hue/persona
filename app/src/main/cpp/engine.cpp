#include <jni.h>
#include <llama.h>
#include <string>
#include <vector>
#include <memory>
#include <mutex>
#include <stdexcept>
#include <algorithm>
#include <cstring>
static std::mutex lock;
static JavaVM* vm = nullptr;
static jclass engine_class = nullptr;
static jmethodID log_method = nullptr, token_method = nullptr;
static void publish(jmethodID method, const char* data, size_t size) {
 if (!vm || !engine_class || !method || !size) return;
 JNIEnv* env = nullptr; bool attached = false;
 if (vm->GetEnv(reinterpret_cast<void**>(&env), JNI_VERSION_1_6) != JNI_OK) {
  if (vm->AttachCurrentThread(&env, nullptr) != JNI_OK) return;
  attached = true;
 }
 auto a = env->NewByteArray(size);
 if (a) { env->SetByteArrayRegion(a,0,size,reinterpret_cast<const jbyte*>(data)); env->CallStaticVoidMethod(engine_class,method,a); env->DeleteLocalRef(a); }
 if (env->ExceptionCheck()) env->ExceptionClear();
 if (attached) vm->DetachCurrentThread();
}
static void stage(const char* msg) { publish(log_method,msg,strlen(msg)); }

static std::mutex log_lock;
static std::string load_errors;
static void capture_log(enum ggml_log_level level, const char* text, void*) {
 if (!text) return;
 if (level != GGML_LOG_LEVEL_DEBUG) publish(log_method,text,strlen(text));
 if (level != GGML_LOG_LEVEL_ERROR && level != GGML_LOG_LEVEL_WARN) return;
 std::lock_guard<std::mutex> guard(log_lock);
 for (const unsigned char* p = reinterpret_cast<const unsigned char*>(text); *p; ++p) {
  load_errors += (*p < 128 ? char(*p) : '?');
 }
 if (load_errors.size() > 3500) load_errors.erase(0, load_errors.size()-3500);
}
static std::string details() {
 std::lock_guard<std::mutex> guard(log_lock);
 return load_errors.empty() ? "No native error details reported" : load_errors;
}
static std::string bytes(JNIEnv* e,jbyteArray a){std::string s(e->GetArrayLength(a),'\0');e->GetByteArrayRegion(a,0,s.size(),reinterpret_cast<jbyte*>(s.data()));return s;}
extern "C" JNIEXPORT jbyteArray JNICALL Java_local_persona_Engine_generateNative(JNIEnv* e,jclass cls,jbyteArray path,jbyteArray sys,jbyteArray usr){
 std::lock_guard<std::mutex> guard(lock);
 try {
 if (!engine_class) { e->GetJavaVM(&vm); engine_class = reinterpret_cast<jclass>(e->NewGlobalRef(cls)); log_method=e->GetStaticMethodID(cls,"nativeLog","([B)V"); token_method=e->GetStaticMethodID(cls,"nativeToken","([B)V"); }
 stage("Initializing native inference engine (llama.cpp b8233)");
 { std::lock_guard<std::mutex> log_guard(log_lock); load_errors.clear(); }
 llama_log_set(capture_log,nullptr);
 static bool initialized=(llama_backend_init(),true); (void)initialized;
 auto mp=llama_model_default_params();mp.n_gpu_layers=0;mp.use_mmap=true;mp.use_mlock=false;
 stage("Loading GGUF model from private storage");
 std::unique_ptr<llama_model,decltype(&llama_model_free)> model(llama_model_load_from_file(bytes(e,path).c_str(),mp),llama_model_free);
 if(!model)throw std::runtime_error("Cannot load GGUF (llama.cpp b8233): " + details());
 stage("Model loaded; allocating context");
 auto cp=llama_context_default_params();cp.n_ctx=4096;cp.n_batch=256;cp.n_threads=4;cp.n_threads_batch=4;
 std::unique_ptr<llama_context,decltype(&llama_free)> ctx(llama_init_from_model(model.get(),cp),llama_free);
 if(!ctx)throw std::runtime_error("Cannot allocate model context: " + details());
 stage("Context ready; formatting prompt");
 auto s=bytes(e,sys),u=bytes(e,usr); llama_chat_message msgs[]={{"system",s.c_str()},{"user",u.c_str()}};
 const char* tmpl=llama_model_chat_template(model.get(),nullptr);
 if(!tmpl)throw std::runtime_error("Model has no embedded chat template; choose an instruct GGUF");
 std::vector<char> formatted(s.size()+u.size()+4096);
 int n=llama_chat_apply_template(tmpl,msgs,2,true,formatted.data(),formatted.size());
 if(n<0)throw std::runtime_error("Unsupported chat template");
 if(n>int(formatted.size())){formatted.resize(n+1);n=llama_chat_apply_template(tmpl,msgs,2,true,formatted.data(),formatted.size());}
 if(n<0||n>int(formatted.size()))throw std::runtime_error("Cannot format prompt");
 const auto* vocab=llama_model_get_vocab(model.get()); std::vector<llama_token> tokens(n+16);
 int nt=llama_tokenize(vocab,formatted.data(),n,tokens.data(),tokens.size(),true,true);
 if(nt<0){tokens.resize(-nt);nt=llama_tokenize(vocab,formatted.data(),n,tokens.data(),tokens.size(),true,true);}
 if(nt<=0||nt>3300)throw std::runtime_error("Prompt too long for 4096 token context; shorten memory or notes");
 stage("Evaluating prompt tokens");
 for(int i=0;i<nt;i+=256){auto batch=llama_batch_get_one(tokens.data()+i,std::min(256,nt-i));if(llama_decode(ctx.get(),batch)!=0)throw std::runtime_error("Prompt decoding failed");}
 std::unique_ptr<llama_sampler,decltype(&llama_sampler_free)> sampler(llama_sampler_chain_init(llama_sampler_chain_default_params()),llama_sampler_free);
 llama_sampler_chain_add(sampler.get(),llama_sampler_init_top_k(40));llama_sampler_chain_add(sampler.get(),llama_sampler_init_temp(0.3f));llama_sampler_chain_add(sampler.get(),llama_sampler_init_dist(LLAMA_DEFAULT_SEED));
 stage("Generating response");
 std::string out;for(int i=0;i<std::min(780,4096-nt-1);i++){auto tok=llama_sampler_sample(sampler.get(),ctx.get(),-1);if(llama_vocab_is_eog(vocab,tok))break;size_t before=out.size();char buf[256];int k=llama_token_to_piece(vocab,tok,buf,sizeof(buf),0,false);if(k>=0)out.append(buf,k);else {std::vector<char> b(-k);k=llama_token_to_piece(vocab,tok,b.data(),b.size(),0,false);if(k>0)out.append(b.data(),k);}if(out.size()>before)publish(token_method,out.data()+before,out.size()-before);if(llama_decode(ctx.get(),llama_batch_get_one(&tok,1))!=0)throw std::runtime_error("Token decoding failed: "+details());}
 stage("Generation complete");
 auto result=e->NewByteArray(out.size());if(result)e->SetByteArrayRegion(result,0,out.size(),reinterpret_cast<const jbyte*>(out.data()));return result;
 }catch(const std::exception& ex){stage(ex.what());e->ThrowNew(e->FindClass("java/io/IOException"),ex.what());return nullptr;}
}
