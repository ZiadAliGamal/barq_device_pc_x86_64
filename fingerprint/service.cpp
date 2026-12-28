// Fingerprint readers of computers: Android's service for them (android.hardware.biometrics.fingerprint), on top of libfprint and its
// drivers. README.md says how it is built, what starts it, and which readers it knows.
//
//   service --look    whether this computer has a reader: sets the properties that the system goes by, and ends
//   service           the service itself
//
// What a finger looks like never leaves this program: a reader that compares by itself keeps it, the others' templates are in a folder
// that only root can read, /data/vendor_de/USER/fpdata, which goes away with its user.
#include <aidl/android/hardware/biometrics/common/BnCancellationSignal.h>
#include <aidl/android/hardware/biometrics/fingerprint/BnFingerprint.h>
#include <aidl/android/hardware/biometrics/fingerprint/BnSession.h>
#include <android/log.h>
#include <dirent.h>
#include <dlfcn.h>
#include <fcntl.h>
#include <sys/random.h>
#include <sys/stat.h>
#include <sys/system_properties.h>
#include <time.h>
#include <unistd.h>

#include <algorithm>
#include <charconv>
#include <deque>
#include <filesystem>
#include <fstream>
#include <functional>
#include <map>
#include <memory>
#include <mutex>
#include <optional>
#include <set>
#include <string>
#include <thread>
#include <vector>

#include "drivers.h"
extern "C" {
#include "fprint.h"
}

namespace {

namespace common = aidl::android::hardware::biometrics::common;
namespace fingerprint = aidl::android::hardware::biometrics::fingerprint;
using aidl::android::hardware::keymaster::HardwareAuthToken;
using fingerprint::AcquiredInfo;
using fingerprint::Error;
using fingerprint::ISessionCallback;
using ndk::ScopedAStatus;
using Callback = std::shared_ptr<ISessionCallback>;

constexpr char TAG[] = "barq-fingerprint";
constexpr char SEEN[] = "persist.vendor.barq.fingerprint";
constexpr char NAME[] = "ro.vendor.barq.fingerprint";
constexpr char SKU[] = "ro.boot.product.vendor.sku";
constexpr int SENSOR = 0, FINGERS = 5;
// As Android asks of a reader: a rest of half a minute after five wrong fingers, and after twenty the password.
constexpr int TRIES_BEFORE_REST = 5, TRIES = 20;
constexpr int64_t REST_MS = 30'000;

void note(int priority, const std::string &text) { __android_log_write(priority, TAG, text.c_str()); }

// Goes on while the computer sleeps.
int64_t now_ms() {
    timespec now;
    clock_gettime(CLOCK_BOOTTIME, &now);
    return now.tv_sec * 1000 + now.tv_nsec / 1'000'000;
}

int64_t some_number() {
    int64_t number = 0;
    while (number == 0 && getrandom(&number, sizeof number, 0) < 0) {}
    return number;
}

struct Unref {
    void operator()(void *object) const { g_object_unref(object); }
};
template <typename Type>
using Held = std::unique_ptr<Type, Unref>;
struct Freed {
    void operator()(GError *error) const { g_error_free(error); }
};
using Failure = std::unique_ptr<GError, Freed>;

// ---- the templates on the disk ----

// One file for each finger of a user, named after its number.
class Store {
public:
    explicit Store(int user) : folder_("/data/vendor_de/" + std::to_string(user) + "/fpdata/barq") {}

    std::vector<int> ids() const {
        std::vector<int> found;
        std::error_code none;
        for (const auto &entry : std::filesystem::directory_iterator(folder_, none)) {
            const std::string name = entry.path().filename();
            int id = 0;
            const auto [end, error] = std::from_chars(name.data(), name.data() + name.size(), id);
            if (error == std::errc() && end == name.data() + name.size()) found.push_back(id);
        }
        std::sort(found.begin(), found.end());
        return found;
    }

