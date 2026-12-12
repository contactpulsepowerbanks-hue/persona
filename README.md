# Persona 0.2 — native inference prototype
Android Studio source, not a compiled APK. OnePlus Nord / ARM64, Android 8+. Build requires internet once to fetch pinned llama.cpp b5046, Gradle and Android SDK/NDK. Runtime has no INTERNET permission; no Termux or local server. Native JNI CPU inference uses the model's embedded chat template; unsupported architectures/templates, large models or malformed model JSON can fail. The pinned engine will not support all newer GGUF architectures.

## Build
Open this directory in Android Studio, install SDK 35, NDK 27.0.12077973 and CMake 3.22.1 using SDK Manager. Ensure Git is installed. Sync Gradle, then Build > Build APK(s). Transfer app/build/outputs/apk/debug/app-debug.apk to the phone. This source has not been compiled or run on a device.

## On the phone
1. Tap Choose GGUF model. Android's system file picker opens; select a local instruct GGUF. The file is copied into private storage (requires free space approximately equal to model size; replacements temporarily require both copies).
2. Tap Choose apps to observe, select apps, then grant Usage Access in Android settings. Only foreground event counts are observed, not screen text or messages.
3. Allow notifications, write your goals and personality, enable autonomous thinking and save. Tap Think now to test. Notifications are local, capped per day and suppressed 22:00–08:00.
4. Refresh memory and journal to see updates. Android may defer jobs, especially on OnePlus battery optimization. Periodic jobs are at least 15 minutes; native inference may exceed job time limits and is not guaranteed to finish. Model is unloaded after each cycle to save memory. A failed JSON response does not update memory.

## Limitations
No compiled APK or device test is included. No content surveillance, direct chat UI, encryption beyond Android private app storage, or exact scheduling. Model import pauses automation; re-enable after import. Only a single model is stored. Native inference uses a 4096-token context and four CPU threads. Android may terminate long jobs. Native generation is not immediately cancellable; interrupted cycles discard results. Existing memory is capped in prompts. No cloud requests are made by this app.

## Cloud build (no Android Studio)
Create a private GitHub repository named Persona. Upload the extracted project files at the repository root, including the .github/workflows/build.yml file. If your file manager hides .github, create that file directly on GitHub using the separately supplied workflow. Open Actions, select Build Persona APK, and run workflow on main. Once successful, download Persona-APK from Artifacts, extract Persona.apk, and install it. This produces a debug-signed test APK, not a production release; future builds may use a different debug signing key and require uninstalling the old app (which deletes app data). No model or personal memory needs uploading. The cloud workflow has not been executed or verified end-to-end.
