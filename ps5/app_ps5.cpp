// reEye: the PS5 app shell for ReXGlue: the entry point, the UI loop, and the one full-screen window, shown on
// VideoOut through the Vulkan presenter's VK_KHR_display surface (patches/rexglue-ps5.patch). Takes the place of
// ReXGlue's GTK entry point and window (windowed_app_main_posix.cpp, window_gtk.cpp).
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <memory>
#include <mutex>
#include <string>
#include <string_view>
#include <vector>

#include <fcntl.h>
#include <pthread.h>
#include <sys/stat.h>
#include <unistd.h>
#include <unwind.h>

#include <ps5platform/heap.h>

#include <rex/chrono/clock.h>
#include <rex/cvar.h>
#include <rex/logging.h>
#include <rex/ui/surface_ps5.h>
#include <rex/ui/window.h>
#include <rex/ui/windowed_app.h>
#include <rex/ui/windowed_app_context.h>

namespace {
// /data/reeye: the game's files (game/), saves and settings (user/), and the log
constexpr const char* kDataDir = "/data/reeye";
constexpr const char* kGameDir = "/data/reeye/game";
constexpr const char* kUserDir = "/data/reeye/user";
constexpr const char* kLogFile = "/data/reeye/log.txt";
}  // namespace

// The picture sent to VideoOut: 16:9 at this height (VideoOut's modes are 2160, 1440 and 1080; the presenter takes
// the closest, and the PS5 scales it to the TV). The game draws at 1280x720 times resolution_scale (3 by default, set
// in main), so 2160 with scale 3 is a full 3840x2160 picture.
REXCVAR_DEFINE_INT32(ps5_output_height, 2160, "UI/Window",
                     "PS5: height of the picture sent to the TV (2160, 1440 or 1080; 16:9)")
    .range(720, 2160)
    .lifecycle(rex::cvar::Lifecycle::kRequiresRestart);

namespace {
uint32_t OutputHeight() {
  const int32_t h = REXCVAR_GET(ps5_output_height);
  return h >= 720 && h <= 2160 ? uint32_t(h) : 2160u;
}
uint32_t OutputWidth() { return OutputHeight() * 16u / 9u; }
}  // namespace

// ps5/heapcheck_ps5.c: the heap checks (build-ps5.sh HEAPCHECK=1), or calls that do nothing
extern "C" uint64_t reeye_heapcheck_start(void);
extern "C" void reeye_heapcheck_scan(void);
extern "C" int reeye_heapcheck_stats(uint64_t* allocations, uint64_t* scans, uint64_t* checked, uint64_t* live,
                                     uint64_t* kept_bytes);
// this build's ID (build-ps5.sh writes it: commit and time), in the log and crash.txt
extern "C" const char reeye_build_id[];
extern "C" const char reeye_version[];
extern "C" int sceSystemServiceHideSplashScreen(void);
extern "C" int sceKernelSendNotificationRequest(int device, void* request, size_t size, int blocking);
// a PS5 notification (src/ge_release.cpp too, when game files are missing)
extern "C" void reeye_notify(const char* text) {
  struct {
    char reserved[45];
    char message[3075];
  } note{};
  std::snprintf(note.message, sizeof note.message, "%s", text);
  sceKernelSendNotificationRequest(0, &note, sizeof note, 0);
}
// faults the runtime's exception handler took (MMIO, the GPU's write watches): patches/rexglue-ps5.patch
extern "C" uint64_t reeye_exception_count(void);

namespace {
// how long the heap checks take to record one call stack, in ns (0: the checks are not built in)
uint64_t g_heapcheck_stack_ns = 0;
}  // namespace

namespace rex::ui {

class PS5Window;

class PS5WindowedAppContext final : public WindowedAppContext {
 public:
  void RunMainLoop();
  void SetWindow(PS5Window* window) { window_ = window; }
  PS5Window* window() const { return window_; }
  void Wake() { NotifyUILoopOfPendingFunctions(); }