    Held<FpPrint> read(int id) const {
        gchar *data = nullptr;
        gsize size = 0;
        FpPrint *print = nullptr;
        GError *error = nullptr;
        if (g_file_get_contents(path(id).c_str(), &data, &size, &error)) print = fp_print_deserialize(reinterpret_cast<guchar *>(data), size, &error);
        if (error) note(ANDROID_LOG_WARN, "template " + std::to_string(id) + ": " + error->message);
        g_clear_error(&error);
        g_free(data);
        return Held<FpPrint>(print);
    }

    bool write(int id, FpPrint *print) const {
        guchar *data = nullptr;
        gsize size = 0;
        const bool is_there = fp_print_serialize(print, &data, &size, nullptr) && write(std::to_string(id), std::string_view(reinterpret_cast<char *>(data), size));
        g_free(data);
        return is_there;
    }

    void remove(int id) const { unlink(path(id).c_str()); }

    // Another number means that somebody else may have got in: what an app locked with the fingers from before stays locked.
    int64_t number(bool is_new) const {
        int64_t number = 0;
        if (std::ifstream file(folder_ + "/number"); !is_new && file >> number) return number;
        number = some_number();
        write("number", std::to_string(number));
        return number;
    }

private:
    std::string path(int id) const { return folder_ + "/" + std::to_string(id); }

    // At once, and on the disk before anybody hears that it is.
    bool write(const std::string &name, std::string_view data) const {
        std::error_code none;
        std::filesystem::create_directories(folder_, none);
        chmod(folder_.c_str(), 0700);
        const std::string there = folder_ + "/" + name, beside = there + ".new";
        const int file = open(beside.c_str(), O_WRONLY | O_CREAT | O_TRUNC | O_CLOEXEC, 0600);
        if (file < 0) return false;
        const bool is_whole = ::write(file, data.data(), data.size()) == static_cast<ssize_t>(data.size()) && fsync(file) == 0;
        close(file);
        if (is_whole && rename(beside.c_str(), there.c_str()) == 0) return true;
        unlink(beside.c_str());
        return false;
    }

    std::string folder_;
};

// ---- the reader ----

// Something that takes until a finger comes. The system can end it at any time.
class Operation : public common::BnCancellationSignal {
public:
    explicit Operation(GMainContext *context) : context_(context), cancellable_(g_cancellable_new()) {}
    ~Operation() override { g_object_unref(cancellable_); }

    ScopedAStatus cancel() override {
        // On the thread of the reader, which its drivers expect.
        g_main_context_invoke_full(
            context_, G_PRIORITY_HIGH,
            [](gpointer cancellable) -> gboolean {
                g_cancellable_cancel(static_cast<GCancellable *>(cancellable));
                return G_SOURCE_REMOVE;
            },
            g_object_ref(cancellable_), g_object_unref);
        return ScopedAStatus::ok();
    }

    GCancellable *get() const { return cancellable_; }
    bool is_over() const { return g_cancellable_is_cancelled(cancellable_); }

private:
    GMainContext *context_;
    GCancellable *cancellable_;
};

// Everything that the reader does, one after the other, on a thread of its own.
class Reader {
public:
    // libfprint looks for readers with the default loop, whatever the thread has, so this one runs that.
    Reader() : context_(g_main_context_default()) {
        thread_ = std::thread([this] {
            fp_ = fp_context_new();
            fp_context_enumerate(fp_);
            GMainLoop *loop = g_main_loop_new(context_, FALSE);
            g_main_loop_run(loop);
        });
    }

    GMainContext *context() const { return context_; }

    void later(std::function<void()> job) {
        {
            std::lock_guard lock(mutex_);
            jobs_.push_back(std::move(job));
        }
        GSource *source = g_idle_source_new();
        g_source_set_callback(
            source,
            [](gpointer self) -> gboolean {
                static_cast<Reader *>(self)->work();
                return G_SOURCE_REMOVE;
            },
            this, nullptr);
        g_source_attach(source, context_);
        g_source_unref(source);
    }

