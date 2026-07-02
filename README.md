# Mã hóa file ánh xạ mã nguồn Global-metadata của Unity

- Có thể dùng để **gia cố (hardening) APK Android**
- Có thể dùng để **xử lý vỏ bọc (vest package) obfuscation trên iOS** (tạm thời chưa công khai)
- Có thể dùng để **làm rối mã (code obfuscation)**

> Đây là bản dịch tiếng Việt của [README.md](./README.md) (gốc tiếng Trung), kèm bổ sung phần giải thích mã nguồn.

## Tải Unitypackage

[./plugins/EasyObfuscation.unitypackage](./plugins/EasyObfuscation.unitypackage)

### Cách sử dụng

Import Unitypackage vào project → xuất ra Android project → đóng gói là xong.
![](./README_RES/import.jpg)

### Kiểm tra mã hóa có thành công không

> Dùng **Il2CppDumper** để kiểm tra xem có thể bị phá (crack) hay không.

[Video hướng dẫn trên bilibili](https://www.bilibili.com/video/BV1CQ4y137Gs/?vd_source=144e0a15a312c88bfe222df707be48d5)

---

## global-metadata.dat là gì?

Trong engine Unity, `global-metadata.dat` là một loại **file metadata (siêu dữ liệu)**, chứa toàn bộ thông tin mà mã IL đã biên dịch cần đến — bao gồm thông tin kiểu (type), thông tin phương thức (method), thông tin trường (field), v.v. Nó là một **file nhị phân**, thường được lưu trong thư mục `il2cpp` bên trong thư mục `Data` của project Unity.

### Tác dụng của global-metadata.dat

Tác dụng của file `global-metadata.dat` là để **chuyển đổi mã IL sang mã C++ lúc runtime**. IL2CPP (Intermediate Language to C++) là một tùy chọn build của Unity engine, nó biên dịch mã C# thành mã IL, rồi lại chuyển mã IL thành mã C++, từ đó nâng cao hiệu năng và tính bảo mật của game.

Trong quá trình chuyển đổi, file `global-metadata.dat` cực kỳ quan trọng, vì nó chứa toàn bộ thông tin mà mã IL đã biên dịch cần. IL2CPP **liên kết** thông tin metadata trong file `global-metadata.dat` với mã C++ đã chuyển đổi, giúp mã C++ có thể gọi và truy cập mã IL một cách chính xác lúc chạy.

### Nguyên lý tầng thấp (low-level) của global-metadata.dat

Trong Unity engine, file `global-metadata.dat` được sinh ra thông qua toolchain IL2CPP. IL2CPP phân tích (parse) mã IL đã biên dịch thành từng struct (cấu trúc dữ liệu), các struct này chứa thông tin kiểu, thông tin phương thức, thông tin trường... của mã IL. Sau đó, IL2CPP lưu các struct này vào một file nhị phân, chính là file `global-metadata.dat`.

Lúc runtime, IL2CPP sẽ **nạp file `global-metadata.dat` vào bộ nhớ**, và liên kết thông tin metadata với mã C++ đã chuyển đổi. Khi mã C++ cần truy cập thông tin kiểu, phương thức, trường... của mã IL, IL2CPP sẽ dựa vào thông tin metadata trong file `global-metadata.dat`, lấy thông tin tương ứng từ bộ nhớ và chuyển nó thành mã C++.

### Dịch ngược (decompile) và chỉnh sửa

File `global-metadata.dat` cũng **có thể bị dịch ngược** để lấy thông tin metadata của project game. Điều này rất hữu ích cho lập trình viên game và nhà nghiên cứu, vì họ có thể hiểu cấu trúc và chi tiết triển khai của game mà không cần truy cập mã nguồn. Tuy nhiên cần lưu ý rằng việc chỉnh sửa file `global-metadata.dat` có thể khiến game chạy lỗi hoặc bất thường, nên trừ khi thật sự cần thiết, thường không khuyến khích chỉnh sửa.

Bên dưới ta xem cách `global-metadata.dat` được gọi trong Unity.
![](./README_RES/global-metadata-cpp.jpg)
Ta thấy interface `Initialize()` của `MetadataCache` gọi tới file này, và thời điểm gọi interface này chính là **lúc game khởi động**. Sau đó interface `Initialize` sẽ phân tích thông tin của file này rồi **cache lại** để dùng cho các lần sau.

### Tính bảo mật của file global-metadata.dat

Vì file `global-metadata.dat` chứa thông tin metadata của project game, nên nó cũng chứa một số **thông tin nhạy cảm**, như tên class, tên phương thức... Những thông tin này có thể bị hacker dùng để dịch ngược và crack game, do đó cần chú ý bảo vệ tính an toàn của file.

Nói chung, Unity engine sẽ mã hóa file `global-metadata.dat` để ngăn nó bị truy cập và chỉnh sửa trực tiếp. Chỉ đến lúc runtime engine mới giải mã file và nạp vào bộ nhớ. Cách mã hóa này có thể bảo vệ file ở một mức độ nhất định, nhưng **không thể ngăn chặn hoàn toàn** đòn tấn công của hacker. Vì vậy, lập trình viên game còn cần áp dụng thêm các biện pháp bảo mật ở tầng code, như mã hóa thông tin nhạy cảm, giới hạn truy cập code, v.v.

---

## Phương án mã hóa

### Sau khi Unity đóng gói, global-metadata.dat đi đâu?

`Đường dẫn Android project xuất ra\unityLibrary\src\main\assets\bin\Data\Managed\Metadata\global-metadata.dat`

### Làm sao lắng nghe sự kiện đóng gói của Unity? Làm sao lấy đường dẫn Android project xuất ra?

Kế thừa (extend) interface **`IPostprocessBuildWithReport`**.

Ví dụ:

```csharp
public class MyCustomBuildProcessor : IPostprocessBuildWithReport
{
    int IOrderedCallback.callbackOrder { get { return 0; } }

    void IPostprocessBuildWithReport.OnPostprocessBuild( BuildReport report )
    {
        // In ra đường dẫn Android project sau khi đóng gói
        Debug.Log( report.summary.outputPath );
    }
}
```

### Lấy được global-metadata.dat rồi thì mã hóa thế nào?

Dùng **đặc tính của phép XOR** để mã hóa file nhị phân.
![](./README_RES/xor.gif)

```cpp
std::string Encrypt(std::string content, std::string secretKey)
{
    for (UINT i = 0; i < content.length(); i++)
    {
        content[i] ^= secretKey[i % secretKey.length()];
    }
    return content;
}

std::string Decrypt(std::string data, std::string secretKey)
{
    for (UINT i = 0; i < data.length(); i++)
    {
        data[i] ^= secretKey[i % secretKey.length()];
    }
    return data;
}
```

### Cấu trúc file sau khi mã hóa

```
[ Vùng an toàn 1024 byte ] [ 4 byte: độ dài key (kl) ] [ Mảng key ngẫu nhiên ] [ Vùng dữ liệu đã XOR ]
```

- **Vùng an toàn (safe_size = 1024 byte đầu):** giữ nguyên, KHÔNG mã hóa — vì đây là phần header của metadata (magic number, version...) mà engine cần đọc trước.
- **Mảng key ngẫu nhiên:** gồm `kl` phần tử (kl ngẫu nhiên trong khoảng 130–140), mỗi phần tử là 1 số `uint` ngẫu nhiên lớn.
- **4 byte đầu vùng mã hóa:** 16 bit thấp lưu độ dài key (`kl`), 16 bit cao là số ngẫu nhiên (gây nhiễu).
- **Vùng dữ liệu:** XOR từng khối 4 byte với 1 phần tử key theo chỉ số xoay vòng `index = (i + i/kl) % kl`.

Xem chi tiết code trong file [`Native.cpp`](./Native.cpp) (hàm `encrtypt_file` và `EncryptionCode`).

**Sơ đồ minh họa cách mã hóa**
![](./README_RES/encrypt.jpg)

### Giải mã lúc runtime

Đây là code cần **thêm vào mã nguồn engine Unity** (`MetadataLoader.cpp`) — hàm `PromiseAntiencryption`:
- Đọc `kl` từ 4 byte đầu vùng mã hóa → đọc lại mảng key đã lưu trong file → XOR ngược lại → khôi phục metadata gốc trong bộ nhớ.
- Vì XOR có tính đối xứng (`a ^ b ^ b = a`), giải mã dùng đúng mảng key đã lưu.

![](./README_RES/decrtypt1.jpg)
![](./README_RES/decrtypt2.jpg)

Chi tiết mã nguồn `MetadataLoader.cpp` hoàn chỉnh xem trong [README.md](./README.md).

---

## Kỹ thuật nâng cao — chỉ giải mã đúng project được mã hóa

Nếu ta chỉnh sửa trực tiếp mã nguồn engine cài trên máy, thì **những project không được mã hóa cũng sẽ bị giải mã** → các project bình thường sẽ chạy crash.

**Cách xử lý:** Mỗi lần đóng gói, Unity copy một bản mã nguồn IL2CPP vào `\unityLibrary\src\main\Il2CppOutputProject\`. Vì vậy ta chỉ cần **thay thế (copy đè) file `MetadataLoader` đã chỉnh sửa** vào thư mục project *sau khi đóng gói* là được — thao tác này do hàm `OverrideLoader` trong [`Native.cpp`](./Native.cpp) đảm nhiệm.

> Lưu ý: mã nguồn IL2CPP khác nhau giữa các phiên bản Unity, nên code có kiểm tra version engine để tránh ghi đè sai gây crash. Bản này mặc định nhắm **Unity 2022.3.58f1** (xem mục bên dưới).

---

## Dùng cho Unity 2022.3.58f1

Bản gốc chỉ hỗ trợ Unity 2021.3.22f1. Repo này đã được điều chỉnh để chạy trên **Unity 2022.3.58f1**:

1. **Kiểm tra version trong `Native.cpp`** đã đổi từ `"2021.3.22f1"` sang `"2022.3.58f1"`. Offset `0x12` và độ dài `11` byte giữ nguyên vì hai chuỗi cùng dài 11 ký tự.
   - Nếu muốn dùng cho **mọi patch 2022.3.x**, sửa dòng kiểm tra thành so 6 byte đầu:
     `File::Extract(..., 0x12, 6) != "2022.3"`.
2. **3 file engine đã chuẩn bị sẵn** trong thư mục [`loader_2022.3.58f1/`](./loader_2022.3.58f1):
   - `vm_MetadataLoader.cpp` — đã ghép hàm `PromiseAntiencryption` + hook giải mã (dựa trên baseline 2022.3.58f1).
   - `utils_MemoryMappedFile.cpp` và `utils_MemoryMappedFile.h` — bản **stock** của 2022.3.58f1 (không sửa gì; giống hệt bản 2021.3 nên chỉ copy đè đúng phiên bản engine).

> **Đối chiếu:** `MetadataLoader.cpp` của 2022.3.58f1 gần như giống hệt bản 2021.3.22f1, và `MemoryMappedFile.cpp/.h` thì **giống byte-for-byte** giữa hai bản — nên việc port sang 2022.3 rất nhỏ, chỉ nằm ở `MetadataLoader.cpp`.

### Cách áp dụng
1. Build lại DLL `EasyObfuscation` từ `Il2cppEncrtypt.sln` (Release x64) và thay vào `Assets/EasyObfuscation/Editor/`.
2. Copy 3 file trong `loader_2022.3.58f1/` vào `Assets/EasyObfuscation/Editor/local/` (đè lên bản cũ), giữ đúng tên: `vm_MetadataLoader.cpp`, `utils_MemoryMappedFile.cpp`, `utils_MemoryMappedFile.h`.
3. Build Android project bằng Unity 2022.3.58f1 như bình thường. Hook `OverrideLoader` + `EncryptionCode` sẽ tự chạy sau build.

> Nếu bạn dùng một patch 2022.3 khác (VD 2022.3.22f1): lấy `MetadataLoader.cpp` / `MemoryMappedFile.cpp/.h` gốc từ `Unity\Editor\Data\il2cpp\libil2cpp\` của bản đó, áp lại cùng phần sửa trong `vm_MetadataLoader.cpp`, và đổi chuỗi version tương ứng (hoặc dùng cách so 6 byte prefix ở trên).

---

## Cấu trúc dự án & giải thích các file

Dự án được build thành một **DLL Windows** (dùng trong Unity Editor lúc đóng gói game), export ra 3 hàm C.

| File | Mục đích |
|------|----------|
| **`Native.h`** | Khai báo 3 hàm export DLL (`OverrideLoader`, `EncryptionCode`, `SetDisplayLog`) và kiểu callback log. |
| **`Native.cpp`** | Phần lõi — chứa toàn bộ logic mã hóa file và thay thế mã nguồn engine. |
| **`File.hpp`** | Tiện ích đọc file nhị phân: `ReadBytes`, `Extract` (đọc một đoạn byte), `Contain` (kiểm tra chuỗi có trong file). |
| **`dllmain.cpp`** | Entry point chuẩn của DLL Windows. |
| **`pch.h` / `framework.h` / `pch.cpp`** | Precompiled header, include `windows.h`, tắt cảnh báo CRT. |
| **`Il2cppEncrtypt.sln` / `.vcxproj*`** | File project/solution Visual Studio để build DLL. |
| **`plugins/EasyObfuscation.unitypackage`** | Package cài vào Unity, chứa DLL này + script Editor tự động gọi lúc build. |

### 3 hàm export của DLL

| Hàm | Chức năng |
|-----|-----------|
| `SetDisplayLog(callback)` | Đăng ký callback để in log ra Unity Console. |
| `OverrideLoader(path)` | Copy đè các file engine đã chỉnh sửa (`MetadataLoader.cpp`, `MemoryMappedFile.*`) vào Android project để biết cách **giải mã** lúc runtime. |
| `EncryptionCode(path)` | **Mã hóa** file `global-metadata.dat` trong Android project. |

---

## Luồng sử dụng tổng thể

```
Unity build Android
      ↓
IPostprocessBuildWithReport (script C# lấy đường dẫn output)
      ↓
Gọi DLL:
  OverrideLoader(path)   → thay mã nguồn engine để biết cách GIẢI MÃ lúc chạy
  EncryptionCode(path)   → MÃ HÓA file global-metadata.dat
      ↓
APK build ra: file metadata đã bị mã hóa, engine tự giải mã trong RAM lúc chạy
      ↓
Il2CppDumper mở file → thấy dữ liệu rác → không dump được code ✅
```

---

## Đánh giá & lưu ý bảo mật

**Điểm mạnh:** đơn giản, nhẹ, gần như không ảnh hưởng hiệu năng runtime; ý tưởng thay mã nguồn engine theo từng lần build rất hay.

**Điểm yếu:**
- **Key nằm ngay trong file** → người phân tích có kinh nghiệm có thể tự viết script giải mã (đọc `kl`, đọc mảng key, XOR ngược) mà không cần engine.
- XOR cipher yếu, chỉ chống được công cụ tự động (Il2CppDumper) chứ không chống được phân tích thủ công hoặc dump memory lúc runtime.
- Phụ thuộc **đúng một phiên bản Unity** (2021.3.22f1).

Đây là kỹ thuật **anti-tamper / obfuscation cơ bản** (gia cố APK), mục đích làm khó chứ không phải bảo mật tuyệt đối.

---

#### Cảm ơn đã theo dõi! Go! Hành động ngay thôi!
![](./README_RES/go.gif)
