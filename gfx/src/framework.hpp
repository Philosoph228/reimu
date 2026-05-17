#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <Windows.h>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <map>
#include <memory>
#include <mutex>
#include <numbers>
#include <string>
#include <thread>
#include <type_traits>
#include <unordered_set>
#include <utility>
#include <vector>
#include <functional>

#include <filesystem>
#include <fstream>
namespace fs = std::filesystem;

#include <chrono>
#include <random>

#include <crtdbg.h>
#define ASSERT(expr) _ASSERTE(expr)

#define GFX_INLINE   inline