    // The same after some time.
    void later(int ms, std::function<void()> job) {
        struct Waiting {
            Reader *self;
            std::function<void()> job;
        };
        GSource *source = g_timeout_source_new(ms);
        g_source_set_callback(
            source,
            [](gpointer data) -> gboolean {
                auto *waiting = static_cast<Waiting *>(data);
                waiting->self->later(std::move(waiting->job));
                return G_SOURCE_REMOVE;
            },
            new Waiting{this, std::move(job)}, [](gpointer data) { delete static_cast<Waiting *>(data); });
        g_source_attach(source, context_);
        g_source_unref(source);
    }

    // The reader, open. After the computer slept it can be another one for the system, which takes a moment to appear.
    FpDevice *open(GCancellable *cancellable) {
        close_later_ = 0;
        if (device_ && fp_device_is_open(device_.get())) return device_.get();
        device_.reset();
        const int64_t end = now_ms() + 4000;
        do {
            if (FpDevice *found = pick()) {
                GError *error = nullptr;
                if (fp_device_open_sync(found, cancellable, &error)) {
                    device_.reset(FP_DEVICE(g_object_ref(found)));
                    return found;
                }
                Failure failure(error);
                note(ANDROID_LOG_WARN, std::string(fp_device_get_name(found)) + " does not open: " + error->message);
                if (g_error_matches(error, G_IO_ERROR, G_IO_ERROR_CANCELLED)) return nullptr;
            }
            pause(400);
        } while (now_ms() < end && !g_cancellable_is_cancelled(cancellable));
        return nullptr;
    }

    // The one that is there, whether open or not.
    FpDevice *pick() {
        GPtrArray *all = fp_context_get_devices(fp_);
        return all && all->len ? FP_DEVICE(g_ptr_array_index(all, 0)) : nullptr;
    }

    void close() {
        if (device_ && fp_device_is_open(device_.get())) fp_device_close_sync(device_.get(), nullptr, nullptr);
        device_.reset();
    }

    // It may sleep when nobody needs it: the next finger often comes soon after the last one.
    void rest() {
        close_later_ = now_ms();
        later(10'000, [this] {
            if (close_later_ && now_ms() - close_later_ >= 9'000) close();
        });
    }

    // Lets the drivers go on meanwhile.
    void pause(int ms) {
        bool is_over = false;
        GSource *source = g_timeout_source_new(ms);
        g_source_set_callback(
            source,
            [](gpointer over) -> gboolean {
                *static_cast<bool *>(over) = true;
                return G_SOURCE_REMOVE;
            },
            &is_over, nullptr);
        g_source_attach(source, context_);
        g_source_unref(source);
        while (!is_over) g_main_context_iteration(context_, TRUE);
    }

private:
    // While one job waits for a finger, its loop comes by here for the next one, which has to wait.
    void work() {
        if (is_busy_) return;
        is_busy_ = true;
        for (;;) {
            std::function<void()> job;
            {
                std::lock_guard lock(mutex_);
                if (jobs_.empty()) break;
                job = std::move(jobs_.front());
                jobs_.pop_front();
            }
            job();
        }
        is_busy_ = false;
    }

    GMainContext *context_;
    FpContext *fp_ = nullptr;
    Held<FpDevice> device_;
    std::mutex mutex_;
    std::deque<std::function<void()>> jobs_;
    bool is_busy_ = false;
    int64_t close_later_ = 0;
    std::thread thread_;
};

// ---- what the system asks ----

// Wrong fingers in a row, for each user.
struct Tries {
    int wrong = 0;
    int64_t rests_until = 0;
};

struct State {
    Reader reader;
    // These belong to the thread of the reader.
    std::map<int, Tries> tries;
    std::set<int64_t> challenges;
};

AcquiredInfo hint_of(const GError *error) {
    switch (error->code) {
        case FP_DEVICE_RETRY_TOO_SHORT: return AcquiredInfo::LIFT_TOO_SOON;
        case FP_DEVICE_RETRY_CENTER_FINGER: return AcquiredInfo::PARTIAL;
        case FP_DEVICE_RETRY_REMOVE_FINGER: return AcquiredInfo::IMMOBILE;
        case FP_DEVICE_RETRY_TOO_FAST: return AcquiredInfo::TOO_FAST;
        default: return AcquiredInfo::INSUFFICIENT;
    }
}

class Session : public fingerprint::BnSession {
public:
    Session(std::shared_ptr<State> state, int user, Callback callback) : state_(std::move(state)), user_(user), store_(user), callback_(std::move(callback)) {}

