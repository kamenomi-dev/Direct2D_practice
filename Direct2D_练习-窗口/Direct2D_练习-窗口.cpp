// Direct2D_练习-窗口.cpp : 定义应用程序的入口点。
//

#include "Direct2D_练习-窗口.h"

int APIENTRY wWinMain(
    _In_ HINSTANCE hInstance, _In_opt_ HINSTANCE hPrevInstance, _In_ LPWSTR lpCmdLine, _In_ int nCmdShow
) {
    Direct2D_UI::Initialize();

    class MainWindow final : public Direct2D_UI::BaseWindow {
      public:
        explicit MainWindow(
            HINSTANCE instance
        )
        : Direct2D_UI::BaseWindow() {
            Initialize(instance);
            HideCaption(false);
            SetWindowMovableByMouse(true);
            Create();
        }

        ~MainWindow() override = default;

        void OnWindowCreated() noexcept override {}

        void InitializeComponents() noexcept override {
            label = std::make_shared<Direct2D_UI::Components::DurableLabel>();
            label->SetContent(L"Hello world!");
            label->SetComponentRelativePosition({.left = FLT_MAX, .top = FLT_MAX});
            label->SetComponentSize({100.f, 50.f});
            GetRenderableWindow().AppendChild(label);

            button = std::make_shared<Direct2D_UI::Components::Button>();
            button->SetContent(L"新建按钮 1");
            button->SetComponentRelativePosition({.left = FLT_MAX, .top = FLT_MAX, .bottom = 100.f});
            button->SetComponentSize({200.f, 50.f});
            button->RegisterClickEvent([this]() {
                MessageBoxExW(GetWindow(), L"新建按钮 1 按下了", L"", NULL, NULL);
                GetTimerScheduler().RetireTask(L"deadline");
            });

            GetTimerScheduler().AssignIntervalTask(
                L"deadline",
                [this]() {
                    static int idx = 0;
                    button->SetContent(std::to_wstring(idx));
                    button->Invalidate();
                    idx++;
                },
                1000
            );

            GetRenderableWindow().AppendChild(button);
        }

        std::shared_ptr<Direct2D_UI::Components::DurableLabel> label;
        std::shared_ptr<Direct2D_UI::Components::Button>       button;
    };

    MainWindow window{hInstance};
    window.CenterWindow();
    ShowWindow(window.GetWindow(), nCmdShow);

    const auto result = Direct2D_UI::DoMessageLoop();
    Direct2D_UI::Uninitialize();

    return result;
}