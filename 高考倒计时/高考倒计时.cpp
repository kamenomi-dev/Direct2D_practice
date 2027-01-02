// 高考倒计时.cpp : 定义应用程序的入口点。
//

#include "高考倒计时.h"
#include <format>

namespace {
bool GetLocalFileTime(
    const toml::date_time& dateTime, FILETIME& fileTime
) {
    SYSTEMTIME systemTime{};
    systemTime.wYear   = (WORD)dateTime.date.year;
    systemTime.wMonth  = (WORD)dateTime.date.month;
    systemTime.wDay    = (WORD)dateTime.date.day;
    systemTime.wHour   = (WORD)dateTime.time.hour;
    systemTime.wMinute = (WORD)dateTime.time.minute;
    systemTime.wSecond = (WORD)dateTime.time.second;
    return SystemTimeToFileTime(&systemTime, &fileTime) != FALSE;
}

struct CountdownInfo {
    uint64_t days    = 0;
    uint64_t hours   = 0;
    uint64_t minutes = 0;
    uint64_t seconds = 0;
    bool     isEnded = false;
    bool     isValid = false;
};

CountdownInfo GetCountdownInfo(
    const toml::date_time& deadline
) {
    CountdownInfo info{};

    FILETIME deadlineFileTime{};
    if (!GetLocalFileTime(deadline, deadlineFileTime)) {
        return info;
    }
    info.isValid = true;

    SYSTEMTIME now{};
    GetLocalTime(&now);

    FILETIME nowFileTime{};
    SystemTimeToFileTime(&now, &nowFileTime);

    ULARGE_INTEGER deadlineValue{};
    ULARGE_INTEGER nowValue{};
    deadlineValue.LowPart  = deadlineFileTime.dwLowDateTime;
    deadlineValue.HighPart = deadlineFileTime.dwHighDateTime;
    nowValue.LowPart       = nowFileTime.dwLowDateTime;
    nowValue.HighPart      = nowFileTime.dwHighDateTime;

    if (nowValue.QuadPart >= deadlineValue.QuadPart) {
        info.isEnded = true;
        return info;
    }

    const auto remaining = (deadlineValue.QuadPart - nowValue.QuadPart) / 10000000ULL;
    info.days            = remaining / 86400;
    info.hours           = remaining % 86400 / 3600;
    info.minutes         = remaining % 3600 / 60;
    info.seconds         = remaining % 60;

    return info;
}

std::wstring FormatCountdown(
    const wchar_t* title, const CountdownInfo& info
) {
    if (!info.isValid) {
        return L"截止日期配置无效";
    }

    if (info.isEnded) {
        return std::format(L"{}已经结束", title);
    }

    return std::format(L"距离{}\n剩余 {} 天 {} 小时 {} 分 {} 秒", title, info.days, info.hours, info.minutes, info.seconds);
}
} // namespace

