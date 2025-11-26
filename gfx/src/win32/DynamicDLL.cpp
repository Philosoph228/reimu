#include "Base.h"

#include "DynamicDLL.h"

DynamicDLL::DynamicDLL(std::wstring name, bool load) : m_name(name), m_hModule(nullptr) {
    if (load) {
        Load();
    }
}

DynamicDLL::~DynamicDLL() {
    Release();
}

void DynamicDLL::Load() {
    if (m_hModule) {
        throw std::logic_error("Library already loaded");
    }

    HMODULE hModule = ::LoadLibrary(m_name.c_str());
    if (!hModule) {
        throw std::runtime_error("Failed to load library");
    }

    m_hModule = hModule;
}

void DynamicDLL::Release() {
    if (m_hModule) {
        ::FreeLibrary(m_hModule);
        m_hModule = nullptr;
    }
}

[[nodiscard]] bool DynamicDLL::IsLoaded() const noexcept {
    return m_hModule != nullptr;
}