 protected:
  void NotifyUILoopOfPendingFunctions() override {
    {
      std::lock_guard<std::mutex> lock(mutex_);
      wake_ = true;
    }
    cv_.notify_one();
  }
  void PlatformQuitFromUIThread() override {
    {
      std::lock_guard<std::mutex> lock(mutex_);
      quit_ = true;
    }
    cv_.notify_one();
  }

 private:
  std::mutex mutex_;
  std::condition_variable cv_;
  bool wake_ = false;
  bool quit_ = false;
  PS5Window* window_ = nullptr;
};

class PS5Window final : public Window {
 public:
  PS5Window(WindowedAppContext& app_context, const std::string_view title, uint32_t desired_logical_width,
            uint32_t desired_logical_height)
      : Window(app_context, title, desired_logical_width, desired_logical_height) {}

  ~PS5Window() override {
    EnterDestructor();
    auto& context = static_cast<PS5WindowedAppContext&>(app_context());
    if (context.window() == this) context.SetWindow(nullptr);
  }

  // With a pic1.dds the console shows it over the app until the app asks it not to: once there is a picture under it
  void HideSplash() {
    if (splash_tries_ == 0) return;
    const int result = sceSystemServiceHideSplashScreen();
    splash_tries_ = result == 0 ? 0 : splash_tries_ - 1;
    if (splash_tries_ == 0) REXLOG_INFO("reEye: start-up picture hidden ({:#x})", uint32_t(result));
  }

  // From the UI loop: paint when the presenter has asked for it
  void PaintIfRequested() {
    if (paint_requested_.exchange(false)) {
      OnPaint(true);
      paints_++;
      HideSplash();
    }
  }
  uint32_t TakePaints() { return paints_.exchange(0); }

 protected:
  bool OpenImpl() override {
    auto& context = static_cast<PS5WindowedAppContext&>(app_context());
    context.SetWindow(this);
    // the PS5 has one screen: the window is always full screen, focused, and as large as the output
    OnDesiredFullscreenUpdate(true);
    WindowDestructionReceiver destruction_receiver(this);
    OnActualSizeUpdate(OutputWidth(), OutputHeight(), destruction_receiver);
    if (destruction_receiver.IsWindowDestroyedOrClosed()) return true;
    OnFocusUpdate(true, destruction_receiver);
    return true;
  }

  void RequestCloseImpl() override {
    WindowDestructionReceiver destruction_receiver(this);
    OnBeforeClose(destruction_receiver);
    if (destruction_receiver.IsWindowDestroyed()) return;
    OnAfterClose();
  }

  std::unique_ptr<Surface> CreateSurfaceImpl(Surface::TypeFlags allowed_types) override {
    if (!(allowed_types & Surface::kTypeFlag_Ps5Display)) {
      REXLOG_ERROR("PS5Window: the graphics provider can't present to VideoOut");
      return nullptr;
    }
    return std::make_unique<Ps5DisplaySurface>(GetActualPhysicalWidth(), GetActualPhysicalHeight());
  }

  void RequestPaintImpl() override {
    paint_requested_ = true;
    static_cast<PS5WindowedAppContext&>(app_context()).Wake();
  }

