#pragma once

#include <Windows.h>

#include <stdexcept>
#include <string>

class DynamicDLL {
public:
    // Delete copy cosntructor and assigment operator
    DynamicDLL(const DynamicDLL&) = delete;
    DynamicDLL& operator=(const DynamicDLL&) = delete;

    // Default move constructor and assigment operator
    DynamicDLL(DynamicDLL&&) noexcept = default;
    DynamicDLL& operator=(DynamicDLL&&) noexcept = default;

    explicit DynamicDLL(std::wstring name, bool load = false);
    virtual ~DynamicDLL();
    void Load();
    void Release();

    template<typename T, typename... Args>
    auto CallOnce(std::string name, Args&&... args) -> typename std::invoke_result<T, Args...>::type {
        auto fn = LoadFunction<T>(name);
        return fn(std::forward<Args>(args)...);
    }

    template<typename T>
    T LoadFunction(std::string name) const {
        if (!m_hModule) {
            throw std::logic_error("Library not loaded");
        }

        FARPROC proc = ::GetProcAddress(m_hModule, name.c_str());
        if (!proc) {
            throw std::runtime_error("Function not found");
        }

        return reinterpret_cast<T>(proc);
    }

    [[nodiscard]] bool IsLoaded() const noexcept;

private:
    HMODULE m_hModule;
    std::wstring m_name;
};
