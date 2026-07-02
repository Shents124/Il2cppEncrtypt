// MemoryMappedFile.h — bản STOCK của Unity 2022.3.58f1 (KHÔNG chỉnh sửa).
// Giống hệt bản gói cũ 2021.3 dùng, nên chỉ cần copy đè đúng bản engine.
// Đích thay thế: unityLibrary\src\main\Il2CppOutputProject\IL2CPP\libil2cpp\utils\MemoryMappedFile.h
#pragma once

#include <map>
#include "os/File.h"
#include "os/Mutex.h"
#include "os/MemoryMappedFile.h"

namespace il2cpp
{
namespace utils
{
    class MemoryMappedFile
    {
    public:
        static void* Map(os::FileHandle* file);
        static void* Map(os::FileHandle* file, int64_t length, int64_t offset);
        static void* Map(os::FileHandle* file, int64_t length, int64_t offset, int32_t access);
        static bool Unmap(void* address);
        static bool Unmap(void* address, int64_t length);
    };
}
}
