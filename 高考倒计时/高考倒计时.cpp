// 高考倒计时.cpp : 定义应用程序的入口点。
//

#include "高考倒计时.h"

int APIENTRY wWinMain(
    _In_ HINSTANCE hInstance, _In_opt_ HINSTANCE hPrevInstance, _In_ LPWSTR lpCmdLine, _In_ int nCmdShow
) {
    UNREFERENCED_PARAMETER(hPrevInstance);
    UNREFERENCED_PARAMETER(lpCmdLine);

    Direct2D_UI::Initialize();

    struct ConfigStruct {
        toml::date_time deadline = {
            toml::date{2027, 6, 7},
            toml::time{9, 0}
        };
    };
    class Config final : public ConfigWrapper<ConfigStruct> {
      public:
        Config() : ConfigWrapper<ConfigStruct>(L"config") {};
        ~Config() override { SaveConfig(); }
        ConfigStruct DeserializeConfig(
            const toml::parse_result& root
        ) override {
            config.deadline = root[L"deadline"].value_or<toml::date_time>({
                toml::date{2027, 6, 7},
                toml::time{9, 0}
            });

            return config;
        };

        void SerializeConfig(
            toml::table& tomlConfig, bool isInitial
        ) override {
            if (isInitial) {
                tomlConfig;
            }

            tomlConfig.insert_or_assign(L"deadline", config.deadline);
        };
    };

    class MainWindow final : public Direct2D_UI::BaseWindow {
      public:
        explicit MainWindow(
            HINSTANCE instance
        )
        : Direct2D_UI::BaseWindow() {
            config.ReadConfig();

            Initialize(instance, L"高考倒计时");
            HideCaption(true);
            SetWindowMovableByMouse(false);
            Create();
        }

        ~MainWindow() override = default;

        void InitializeComponents() override {
            label = std::make_shared<Direct2D_UI::Components::DurableLabel>();
            label->SetContent(std::to_wstring(config.config.deadline.date.year));
            label->SetComponentRelativePosition({.left = FLT_MAX, .top = FLT_MAX});
            label->SetComponentSize({200.f, 50.f});
            GetRenderableWindow().AppendChild(label);
        }

        Config                                                 config;
        std::shared_ptr<Direct2D_UI::Components::DurableLabel> label;
    };

    MainWindow window{hInstance};
    window.CenterWindow();
    ShowWindow(window.GetWindow(), nCmdShow);

    const auto result = Direct2D_UI::DoMessageLoop();
    Direct2D_UI::Uninitialize();

    return result;
}