 private:
  std::atomic<bool> paint_requested_{false};
  std::atomic<uint32_t> paints_{0};
  int splash_tries_ = 60;
};

void PS5WindowedAppContext::RunMainLoop() {
  // every 10 s the log says how many pictures went to the screen, for telling a stall from a black picture
  auto next_report = std::chrono::steady_clock::now() + std::chrono::seconds(10);
  // the guest clock (mftb) against real time, in the 10 s report: 50 MHz on a 360
  auto clock_real_start = std::chrono::steady_clock::now();
  uint64_t clock_guest_start = rex::chrono::Clock::QueryGuestTickCount();
  uint64_t faults_start = reeye_exception_count();
  REXLOG_INFO("reEye: version {}, build {}", reeye_version, reeye_build_id);
  // main started the heap checks before the log file was open
  if (g_heapcheck_stack_ns) {
    REXLOG_INFO("reEye: heap check on (a call stack takes {} us to record); damage goes to /data/reeye/heapcheck.txt",
                g_heapcheck_stack_ns / 1000.0);
  }
  while (!HasQuitFromUIThread()) {
    if (std::chrono::steady_clock::now() >= next_report) {
      next_report += std::chrono::seconds(10);
      REXLOG_INFO("reEye: {} paints in the last 10 s", window_ ? window_->TakePaints() : 0u);
      {
        const auto real_now = std::chrono::steady_clock::now();
        const uint64_t guest_now = rex::chrono::Clock::QueryGuestTickCount();
        const double seconds = std::chrono::duration<double>(real_now - clock_real_start).count();
        REXLOG_INFO("reEye: guest clock {:.2f} MHz (a 360's is 50)",
                    seconds > 0 ? double(guest_now - clock_guest_start) / seconds / 1e6 : 0.0);
        clock_real_start = real_now;
        clock_guest_start = guest_now;
        const uint64_t faults_now = reeye_exception_count();
        REXLOG_INFO("reEye: {} memory faults handled in the last 10 s", faults_now - faults_start);
        faults_start = faults_now;
      }
      uint64_t allocations, scans, checked, live, kept;
      if (reeye_heapcheck_stats(&allocations, &scans, &checked, &live, &kept)) {
        REXLOG_INFO("reEye: heap check: {} allocations, {} live; {} scans, the last of {} blocks; {} MB kept back",
                    allocations, live, scans, checked, kept >> 20);
      }
    }
    {
      // wake for queued functions and paint requests; at the latest every frame, so a missed wake costs at most one
      std::unique_lock<std::mutex> lock(mutex_);
      cv_.wait_for(lock, std::chrono::milliseconds(16), [this] { return wake_ || quit_; });
      wake_ = false;
    }
    ExecutePendingFunctionsFromUIThread();
    if (HasQuitFromUIThread()) break;
    if (window_) window_->PaintIfRequested();
  }
  // in case the loop ended some other way, so pending functions are not added pointlessly
  QuitFromUIThread();
}

std::unique_ptr<Window> Window::Create(WindowedAppContext& app_context, const std::string_view title,
                                       uint32_t desired_logical_width, uint32_t desired_logical_height) {
  return std::make_unique<PS5Window>(app_context, title, desired_logical_width ? desired_logical_width : OutputWidth(),
                                     desired_logical_height ? desired_logical_height : OutputHeight());
}

}  // namespace rex::ui

// reEye: abort() from anywhere in the program (the heap finding a damaged block, std::terminate, an assert) writes
// /data/reeye/crash.txt first: the call stack as offsets in the linked program (look them up with llvm-symbolizer
// against build-ps5/link/llvm-pie.elf), the thread, and the heap's state. The heap may be damaged here, so nothing
// below allocates. The link wraps abort (build-ps5.sh).
extern "C" [[noreturn]] void __real_abort(void);
extern "C" int main(int argc, char** argv);

namespace {
struct Frames {
  uintptr_t pc[48];
  int count;
};
_Unwind_Reason_Code CollectFrame(struct _Unwind_Context* context, void* arg) {
  auto* f = static_cast<Frames*>(arg);
  if (f->count >= 48) return _URC_END_OF_STACK;
  f->pc[f->count++] = uintptr_t(_Unwind_GetIP(context));
  return _URC_NO_REASON;
}
}  // namespace

