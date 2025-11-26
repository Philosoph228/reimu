#pragma once

#include <map>

class Window;

class WindowMap {
public:
    Window* GetWindow(HWND hwnd) const;

    void Add(HWND hwnd, Window* window);
    void Clear();
    void Remove(HWND hwnd);
    void Remove(Window* window);

    static WindowMap& Instance();

private:
    std::map<HWND, Window*> m_windowMap;
};