    ScopedAStatus generateChallenge() override {
        later([](Session &its) {
            const int64_t challenge = some_number();
            its.state_->challenges.insert(challenge);
            its.callback_->onChallengeGenerated(challenge);
        });
        return ScopedAStatus::ok();
    }

    ScopedAStatus revokeChallenge(int64_t challenge) override {
        later([challenge](Session &its) {
            its.state_->challenges.erase(challenge);
            its.callback_->onChallengeRevoked(challenge);
        });
        return ScopedAStatus::ok();
    }

    ScopedAStatus enroll(const HardwareAuthToken &token, std::shared_ptr<common::ICancellationSignal> *signal) override {
        return begin(signal, [challenge = token.challenge](Session &its, Operation &operation) { its.enroll_now(challenge, operation); });
    }

    ScopedAStatus authenticate(int64_t, std::shared_ptr<common::ICancellationSignal> *signal) override {
        return begin(signal, [](Session &its, Operation &operation) { its.authenticate_now(operation); });
    }

    // Only asked of readers that say they can (supportsDetectInteraction).
    ScopedAStatus detectInteraction(std::shared_ptr<common::ICancellationSignal> *signal) override {
        return begin(signal, [](Session &its, Operation &) { its.callback_->onError(Error::UNABLE_TO_PROCESS, 0); });
    }

    ScopedAStatus enumerateEnrollments() override {
        later([](Session &its) { its.callback_->onEnrollmentsEnumerated(its.ids_here()); });
        return ScopedAStatus::ok();
    }

    ScopedAStatus removeEnrollments(const std::vector<int32_t> &ids) override {
        later([ids](Session &its) { its.remove_now(ids); });
        return ScopedAStatus::ok();
    }

    ScopedAStatus getAuthenticatorId() override {
        later([](Session &its) { its.callback_->onAuthenticatorIdRetrieved(its.ids_here().empty() ? 0 : its.store_.number(false)); });
        return ScopedAStatus::ok();
    }

    ScopedAStatus invalidateAuthenticatorId() override {
        later([](Session &its) { its.callback_->onAuthenticatorIdInvalidated(its.store_.number(true)); });
        return ScopedAStatus::ok();
    }

    ScopedAStatus resetLockout(const HardwareAuthToken &) override {
        later([](Session &its) {
            its.state_->tries.erase(its.user_);
            its.callback_->onLockoutCleared();
        });
        return ScopedAStatus::ok();
    }

    ScopedAStatus close() override {
        cancel();
        later([](Session &its) { its.callback_->onSessionClosed(); });
        return ScopedAStatus::ok();
    }

    // For readers under a screen.
    ScopedAStatus onPointerDown(int32_t, int32_t, int32_t, float, float) override { return ScopedAStatus::ok(); }
    ScopedAStatus onPointerUp(int32_t) override { return ScopedAStatus::ok(); }
    ScopedAStatus onUiReady() override { return ScopedAStatus::ok(); }
    ScopedAStatus onPointerDownWithContext(const fingerprint::PointerContext &) override { return ScopedAStatus::ok(); }
    ScopedAStatus onPointerUpWithContext(const fingerprint::PointerContext &) override { return ScopedAStatus::ok(); }
    ScopedAStatus onPointerCancelWithContext(const fingerprint::PointerContext &) override { return ScopedAStatus::ok(); }
    ScopedAStatus onContextChanged(const common::OperationContext &) override { return ScopedAStatus::ok(); }
    ScopedAStatus setIgnoreDisplayTouches(bool) override { return ScopedAStatus::ok(); }

    ScopedAStatus authenticateWithContext(int64_t id, const common::OperationContext &, std::shared_ptr<common::ICancellationSignal> *signal) override {
        return authenticate(id, signal);
    }
    ScopedAStatus enrollWithContext(const HardwareAuthToken &token, const common::OperationContext &, std::shared_ptr<common::ICancellationSignal> *signal) override {
        return enroll(token, signal);
    }
    ScopedAStatus detectInteractionWithContext(const common::OperationContext &, std::shared_ptr<common::ICancellationSignal> *signal) override {
        return detectInteraction(signal);
    }

