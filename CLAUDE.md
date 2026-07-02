# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Đây là gì

`EasyObfuscation` là công cụ gia cố (hardening) Unity IL2CPP: mã hóa file `global-metadata.dat` lúc build để các công cụ như Il2CppDumper không thể trích xuất tĩnh thông tin type/method/field từ APK đã đóng gói. Engine sẽ tự giải mã file này trong bộ nhớ lúc runtime.

Repo gồm hai nửa tách biệt và phải **đồng bộ về mặt thuật toán** với nhau:

1. **DLL Windows (C++)** — build từ solution Visual Studio này, tên output là `EasyObfuscation.dll`. Nó chạy bên trong Unity Editor lúc build Android, thực hiện việc mã hóa + thay thế mã nguồn engine.
2. **Mã nguồn engine IL2CPP đã chỉnh sửa (C++)** — các bản copy đã patch tay của file runtime Unity, nằm trong `loader_2022.3.58f1/`. Chúng được copy vào project Android xuất ra để runtime biết cách giải mã.

Repo không có test suite, không có cấu hình lint. "Build" nghĩa là biên dịch DLL; "chạy" nghĩa là gọi DLL từ Unity trong một lần build Android thực tế.

## Build

Build DLL bằng MSBuild / Visual Studio (toolset **v143**, cấu hình **Release | x64**):

```powershell
msbuild Il2cppEncrtypt.sln /p:Configuration=Release /p:Platform=x64
```

Output: `x64/Release/EasyObfuscation.dll`. Sau khi build, copy DLL này vào project Unity tại `Assets/EasyObfuscation/Editor/` (DLL cũng được đóng gói sẵn trong `plugins/EasyObfuscation.unitypackage`).

## Các mảnh ghép liên kết với nhau thế nào (bức tranh tổng thể)

Cơ chế mã hóa và cơ chế giải mã là hai codebase tách biệt cùng cài đặt một thuật toán XOR nhưng theo chiều ngược nhau. **Nếu sửa một bên, bắt buộc phải sửa bên còn lại**, nếu không game sẽ crash lúc khởi động.

- **Mã hóa** nằm ở `Native.cpp` → `encrtypt_file()`.
- **Giải mã** nằm ở `loader_2022.3.58f1/vm_MetadataLoader.cpp` → `PromiseAntiencryption()`.

Cả hai phải khớp nhau về: vùng header 1024 byte không mã hóa (`safe_size`), 4 byte đầu chứa độ dài (16 bit thấp = số phần tử key `kl`, 16 bit cao = số ngẫu nhiên gây nhiễu), mảng key ngẫu nhiên gồm `kl` uint, và công thức chỉ số xoay vòng `index = (i + i/kl) % kl` áp cho từng khối 4 byte.

### Cấu trúc file sau khi mã hóa

```
[ Header an toàn 1024 byte (giữ nguyên) ] [ 4 byte độ dài ] [ Mảng key ngẫu nhiên kl phần tử ] [ Vùng dữ liệu đã XOR ]
```

Header an toàn để nguyên dạng plaintext vì engine cần đọc magic/version từ đó trước khi việc giải mã bắt đầu.

### Luồng runtime

Hàm `MetadataLoader::LoadMetadataFile` đã patch sẽ memory-map file đã mã hóa, gọi `PromiseAntiencryption` để tạo buffer đã giải mã trên heap, rồi trả về *buffer đó* cho engine. Các biến global `g_cacheFileHeader` / `g_cacheDecodeHeader` giúp `UnloadMetadataFile` giải phóng đúng buffer đã giải mã và unmap buffer gốc.

### Ba hàm export của DLL (gọi từ C# trong Unity)

Khai báo trong `Native.h`, cài đặt trong `Native.cpp`, và được gọi từ `EOBuildProcessor.cs` (`MyCustomBuildProcessor : IPostprocessBuildWithReport`) qua `[DllImport("EasyObfuscation")]`:

| Hàm export | Vai trò |
|------------|---------|
| `SetDisplayLog(callback)` | Đăng ký callback log để chuyển tiếp thông điệp từ C++ ra Unity Console. |
| `EncryptionCode(path)` | Mã hóa `global-metadata.dat` trong project Android xuất ra theo path. |
| `OverrideLoader(path)` | Copy các file engine đã patch từ `Assets/EasyObfuscation/Editor/local/` đè lên mã nguồn IL2CPP của project xuất ra. |

`OnPostprocessBuild` chỉ chạy với `BuildTarget.Android`; nó gọi `EncryptionCode` rồi `OverrideLoader`. iOS bị bỏ trống (stub).

### Các đường dẫn hard-code và kiểm tra version

`OverrideLoader` copy tới các đường dẫn tương đối cố định bên trong project xuất ra (`unityLibrary/src/main/Il2CppOutputProject/IL2CPP/libil2cpp/...` và `.../assets/bin/Data/Managed/Metadata/global-metadata.dat`). Trước khi ghi đè, nó kiểm tra version bằng cách đọc 11 byte tại offset `0x12` của `data.unity3d` rồi so với chuỗi literal `"2022.3.58f1"`. Bước kiểm tra này tồn tại vì mã nguồn IL2CPP khác nhau giữa các phiên bản Unity — ghi đè nhầm loader của phiên bản khác sẽ crash mọi game dùng Editor đó.

**Khi port sang phiên bản Unity khác:** cập nhật chuỗi version trong `Native.cpp` (muốn chấp nhận mọi patch 2022.3.x thì so 6 byte với `"2022.3"` thay vì cả chuỗi), và tạo lại ba file trong `loader_2022.3.58f1/` từ mã nguồn `libil2cpp` gốc của phiên bản đó (áp lại phần sửa `PromiseAntiencryption` vào `MetadataLoader.cpp`; `MemoryMappedFile.cpp/.h` thường là bản stock giống byte-for-byte). Các file trong `loader_2022.3.58f1/` dùng quy ước đặt tên `<thư_mục>_<tên_file>` (ví dụ `vm_MetadataLoader.cpp` → `vm/MetadataLoader.cpp`).

## Lưu ý (Gotchas)

- **Macro export không khớp:** `DLL_CALL` trong `Native.h` kiểm tra `SAMPLE_EXPORTS`, nhưng project lại định nghĩa `IL2CPPENCRTYPT_EXPORTS`, nên `DLL_CALL` bị phân giải thành `dllimport` tại phần định nghĩa hàm. Hiện tại build vẫn tạo ra các export hoạt động được, nhưng cần để ý điểm này nếu việc export/linkage có lỗi.
- **Độ mạnh mã hóa:** đây là anti-tamper/obfuscation, không phải bảo mật thực sự. Key được lưu ngay trong file, và XOR chỉ chống được công cụ dump tự động — không chống được phân tích thủ công hoặc dump memory lúc runtime. Đừng mô tả nó như mã hóa mạnh.
- File `README.md` chính là tài liệu thiết kế (tiếng Việt/tiếng Trung); đây là nguồn giải thích chính thức về cơ chế và các ghi chú khi port.