int APIENTRY wWinMain(
    _In_ HINSTANCE hInstance, _In_opt_ HINSTANCE hPrevInstance, _In_ LPWSTR lpCmdLine, _In_ int nCmdShow
) {
    UNREFERENCED_PARAMETER(hPrevInstance);
    UNREFERENCED_PARAMETER(lpCmdLine);

    Direct2D_UI::Initialize();

    struct ConfigStruct {
        bool isAutoRun = true;
        struct {
            toml::date_time CEE = {
                toml::date{2027, 6, 7},
                toml::time{9, 0}
            };
            toml::date_time CELST = {
                toml::date{2027, 6, 7},
                toml::time{9, 0}
            };
        } deadline;
    };

    class Config final : public ConfigWrapper<ConfigStruct> {
      public:
        Config() : ConfigWrapper<ConfigStruct>(L"config") {};
        ~Config() override { SaveConfig(); }

        std::u8string GetDefaultTemplateConfig() noexcept override {
            return u8"#2024届高三学长留，自己换成下一年的日期安排\n"
                   u8"is_auto_run = true"
                   u8"[deadline]\n"
                   u8"#CEE 高考简称\n"
                   u8"CEE   = 2027 - 06 - 07T09 : 00 : 00\n"
                   u8"#CELST 听说简称\n"
                   u8"CELST = 2027 - 03 - 13T08 : 30 : 00";
        }

        ConfigStruct DeserializeConfig(
            const toml::parse_result& root
        ) noexcept override {
            config.isAutoRun = root[L"is_auto_run"].value_or(true);

            config.deadline.CEE = root[L"deadline"][L"CEE"].value_or<toml::date_time>({
                toml::date{2027, 6, 7},
                toml::time{9, 0}
            });

            config.deadline.CELST = root[L"deadline"][L"CELST"].value_or<toml::date_time>({
                toml::date{2027, 3, 13},
                toml::time{8, 30}
            });

            return config;
        };

        void SerializeConfig(
            toml::table& tomlConfig, bool isInitial
        ) noexcept override {
            if (isInitial) {
                tomlConfig;
            }

            tomlConfig.insert_or_assign(L"is_auto_run", config.isAutoRun);

            toml::table deadline;
            deadline.insert_or_assign(L"CEE", config.deadline.CEE);
            deadline.insert_or_assign(L"CELST", config.deadline.CELST);
            tomlConfig.insert_or_assign(L"deadline", std::move(deadline));
        };
    };

    class MainWindow final : public Direct2D_UI::BaseWindow {
      public:
        explicit MainWindow(
            HINSTANCE instance
        )
        : Direct2D_UI::BaseWindow() {
            config.ReadConfig();

            Initialize(instance, L"高考倒计时", {0, 0}, {400, 200});
            HideInTaskbar(true);
            HideCaption(true);
            FixSize(true);
            SetWindowMovableByMouse(false);
            Create();
        }

        ~MainWindow() override = default;

        void OnWindowCreated() noexcept override {
            ApplyAcrylic(true);
            SetAutoRunAsCurrentUser(L"ExaminationCountdown", config.config.isAutoRun);
        }

        void InitializeComponents() noexcept override {
            label = std::make_shared<Direct2D_UI::Components::Label>();
            label->SetContent(L"Kamenomi 巨献");
            label->SetComponentRelativePosition({.left = 50.f, .top = 20.f});
            label->SetComponentSize({300.f, 160.f});
            label->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_TRAILING);
            label->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
            GetRenderableWindow().AppendChild(label);

            GetTimerScheduler().AssignIntervalTask(L"countdown", [this]() { UpdateCountdown(); }, 200);
            UpdateCountdown();
        }

        void UpdateCountdown() {
            const auto cee   = GetCountdownInfo(config.config.deadline.CEE);
            const auto celst = GetCountdownInfo(config.config.deadline.CELST);

            auto text = FormatCountdown(L"高考", cee);
            if (cee.isValid && !cee.isEnded && cee.days <= 7) {
                text = L"已是高考最后一周，加油！\n" + text;
            }
            text += L"\n" + FormatCountdown(L"英语听说考试", celst);

            if (label->GetContent() != text) {
                label->SetContent(text);
                label->Invalidate();
            }

            if (cee.isEnded && celst.isEnded) {
                GetTimerScheduler().RetireTask(L"countdown");
            }
        }

        Config                                          config;
        std::shared_ptr<Direct2D_UI::Components::Label> label;
    };

    MainWindow window{hInstance};

    {
        MONITORINFO monitorInfo{.cbSize = sizeof MONITORINFO};
        GetMonitorInfoW(MonitorFromWindow(window.GetWindow(), MONITOR_DEFAULTTONEAREST), &monitorInfo);

        const auto windowSize = window.GetWindowSize();
        window.SetWindowPosition({.x = monitorInfo.rcWork.right - (int32_t)windowSize.width - 50, .y = monitorInfo.rcWork.bottom - (int32_t)windowSize.height - 50});
    }

    ShowWindow(window.GetWindow(), nCmdShow);

    const auto result = Direct2D_UI::DoMessageLoop();
    Direct2D_UI::Uninitialize();

    return result;
}