    void cancel() {
        std::lock_guard lock(mutex_);
        if (auto operation = operation_.lock()) operation->cancel();
    }

private:
    void later(std::function<void(Session &)> job) {
        state_->reader.later([its = ref<Session>(), job = std::move(job)] { job(*its); });
    }

    ScopedAStatus begin(std::shared_ptr<common::ICancellationSignal> *signal, std::function<void(Session &, Operation &)> job) {
        auto operation = ndk::SharedRefBase::make<Operation>(state_->reader.context());
        *signal = operation;
        {
            std::lock_guard lock(mutex_);
            operation_ = operation;
        }
        later([operation, job = std::move(job)](Session &its) {
            if (operation->is_over()) its.callback_->onError(Error::CANCELED, 0);
            else job(its, *operation);
            its.state_->reader.rest();
        });
        return ScopedAStatus::ok();
    }

    // Those of the reader that is there. One from another computer or an older reader is of no use, and nobody should be asked for it.
    std::vector<int> ids_here() {
        std::vector<int> ids = store_.ids();
        if (FpDevice *device = state_->reader.pick()) {
            std::erase_if(ids, [&](int id) {
                const auto print = store_.read(id);
                return !print || !fp_print_compatible(print.get(), device);
            });
        }
        return ids;
    }

    // A failure that is none of the finger: whether to try once more, with the reader opened again.
    bool goes_on(const GError *error, int &left) {
        note(ANDROID_LOG_WARN, error->message);
        state_->reader.close();
        return left-- > 0;
    }

    void authenticate_now(Operation &operation) {
        Tries &tries = state_->tries[user_];
        if (tries.wrong >= TRIES) {
            callback_->onLockoutPermanent();
            return;
        }
        if (const int64_t left = tries.rests_until - now_ms(); left > 0) {
            callback_->onLockoutTimed(left);
            return;
        }
        for (int left = 3;;) {
            FpDevice *device = state_->reader.open(operation.get());
            if (operation.is_over()) {
                callback_->onError(Error::CANCELED, 0);
                return;
            }
            if (!device) {
                callback_->onError(Error::HW_UNAVAILABLE, 0);
                return;
            }
            const std::vector<int> ids = ids_here();
            GPtrArray *prints = g_ptr_array_new_with_free_func(g_object_unref);
            for (int id : ids) g_ptr_array_add(prints, store_.read(id).release());
            GError *error = nullptr;
            FpPrint *match = nullptr;
            // Some of the oldest compare with one finger only: then it is the last one.
            if (fp_device_has_feature(device, FP_DEVICE_FEATURE_IDENTIFY)) {
                fp_device_identify_sync(device, prints, operation.get(), nullptr, nullptr, &match, nullptr, &error);
            } else if (prints->len) {
                gboolean is_same = FALSE;
                auto *last = static_cast<FpPrint *>(g_ptr_array_index(prints, prints->len - 1));
                if (fp_device_verify_sync(device, last, operation.get(), nullptr, nullptr, &is_same, nullptr, &error) && is_same) match = FP_PRINT(g_object_ref(last));
            }
            int id = 0;
            for (guint i = 0; match && i < prints->len; i++) {
                if (fp_print_equal(match, static_cast<FpPrint *>(g_ptr_array_index(prints, i)))) id = ids[i];
            }
            g_clear_object(&match);
            g_ptr_array_unref(prints);
            if (Failure failure(error); failure) {
                if (g_error_matches(error, G_IO_ERROR, G_IO_ERROR_CANCELLED) || operation.is_over()) {
                    callback_->onError(Error::CANCELED, 0);
                    return;
                }
                if (error->domain == FP_DEVICE_RETRY) {
                    callback_->onAcquired(hint_of(error), 0);
                    continue;
                }
                if (goes_on(error, left)) continue;
                callback_->onError(Error::HW_UNAVAILABLE, 0);
                return;
            }
            left = 3;
            callback_->onAcquired(AcquiredInfo::GOOD, 0);
            if (id) {
                state_->tries.erase(user_);
                fingerprint::AuthenticateSuccess success;
                success.enrollmentId = id;
                callback_->onAuthenticationSucceededWithResult(success);
                return;
            }
            callback_->onAuthenticationFailed();
            tries.wrong++;
            if (tries.wrong >= TRIES) {
                callback_->onLockoutPermanent();
                return;
            }
            if (tries.wrong % TRIES_BEFORE_REST == 0) {
                tries.rests_until = now_ms() + REST_MS;
                callback_->onLockoutTimed(REST_MS);
                state_->reader.later(REST_MS, [its = ref<Session>()] { its->end_rest(); });
                return;
            }
        }
    }

