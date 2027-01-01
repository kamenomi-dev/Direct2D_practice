#pragma once
#include <toml.hpp>
#include <string>
#include <fstream>
#include <sstream>
#include <filesystem>

using namespace std::literals::string_view_literals;

struct ThisIsAEmptyStruct {};

template <typename Config>
class ConfigWrapper {
  public:
    ConfigWrapper() = default;
    explicit ConfigWrapper(
        const std::wstring& name, const std::wstring& path = L""
    )
    : _configName(name) {
        if (!path.empty()) {
            _configPath = path;
        }
    }
    virtual ~ConfigWrapper() = default;

    std::wstring ComputePath() noexcept {
        auto path  = std::filesystem::path{_configPath}.parent_path() / _configName;
        path      += L".toml";
        return path.wstring();
    }

    Config ReadConfig() {
        if (const auto file = ComputePath(); std::filesystem::exists(file)) {
            return config = DeserializeConfig(toml::parse_file(file));
        }

        SaveConfigAsString(GetDefaultTemplateConfig());
        return ReadConfig();
    }

    bool SaveConfig() {
        toml::table tomlConfig{};
        const auto  file = ComputePath();
        SerializeConfig(tomlConfig, !std::filesystem::exists(file));

        const auto tmp = file + L".tmp";
        {
            std::ofstream out{tmp, std::ios::binary | std::ios::trunc};
            if (!out) {
                return false;
            }
            out << tomlConfig;
            if (!out.good()) {
                return false;
            }
        }

        return MoveFileExW(tmp.c_str(), file.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH) != FALSE;
    }

    bool SaveConfigAsString(
        const std::u8string& text
    ) {
        toml::table tomlConfig{};
        const auto  file = ComputePath();
        SerializeConfig(tomlConfig, !std::filesystem::exists(file));

        const auto tmp = file + L".tmp";
        {
            std::ofstream out{tmp, std::ios::binary | std::ios::trunc};
            if (!out) {
                return false;
            }
            out.write((const char*)text.data(), text.size());
            if (!out.good()) {
                return false;
            }
        }

        return MoveFileExW(tmp.c_str(), file.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH) != FALSE;
    }

    virtual std::u8string GetDefaultTemplateConfig() noexcept = 0;

    virtual Config DeserializeConfig(const toml::parse_result& root) noexcept = 0;

    virtual void SerializeConfig(toml::table& tomlConfig, bool isInitial) noexcept = 0;

    Config config = {};

  private:
    std::wstring _configName = L"untitled";
    std::wstring _configPath = L"./";
};