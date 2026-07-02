#pragma once
#ifdef SAMPLE_EXPORTS
#define DLL_CALL __declspec(dllexport)
#else
#define DLL_CALL __declspec(dllimport)
#endif

// Kiểu callback dùng để in log ra bên ngoài (Unity Console)
typedef void (*LogCallback)(char* message, int iSize);


// Copy đè các file engine đã chỉnh sửa (MetadataLoader, MemoryMappedFile) vào Android project
// để engine biết cách GIẢI MÃ file global-metadata lúc runtime
extern "C" DLL_CALL void OverrideLoader(char* path);

// MÃ HÓA file global-metadata.dat trong Android project theo đường dẫn truyền vào
extern "C" DLL_CALL void EncryptionCode(char* path);

// Đăng ký hàm callback để nhận và hiển thị log
extern "C" DLL_CALL void SetDisplayLog(LogCallback logCall);