    // The system waits to hear that, and listens for a finger again.
    void end_rest() {
        const auto its = state_->tries.find(user_);
        if (its != state_->tries.end() && its->second.wrong < TRIES && its->second.rests_until <= now_ms()) callback_->onLockoutCleared();
    }

    // How far the enrollment is, for the callback of the driver.
    struct Progress {
        Session *its;
        int id;
    };

    void enroll_now(int64_t challenge, Operation &operation) {
        if (!state_->challenges.contains(challenge)) {
            note(ANDROID_LOG_ERROR, "an enrollment that nobody signed in for");
            callback_->onError(Error::UNABLE_TO_PROCESS, 0);
            return;
        }
        const std::vector<int> taken = store_.ids();
        int id = 0;
        while (id == 0 || std::ranges::find(taken, id) != taken.end()) id = static_cast<int>(some_number() & 0x7fffffff);
        bool has_made_room = false;
        for (int left = 1;;) {
            FpDevice *device = state_->reader.open(operation.get());
            if (operation.is_over()) {
                callback_->onError(Error::CANCELED, 0);
                return;
            }
            if (!device) {
                callback_->onError(Error::HW_UNAVAILABLE, 0);
                return;
            }
            FpPrint *plan = fp_print_new(device);
            fp_print_set_username(plan, ("barq-" + std::to_string(user_)).c_str());
            GDate *today = g_date_new();
            g_date_set_time_t(today, time(nullptr));
            fp_print_set_enroll_date(plan, today);
            g_date_free(today);
            Progress progress{this, id};
            GError *error = nullptr;
            Held<FpPrint> print(fp_device_enroll_sync(
                device, plan, operation.get(),
                [](FpDevice *its_device, gint done, FpPrint *, gpointer data, GError *trouble) {
                    const auto &[its, its_id] = *static_cast<Progress *>(data);
                    its->callback_->onAcquired(trouble ? hint_of(trouble) : AcquiredInfo::GOOD, 0);
                    // The last one is told when the template is on the disk.
                    const int remaining = fp_device_get_nr_enroll_stages(its_device) - done;
                    if (!trouble && remaining > 0) its->callback_->onEnrollmentProgress(its_id, remaining);
                },
                &progress, &error));
            if (Failure failure(error); failure) {
                if (g_error_matches(error, G_IO_ERROR, G_IO_ERROR_CANCELLED) || operation.is_over()) {
                    callback_->onError(Error::CANCELED, 0);
                } else if (error->domain == FP_DEVICE_RETRY) {
                    callback_->onAcquired(hint_of(error), 0);
                    continue;
                } else if (g_error_matches(error, FP_DEVICE_ERROR, FP_DEVICE_ERROR_DATA_FULL)) {
                    if (!has_made_room && make_room(device)) {
                        has_made_room = true;
                        continue;
                    }
                    callback_->onError(Error::NO_SPACE, 0);
                } else if (g_error_matches(error, FP_DEVICE_ERROR, FP_DEVICE_ERROR_DATA_DUPLICATE)) {
                    callback_->onError(Error::UNABLE_TO_PROCESS, 0);
                } else if (goes_on(error, left)) {
                    continue;
                } else {
                    callback_->onError(Error::HW_UNAVAILABLE, 0);
                }
                return;
            }
            if (!store_.write(id, print.get())) {
                forget(device, print.get());
                callback_->onError(Error::NO_SPACE, 0);
                return;
            }
            store_.number(true);
            callback_->onEnrollmentProgress(id, 0);
            return;
        }
    }

