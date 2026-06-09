#include "registry.hpp"

namespace j4va {

Result<DWORD> Registry::getDword(HKEY root, const char* subKey,
                                  const char* valueName, DWORD def) {
    HKEY hKey;
    if (RegOpenKeyExA(root, subKey, 0, KEY_READ, &hKey) != ERROR_SUCCESS)
        return Result<DWORD>::err(ERROR_FILE_NOT_FOUND,
            std::string("Registry key not found: ") + subKey);

    DWORD val = def;
    DWORD size = sizeof(val);
    DWORD ret = RegQueryValueExA(hKey, valueName, nullptr, nullptr,
                                 reinterpret_cast<BYTE*>(&val), &size);
    RegCloseKey(hKey);

    if (ret != ERROR_SUCCESS)
        return Result<DWORD>::err(ret, std::string("Failed to read: ") + valueName);
    return Result<DWORD>::ok(val);
}

Result<void> Registry::setDword(HKEY root, const char* subKey,
                                 const char* valueName, DWORD val) {
    HKEY hKey;
    if (RegCreateKeyExA(root, subKey, 0, nullptr, 0, KEY_WRITE, nullptr,
                        &hKey, nullptr) != ERROR_SUCCESS)
        return Result<void>::err(Error::lastWin32(
            std::string("Failed to open/create key: ") + subKey));

    bool ok = RegSetValueExA(hKey, valueName, 0, REG_DWORD,
                             reinterpret_cast<const BYTE*>(&val),
                             sizeof(val)) == ERROR_SUCCESS;
    RegCloseKey(hKey);

    if (!ok)
        return Result<void>::err(Error::lastWin32(
            std::string("Failed to write: ") + valueName));
    return Result<void>::ok();
}

Result<void> Registry::deleteValue(HKEY root, const char* subKey,
                                    const char* valueName) {
    HKEY hKey;
    if (RegOpenKeyExA(root, subKey, 0, KEY_WRITE, &hKey) != ERROR_SUCCESS)
        return Result<void>::err(Error::lastWin32(
            std::string("Failed to open key for delete: ") + subKey));

    LSTATUS ret = RegDeleteValueA(hKey, valueName);
    RegCloseKey(hKey);

    if (ret != ERROR_SUCCESS)
        return Result<void>::err(static_cast<DWORD>(ret),
            std::string("Failed to delete: ") + valueName);
    return Result<void>::ok();
}

DWORD Registry::getDwordOr(HKEY root, const char* subKey,
                            const char* valueName, DWORD def) {
    return getDword(root, subKey, valueName, def).valueOr(def);
}

} // namespace j4va
