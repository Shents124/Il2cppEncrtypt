// MetadataLoader.cpp — bản đã chỉnh sửa cho Unity 2022.3.58f1
// Baseline gốc: <Unity>\Editor\Data\il2cpp\libil2cpp\vm\MetadataLoader.cpp
// Đích thay thế: unityLibrary\src\main\Il2CppOutputProject\IL2CPP\libil2cpp\vm\MetadataLoader.cpp
// Bổ sung: hàm PromiseAntiencryption + hook giải mã global-metadata lúc runtime.
#include "il2cpp-config.h"
#include "MetadataLoader.h"
#include "os/File.h"
#include "os/Mutex.h"
#include "utils/MemoryMappedFile.h"
#include "utils/PathUtils.h"
#include "utils/Runtime.h"
#include "utils/Logging.h"


#if IL2CPP_TARGET_ANDROID && IL2CPP_TINY_DEBUGGER && !IL2CPP_TINY_FROM_IL2CPP_BUILDER
#include <stdlib.h>
extern "C"
{
    void* loadAsset(const char* path, int *size, void* (*alloc)(size_t));
}
#elif IL2CPP_TARGET_JAVASCRIPT && IL2CPP_TINY_DEBUGGER && !IL2CPP_TINY_FROM_IL2CPP_BUILDER
extern void* g_MetadataForWebTinyDebugger;
#endif

// Giải mã global-metadata trong bộ nhớ — đảo ngược thuật toán XOR ở hàm encrtypt_file của DLL.
void* PromiseAntiencryption(void* src, int64_t len)
{
    char* cp_src = (char*)src;   // Truy cập buffer file dưới dạng luồng byte
    const int safe_size = 1024;  // Kích thước vùng an toàn (không bị mã hóa)
    // 4 byte đầu vùng mã hóa: 16 bit thấp = độ dài mảng key (kl)
    unsigned int* ip_mask = (unsigned int*)(cp_src + safe_size);
    // Lấy độ dài mảng key
    int kl = (int)((*ip_mask) & 0xffff);
    // Độ dài phần dữ liệu thật (trừ đi 4 byte header + mảng key)
    const int64_t code_segment_size = len - sizeof(uint32_t) * (kl + 1);
    const int64_t code_encryption_size = code_segment_size - safe_size;
    // Cấp phát khối bộ nhớ mới chứa dữ liệu đã giải mã
    char* buffer = (char*)malloc(code_segment_size);
    // Copy nguyên vùng an toàn sang buffer mới
    memcpy(buffer, cp_src, safe_size);
    // Con trỏ vùng dữ liệu trong buffer mới
    unsigned int* ip_data = (unsigned int*)(buffer + safe_size);
    unsigned int* t = ip_mask + 1;       // Con trỏ mảng key
    unsigned int* d = ip_mask + kl + 1;  // Con trỏ vùng dữ liệu đã mã hóa
    // Giải mã: XOR ngược lại theo đúng công thức chỉ số lúc mã hóa
    for (int64_t i = 0; i < code_encryption_size; i += 4)
    {
        *(ip_data + i / 4) = (*(t + ((i + (i / kl)) % kl))) ^ (*(d + i / 4));
    }
    return (void*)buffer;
}

// Cache con trỏ để UnloadMetadataFile giải phóng đúng vùng nhớ
extern void* g_cacheFileHeader = NULL;    // buffer file được memory-map (dữ liệu mã hóa)
extern void* g_cacheDecodeHeader = NULL;  // buffer đã giải mã (malloc trong PromiseAntiencryption)

void* il2cpp::vm::MetadataLoader::LoadMetadataFile(const char* fileName)
{
#if IL2CPP_TARGET_ANDROID && IL2CPP_TINY_DEBUGGER && !IL2CPP_TINY_FROM_IL2CPP_BUILDER
    std::string resourcesDirectory = utils::PathUtils::Combine(utils::StringView<char>("Data"), utils::StringView<char>("Metadata"));

    std::string resourceFilePath = utils::PathUtils::Combine(resourcesDirectory, utils::StringView<char>(fileName, strlen(fileName)));

    int size = 0;
    return loadAsset(resourceFilePath.c_str(), &size, malloc);
#elif IL2CPP_TARGET_JAVASCRIPT && IL2CPP_TINY_DEBUGGER && !IL2CPP_TINY_FROM_IL2CPP_BUILDER
    return g_MetadataForWebTinyDebugger;
#else
    std::string resourcesDirectory = utils::PathUtils::Combine(utils::Runtime::GetDataDir(), utils::StringView<char>("Metadata"));

    std::string resourceFilePath = utils::PathUtils::Combine(resourcesDirectory, utils::StringView<char>(fileName, strlen(fileName)));

    int error = 0;
    os::FileHandle* handle = os::File::Open(resourceFilePath, kFileModeOpen, kFileAccessRead, kFileShareRead, kFileOptionsNone, &error);
    if (error != 0)
    {
        utils::Logging::Write("ERROR: Could not open %s", resourceFilePath.c_str());
        return NULL;
    }

    // Map file (đã mã hóa) vào bộ nhớ, đồng thời lưu con trỏ vào cache
    void* fileBuffer = g_cacheFileHeader = utils::MemoryMappedFile::Map(handle);

    // Lấy độ dài file rồi giải mã sang một buffer mới
    int ero;
    int64_t length = os::File::GetLength(handle, &ero);
    void* decBuffer = g_cacheDecodeHeader = PromiseAntiencryption(fileBuffer, length);

    os::File::Close(handle, &error);
    if (error != 0)
    {
        utils::MemoryMappedFile::Unmap(fileBuffer);
        fileBuffer = NULL;
        return NULL;
    }

    // Trả về buffer ĐÃ GIẢI MÃ để engine dùng
    return decBuffer;
#endif
}

void il2cpp::vm::MetadataLoader::UnloadMetadataFile(void* fileBuffer)
{
    // Nếu là buffer giải mã (do malloc) thì free nó, rồi chuyển sang unmap buffer file gốc
    if (g_cacheDecodeHeader == fileBuffer)
    {
        free(fileBuffer);
        fileBuffer = g_cacheFileHeader;
    }

#if IL2CPP_TARGET_ANDROID && IL2CPP_TINY_DEBUGGER && !IL2CPP_DEBUGGER_TESTS
    free(fileBuffer);
#else
    bool success = il2cpp::utils::MemoryMappedFile::Unmap(fileBuffer);
    NO_UNUSED_WARNING(success);
    IL2CPP_ASSERT(success);
#endif
}