    // Out of the reader's own memory.
    static void forget(FpDevice *device, FpPrint *print) {
        GError *error = nullptr;
        if (fp_device_has_feature(device, FP_DEVICE_FEATURE_STORAGE_DELETE) && !fp_device_delete_print_sync(device, print, nullptr, &error)) {
            note(ANDROID_LOG_WARN, std::string("a finger stays in the reader: ") + error->message);
        }
        g_clear_error(&error);
    }

    // The memory of the reader is full. What an earlier installation of this system left in it can go; what is from another system on
    // this computer, such as Windows, belongs to somebody.
    bool make_room(FpDevice *device) {
        if (!fp_device_has_feature(device, FP_DEVICE_FEATURE_STORAGE_LIST)) return false;
        GPtrArray *all = fp_device_list_prints_sync(device, nullptr, nullptr);
        if (!all) return false;
        std::vector<Held<FpPrint>> known;
        std::error_code none;
        for (const auto &entry : std::filesystem::directory_iterator("/data/vendor_de", none)) {
            const Store store(atoi(entry.path().filename().c_str()));
            for (int id : store.ids()) {
                if (auto print = store.read(id)) known.push_back(std::move(print));
            }
        }
        bool has_room = false;
        for (guint i = 0; i < all->len; i++) {
            auto *print = static_cast<FpPrint *>(g_ptr_array_index(all, i));
            const char *owner = fp_print_get_username(print);
            if (!owner || !g_str_has_prefix(owner, "barq-")) continue;
            if (std::ranges::any_of(known, [&](const auto &its) { return fp_print_equal(its.get(), print); })) continue;
            forget(device, print);
            has_room = true;
        }
        g_ptr_array_unref(all);
        return has_room;
    }

    void remove_now(const std::vector<int32_t> &ids) {
        for (int id : ids) {
            const auto print = store_.read(id);
            // Without its template here nobody gets in with what the reader may still know.
            store_.remove(id);
            if (!print) continue;
            FpDevice *there = state_->reader.pick();
            if (there && fp_print_get_device_stored(print.get()) && fp_print_compatible(print.get(), there)) {
                if (FpDevice *device = state_->reader.open(nullptr)) forget(device, print.get());
                state_->reader.rest();
            }
        }
        callback_->onEnrollmentsRemoved(ids);
    }

    std::shared_ptr<State> state_;
    const int user_;
    const Store store_;
    const Callback callback_;
    std::mutex mutex_;
    std::weak_ptr<Operation> operation_;
};

class Service : public fingerprint::BnFingerprint {
public:
    explicit Service(std::string name) : name_(std::move(name)), state_(std::make_shared<State>()) {}

    ScopedAStatus getSensorProps(std::vector<fingerprint::SensorProps> *all) override {
        fingerprint::SensorProps props;
        props.commonProps.sensorId = SENSOR;
        // Good for the lock screen and for apps that ask who is there. Not STRONG: that is for readers whose word a secure chip can check.
        props.commonProps.sensorStrength = common::SensorStrength::WEAK;
        props.commonProps.maxEnrollmentsPerUser = FINGERS;
        common::ComponentInfo info;
        info.componentId = name_;
        info.softwareVersion = std::string("libfprint ") + drivers_version();
        props.commonProps.componentInfo = {info};
        props.sensorType = fingerprint::FingerprintSensorType::STANDALONE;
        props.sensorLocations = {fingerprint::SensorLocation()};
        *all = {props};
        return ScopedAStatus::ok();
    }

