#include "Base.h"

#include <map>

#include "Window.h"
#include "WindowMap.h"

Window* WindowMap::GetWindow(HWND hwnd) const {
    auto it = m_windowMap.find(hwnd);
    return it != m_windowMap.end() ? it->second : nullptr;
}

void WindowMap::Add(HWND hwnd, Window* window) {
    if (hwnd && !GetWindow(hwnd)) {
        m_windowMap.insert(std::make_pair(hwnd, window));
    }
}

void WindowMap::Clear() {
    for (const auto& pair : m_windowMap) {
        const HWND hwnd = pair.first;
        if (::IsWindow(hwnd)) {
            ::DestroyWindow(hwnd);
        }
    }
    m_windowMap.clear();
}

void WindowMap::Remove(HWND hwnd) {
    m_windowMap.erase(hwnd);
}

void WindowMap::Remove(Window* window) {
    for (auto it = m_windowMap.begin(); it != m_windowMap.end(); ++it) {
        if (window == it->second) {
            m_windowMap.erase(it);
            return;
        }
    }
}

WindowMap& WindowMap::Instance() {
    static WindowMap instance;
    return instance;
}
