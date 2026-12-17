#ifdef __ANDROID__
#include <SDL2/SDL.h>
#include <android/log.h>
#include <android/set_abort_message.h>
#include <jni.h>
#include <pthread.h>
#include <ship/Context.h>

#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <thread>

namespace {
// Stall watchdog. If the game thread stops finishing frames while the app is in the foreground, a game that
// merely looks frozen leaves no trace at all (no crash, no log line). After kStallLimitMs without a frame this
// thread aborts the process on purpose: Android then records a full tombstone with the stack of every thread
// (including where the game thread is waiting), which the next start decodes into last-exit.txt.
constexpr int64_t kStallLimitMs = 20000;
std::atomic<int64_t> sLastFrameMs{ 0 };
std::atomic<bool> sInBackground{ false };
std::atomic<bool> sWatchdogStarted{ false };

int64_t NowMs() {
    return std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch())
        .count();
}

int SDLCALL OnAppEvent(void*, SDL_Event* event) {
    switch (event->type) {
        case SDL_APP_WILLENTERBACKGROUND:
        case SDL_APP_DIDENTERBACKGROUND:
            sInBackground.store(true);
            break;
        case SDL_APP_WILLENTERFOREGROUND:
        case SDL_APP_DIDENTERFOREGROUND:
            sLastFrameMs.store(NowMs());
            sInBackground.store(false);
            break;
        default:
            break;
    }
    return 0;
}

void WatchdogLoop() {
    pthread_setname_np(pthread_self(), "SoH-watchdog");
    for (;;) {
        std::this_thread::sleep_for(std::chrono::seconds(1));
        if (sInBackground.load()) {
            continue;
        }
        const int64_t idle = NowMs() - sLastFrameMs.load();
        if (idle > kStallLimitMs) {
            char message[96];
            std::snprintf(message, sizeof(message), "SoH stall watchdog: no frame for %lld ms",
                          static_cast<long long>(idle));
            __android_log_print(ANDROID_LOG_FATAL, "SoH", "%s", message);
            android_set_abort_message(message);
            std::abort();
        }
    }
}
} // namespace

// Called once per finished game frame. The first call starts the watchdog, so nothing can trip before the game
// is actually running (setup, asset copy and permission prompts all happen earlier).
extern "C" void Android_FrameTick(void) {
    sLastFrameMs.store(NowMs());
    if (!sWatchdogStarted.exchange(true)) {
        SDL_AddEventWatch(OnAppEvent, nullptr);
        std::thread(WatchdogLoop).detach();
    }
}

// Java owns storage selection and permission prompts. Do not start the game
// against a fallback directory if setup has failed.
extern "C" int Android_WaitForSetup(void) {
    // Early checkpoints go to logcat: file logging only starts much later
    // (OTRGlobals::Initialize), so startup crashes leave no log file.
    __android_log_print(ANDROID_LOG_INFO, "SoH", "SDL_main: waiting for Java setup");
    auto* env = static_cast<JNIEnv*>(SDL_AndroidGetJNIEnv());
    auto activity = static_cast<jobject>(SDL_AndroidGetActivity());
    if (!env || !activity) {
        return 0;
    }
    jclass cls = env->GetObjectClass(activity);
    jmethodID wait = env->GetStaticMethodID(cls, "waitForSetupFromNative", "()V");
    jmethodID getPath = env->GetStaticMethodID(cls, "getDataRootPathFromNative", "()Ljava/lang/String;");
    bool ready = false;
    if (wait && getPath && !env->ExceptionCheck()) {
        env->CallStaticVoidMethod(cls, wait);
        if (!env->ExceptionCheck()) {
            auto path = static_cast<jstring>(env->CallStaticObjectMethod(cls, getPath));
            if (path && !env->ExceptionCheck()) {
                const char* utf = env->GetStringUTFChars(path, nullptr);
                if (utf) {
                    ready = utf[0] != '\0';
                    if (ready) {
                        Ship::Context::SetAndroidDataRootPath(utf);
                    }
                    env->ReleaseStringUTFChars(path, utf);
                }
                env->DeleteLocalRef(path);
            }
        }
    }
    if (env->ExceptionCheck()) {
        env->ExceptionClear();
        ready = false;
    }
    env->DeleteLocalRef(cls);
    env->DeleteLocalRef(activity);
    __android_log_print(ANDROID_LOG_INFO, "SoH", "SDL_main: Java setup %s", ready ? "ready" : "failed");
    return ready;
}
#endif