    ScopedAStatus createSession(int32_t, int32_t user, const Callback &callback, std::shared_ptr<fingerprint::ISession> *session) override {
        auto its = ndk::SharedRefBase::make<Session>(state_, user, callback);
        std::lock_guard lock(mutex_);
        if (auto before = session_.lock()) before->cancel();
        session_ = its;
        *session = its;
        return ScopedAStatus::ok();
    }

private:
    const std::string name_;
    std::shared_ptr<State> state_;
    std::mutex mutex_;
    std::weak_ptr<Session> session_;
};

// ---- the start ----

std::string property(const char *name) {
    char value[PROP_VALUE_MAX] = "";
    __system_property_get(name, value);
    return value;
}

std::string line_of(const std::filesystem::path &path) {
    std::ifstream file(path);
    std::string line;
    std::getline(file, line);
    return line;
}

// The name of the driver for one of the USB devices that are there. Without opening any: this runs at every start.
std::optional<std::string> known_reader() {
    std::set<std::pair<unsigned, unsigned>> there;
    std::error_code none;
    for (const auto &entry : std::filesystem::directory_iterator("/sys/bus/usb/devices", none)) {
        there.emplace(strtoul(line_of(entry.path() / "idVendor").c_str(), nullptr, 16), strtoul(line_of(entry.path() / "idProduct").c_str(), nullptr, 16));
    }
    const char *name = drivers_find(
        [](unsigned vendor, unsigned product, void *all) { return static_cast<decltype(there) *>(all)->contains({vendor, product}); }, &there);
    return name ? std::optional<std::string>(name) : std::nullopt;
}

int look() {
    // A computer that had one gets a moment longer until its USB devices are there.
    const int64_t end = now_ms() + (property(SEEN).empty() ? 0 : 4000);
    std::optional<std::string> reader = known_reader();
    while (!reader && now_ms() < end) {
        usleep(100'000);
        reader = known_reader();
    }
    if (!reader) {
        if (!property(SEEN).empty()) __system_property_set(SEEN, "");
        return 0;
    }
    note(ANDROID_LOG_INFO, *reader);
    // etc/permissions/sku_fingerprint tells the system that there is one, etc/init starts the service.
    __system_property_set(SKU, "fingerprint");
    __system_property_set(NAME, reader->substr(0, PROP_VALUE_MAX - 1).c_str());
    __system_property_set(SEEN, "1");
    return 0;
}

// Of the system's libbinder_ndk, but not in the NDK.
template <typename Function>
Function *binder(const char *name) {
    static void *library = dlopen("libbinder_ndk.so", RTLD_NOW);
    auto *function = library ? reinterpret_cast<Function *>(dlsym(library, name)) : nullptr;
    if (!function) {
        note(ANDROID_LOG_FATAL, std::string(name) + " is missing");
        _exit(1);
    }
    return function;
}

}  // namespace

int main(int count, char **words) {
    // What GLib and the drivers say goes into the system's log.
    g_log_set_default_handler(
        [](const gchar *domain, GLogLevelFlags level, const gchar *text, gpointer) {
            if (level & (G_LOG_LEVEL_DEBUG | G_LOG_LEVEL_INFO) && !__android_log_is_loggable(ANDROID_LOG_DEBUG, TAG, ANDROID_LOG_INFO)) return;
            const int priority = level & (G_LOG_LEVEL_ERROR | G_LOG_LEVEL_CRITICAL) ? ANDROID_LOG_ERROR
                                 : level & G_LOG_LEVEL_WARNING                      ? ANDROID_LOG_WARN
                                                                                    : ANDROID_LOG_INFO;
            __android_log_print(priority, TAG, "%s: %s", domain ? domain : "", text);
        },
        nullptr);
    if (count > 1 && std::string_view(words[1]) == "--look") return look();
    binder<bool(uint32_t)>("ABinderProcess_setThreadPoolMaxThreadCount")(2);
    binder<void()>("ABinderProcess_startThreadPool")();
    auto service = ndk::SharedRefBase::make<Service>(property(NAME));
    const std::string name = std::string(fingerprint::IFingerprint::descriptor) + "/default";
    if (binder<binder_exception_t(AIBinder *, const char *)>("AServiceManager_addService")(service->asBinder().get(), name.c_str()) != EX_NONE) {
        note(ANDROID_LOG_FATAL, name + " is not taken");
        return 1;
    }
    binder<void()>("ABinderProcess_joinThreadPool")();
    return 1;
}