extern "C" [[noreturn]] void __wrap_abort(void) {
  static std::atomic<bool> once{false};
  if (!once.exchange(true)) {
    int fd = open("/data/reeye/crash.txt", O_WRONLY | O_CREAT | O_TRUNC, 0666);
    if (fd >= 0) {
      char line[160];
      // the program's load address, from where main is now and where the link put it (the symbol list's address)
      int n = snprintf(line, sizeof line, "abort() called\nversion %s\nbuild %s\nmain at %p\nthread %p\n", reeye_version, reeye_build_id,
                       reinterpret_cast<void*>(&main), reinterpret_cast<void*>(pthread_self()));
      write(fd, line, size_t(n));
      Frames frames{};
      _Unwind_Backtrace(CollectFrame, &frames);
      for (int i = 0; i < frames.count; ++i) {
        n = snprintf(line, sizeof line, "  #%d 0x%llx\n", i, static_cast<unsigned long long>(frames.pc[i]));
        write(fd, line, size_t(n));
      }
      struct ps5_heap_stats heap{};
      ps5_heap_stats(&heap);
      n = snprintf(line, sizeof line, "heap: %zu MB mapped, peak %zu MB, %u segments, %u arenas, %llu libc fallbacks\n",
                   heap.mapped_bytes >> 20, heap.peak_bytes >> 20, heap.segments, heap.arenas,
                   static_cast<unsigned long long>(heap.libc_fallbacks));
      write(fd, line, size_t(n));
      close(fd);
    }
    // with the heap checks built in: one more scan, written to /data/reeye/heapcheck.txt when it finds damage
    reeye_heapcheck_scan();
  }
  __real_abort();
}

extern "C" int main(int argc, char** argv) {
  mkdir(kDataDir, 0777);
  mkdir(kUserDir, 0777);
  // the app's own folders, before any setting the player put in ge.toml (it may still change them)
  setenv("HOME", kDataDir, 1);
  std::vector<std::string> args_storage = {argc > 0 && argv[0] ? argv[0] : "reeye",
                                           std::string("--game_data_root=") + kGameDir,
                                           std::string("--user_data_root=") + kUserDir,
                                           std::string("--log_file=") + kLogFile,
                                           // written out every second, so a stall or crash leaves the last lines
                                           std::string("--log_flush_interval=1"),
                                           // shaders compile on the GPU thread when first needed (a hitch, then the
                                           // pipeline cache has them): in the background, frames that need one are
                                           // dropped, and on the PS5 they stayed dropped (a frozen picture).
                                           // ge.toml can still turn it back on.
                                           std::string("--async_shader_compilation=false"),
                                           // the game's 1280x720 drawn 3 times as wide and tall: 3840x2160, the
                                           // 4K picture. ge.toml can lower it (resolution_scale = 2 is 2560x1440).
                                           std::string("--resolution_scale=3")};
  for (int i = 1; i < argc; ++i) args_storage.emplace_back(argv[i]);
  std::vector<char*> args;
  for (auto& a : args_storage) args.push_back(a.data());
  args.push_back(nullptr);

  auto remaining = rex::cvar::Init(int(args.size() - 1), args.data());
  rex::cvar::ApplyEnvironment();
  rex::InitLoggingEarly();
  REXLOG_INFO("reEye {}: starting (game files in {}, saves and settings in {})", reeye_version, kGameDir, kUserDir);
  {
    uint64_t allocations, scans, checked, live, kept;
    if (reeye_heapcheck_stats(&allocations, &scans, &checked, &live, &kept)) {
      unlink("/data/reeye/heapcheck.txt");  // a report from an earlier run would mislead
      g_heapcheck_stack_ns = reeye_heapcheck_start();
      if (!g_heapcheck_stack_ns) g_heapcheck_stack_ns = 1;
    }
  }

  int result;
  {
    rex::ui::PS5WindowedAppContext app_context;
    std::unique_ptr<rex::ui::WindowedApp> app = rex::ui::GetWindowedAppCreator()(app_context);

    const auto& option_names = app->GetPositionalOptions();
    std::map<std::string, std::string> parsed;
    size_t count = std::min(remaining.size(), option_names.size());
    for (size_t i = 0; i < count; ++i) parsed[option_names[i]] = remaining[i];
    app->SetParsedArguments(std::move(parsed));

    if (app->OnInitialize()) {
      app_context.RunMainLoop();
      result = EXIT_SUCCESS;
    } else {
      REXLOG_ERROR("reEye: the app failed to start (see the lines above)");
      reeye_notify("reEye couldn't start. /data/reeye/log.txt says why.");
      result = EXIT_FAILURE;
    }
    app->InvokeOnDestroy();
  }
  rex::ShutdownLogging();
  return result;
}
