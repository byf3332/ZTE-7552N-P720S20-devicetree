#include <cstring>
#include <dlfcn.h>

int main(int argc, char** argv) {
    if (argc != 3) {
        return 2;
    }

    static const char* const allowed_properties[] = {
        "ro.build.version.release",
        "ro.build.version.release_or_codename",
        "ro.build.version.sdk",
        "ro.build.version.security_patch",
        "ro.vendor.build.security_patch",
    };

    bool allowed = false;
    for (const char* property : allowed_properties) {
        if (std::strcmp(argv[1], property) == 0) {
            allowed = true;
            break;
        }
    }
    if (!allowed) {
        return 2;
    }

    // libresetprop is already included in the recovery ramdisk for TWRP's
    // crypto path. Resolve its exported C++ API dynamically so this recovery
    // binary doesn't require a Soong recovery variant of that library.
    void* library = dlopen("/system/lib64/libresetprop.so", RTLD_NOW);
    if (library == nullptr) {
        return 1;
    }

    using SetProperty = int (*)(const char*, const char*, bool);
    auto set_property = reinterpret_cast<SetProperty>(
        dlsym(library, "_Z7setpropPKcS0_b"));
    if (set_property == nullptr) {
        dlclose(library);
        return 1;
    }

    // Bypass property_service so recovery can update the read-only properties
    // before the Trusty KeyMint HAL is started.
    const int result = set_property(argv[1], argv[2], false);
    dlclose(library);
    return result;
}
