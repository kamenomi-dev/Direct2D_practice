#pragma once
#include <algorithm>
#include <cstdint>
#include <functional>
#include <unordered_map>
#include <string>
#include <vector>
#include <Windows.h>

namespace Direct2D_UI::Utils {
inline constexpr UINT_PTR TIMER_ID_SCHEDULER = 1;

struct TimerTask {
    std::function<void()> callback    = {};
    uint32_t              duration    = 200;
    uint64_t              next_due    = 0;
    bool                  is_interval = false;
};

class TimerScheduler final {
  public:
    TimerScheduler() = default;
    explicit TimerScheduler(
        HWND window
    )
    : _window(window) {}

    void AttachWindow(
        HWND window
    ) {
        _window = window;
    }

    bool AssignIntervalTask(
        const std::wstring& name, const std::function<void()>& callback, uint32_t duration = 200
    ) {
        if (duration < USER_TIMER_MINIMUM) {
            return false;
        }

        _tasks[name] = {callback, duration, GetTickCount64() + duration, true};
        ResetTimer();
        return true;
    }

    bool AssignTimeoutTask(
        const std::wstring& name, const std::function<void()>& callback, uint32_t duration = 200
    ) {
        if (duration < USER_TIMER_MINIMUM) {
            return false;
        }

        _tasks[name] = {callback, duration, GetTickCount64() + duration, false};
        ResetTimer();
        return true;
    }

    bool RetireTask(
        const std::wstring& name
    ) {
        const bool removed = _tasks.erase(name) > 0;
        if (removed) {
            ResetTimer();
        }

        return removed;
    }

    void Clear() {
        _tasks.clear();
        ResetTimer();
    }

    bool TimerMessageProcedure(
        UINT_PTR index
    ) {
        if (_window == nullptr || index != TIMER_ID_SCHEDULER) {
            return false;
        }

        const auto now = GetTickCount64();

        std::vector<std::function<void()>> pendingCallbacks;
        for (auto it = _tasks.begin(); it != _tasks.end();) {
            auto& task = it->second;
            if (now < task.next_due) {
                ++it;
                continue;
            }

            if (task.callback) {
                pendingCallbacks.push_back(task.callback);
            }

            if (task.is_interval) {
                task.next_due += task.duration;
                if (task.next_due <= now) {
                    task.next_due = now + task.duration;
                }
                ++it;
            } else {
                it = _tasks.erase(it);
            }
        }

        for (const auto& callback : pendingCallbacks) {
            callback();
        }

        if (_tasks.empty() ? (_timerId != NULL) : (ComputeMinimumDuration() != _activeDuration)) {
            ResetTimer();
        }
        return true;
    }

  private:
    uint32_t ComputeMinimumDuration() const {
        if (_tasks.empty()) {
            return 200;
        }

        uint32_t minimum = UINT32_MAX;
        for (const auto& [_, second] : _tasks) {
            minimum = (std::min)(minimum, second.duration);
        }

        return minimum;
    }

    bool ResetTimer() {
        if (_window == nullptr) {
            return false;
        }

        if (_timerId) {
            KillTimer(_window, _timerId);
            _timerId        = NULL;
            _activeDuration = 0;
        }

        if (_tasks.empty()) {
            return true;
        }

        const auto duration = ComputeMinimumDuration();

        _timerId = SetTimer(_window, TIMER_ID_SCHEDULER, duration, nullptr);
        if (_timerId != NULL) {
            _activeDuration = duration;
            return true;
        }

        return false;
    }

  private:
    HWND                                        _window         = nullptr;
    UINT_PTR                                    _timerId        = NULL;
    uint32_t                                    _activeDuration = 0;
    std::unordered_map<std::wstring, TimerTask> _tasks          = {};
};
} // namespace Direct2D_UI::Utils
