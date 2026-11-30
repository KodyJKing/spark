#include "CreateFileHook.hpp"
#include "engine/map/spark/static_tag_injection/configured_injection.hpp"
#include "utils/Utils.hpp"
#include "utils/UnloadLock.hpp"
#include "MinHook.h"
#include <Windows.h>
#include <array>
#include <atomic>
#include <condition_variable>
#include <cstring>
#include <iostream>
#include <memory>
#include <mutex>
#include <set>
#include <stdexcept>
#include <vector>

namespace Spark::TagInjection {
    namespace {
        using CreateFile = HANDLE(*)(LPCSTR, uint32_t);
        using LoadLibrary = HMODULE(WINAPI*)(LPCWSTR, HANDLE, DWORD);
        using ReleaseLibrary = BOOL(WINAPI*)(HMODULE);
        struct FileHook {
            const char* name;
            uintptr_t offset;
            std::vector<uint8_t> prefix;
            CreateFile original;
        };
        // haloCreateFile and haloCreateFileW share a signature; W additionally creates missing directories.
        std::array<FileHook, 2> fileHooks{{
            {"haloCreateFile", 0xCCFB0, {0x48, 0x83, 0xEC, 0x48, 0x8B, 0xC2}, nullptr},
            {"haloCreateFileW", 0xCCA20, {0x40, 0x55, 0x57, 0x41, 0x54, 0x41, 0x56, 0x41, 0x57}, nullptr},
        }};
        LoadLibrary originalLoadLibrary = nullptr;
        ReleaseLibrary originalFreeLibrary = nullptr;
        HMODULE hookedModule = nullptr;
        void* loadTarget = nullptr;
        void* freeTarget = nullptr;
        std::shared_ptr<Engine::Map::Spark::ConfiguredInjection> injection;
        std::recursive_mutex stateMutex;
        std::atomic<uint32_t> activeCreates = 0;
        std::condition_variable_any createsFinished;
        std::mutex notificationMutex;
        std::set<std::string> notifications;
        std::atomic<bool> installed = false;

        void report(const std::string& error) {
            std::cout << "[TagInjection] " << error << '\n';
            {
                std::lock_guard lock(notificationMutex);
                if (!notifications.insert(error).second) return;
            }
            const auto message = error + "\n\nThe original map will be used where possible. "
                "Content may be missing and the mod may be unstable.";
            MessageBoxA(nullptr, message.c_str(), "Spark - Tag injection failed", MB_OK | MB_ICONWARNING);
        }

        void check(MH_STATUS status, const char* operation) {
            if (status != MH_OK)
                throw std::runtime_error(std::string(operation) + ": " + MH_StatusToString(status));
        }

        template <size_t Index>
        HANDLE detourCreateFile(LPCSTR filePath, uint32_t flags) {
            UnloadLock unload;

            std::cout << "[TagInjection] Attempting to open file: " << (filePath ? filePath : "<null>") << '\n';
            
            struct ActiveCall {
                ActiveCall() { ++activeCreates; }
                ~ActiveCall() {
                    std::lock_guard lock(stateMutex);
                    --activeCreates;
                    createsFinished.notify_all();
                }
            } active;
            // Keep the trampoline alive until this call finishes; FreeLibrary waits in detach().
            std::unique_lock lock(stateMutex);
            const auto original = fileHooks[Index].original;
            const auto service = injection;
            try {
                if (filePath && service) {
                    if (auto prepared = service->prepare(filePath, flags)) {
                        for (const auto& warning : prepared->warnings)
                            std::cout << "[TagInjection] " << warning << '\n';
                        const auto path = prepared->path.string();
                        auto handle = original(path.c_str(), flags);
                        if (handle) {
                            std::cout << "[TagInjection] " << filePath << " -> " << path << '\n';
                            return handle;
                        }
                        throw std::runtime_error("Cannot open injected cache " + path +
                            " (Win32 error " + std::to_string(GetLastError()) + ")");
                    }
                }
            } catch (const std::exception& error) {
                report(std::string("While opening ") + (filePath ? filePath : "<null>") + ": " + error.what());
            }
            return original(filePath, flags);
        }

        template <size_t Index>
        void attachHook(HMODULE module, std::vector<void*>& created) {
            auto& hook = fileHooks[Index];
            auto target = reinterpret_cast<void*>(reinterpret_cast<uintptr_t>(module) + hook.offset);
            if (std::memcmp(target, hook.prefix.data(), hook.prefix.size()) != 0)
                throw std::runtime_error(std::string(hook.name) + " signature mismatch; this halo1 build is unsupported");
            check(MH_CreateHook(target, reinterpret_cast<void*>(&detourCreateFile<Index>),
                reinterpret_cast<void**>(&hook.original)), (std::string("Create ") + hook.name + " hook").c_str());
            created.push_back(target);
            check(MH_EnableHook(target), (std::string("Enable ") + hook.name + " hook").c_str());
        }

        // Called after LoadLibraryExW returns, never while executing a DLL notification.
        void attach(HMODULE module) {
            std::lock_guard lock(stateMutex);
            if (!installed || !module || hookedModule == module) return;
            if (hookedModule) throw std::runtime_error("Previous halo1 file hook was not detached");
            std::vector<void*> created;
            try {
                attachHook<0>(module, created);
                attachHook<1>(module, created);
            } catch (...) {
                for (auto target : created) {
                    MH_DisableHook(target);
                    MH_RemoveHook(target);
                }
                for (auto& hook : fileHooks) hook.original = nullptr;
                throw;
            }
            hookedModule = module;
        }

        void detach() {
            std::unique_lock lock(stateMutex);
            if (!hookedModule) return;
            std::vector<void*> targets;
            for (auto& hook : fileHooks) {
                auto target = reinterpret_cast<void*>(reinterpret_cast<uintptr_t>(hookedModule) + hook.offset);
                check(MH_DisableHook(target), (std::string("Disable ") + hook.name + " hook").c_str());
                targets.push_back(target);
            }
            createsFinished.wait(lock, [] { return activeCreates.load() == 0; });
            for (size_t i = 0; i < targets.size(); ++i)
                check(MH_RemoveHook(targets[i]), (std::string("Remove ") + fileHooks[i].name + " hook").c_str());
            hookedModule = nullptr;
            for (auto& hook : fileHooks) hook.original = nullptr;
        }

        HMODULE WINAPI detourLoadLibrary(LPCWSTR path, HANDLE file, DWORD flags) {
            UnloadLock unload;
            auto module = originalLoadLibrary(path, file, flags);
            const auto error = GetLastError();
            if (module && !(flags & (LOAD_LIBRARY_AS_DATAFILE | LOAD_LIBRARY_AS_DATAFILE_EXCLUSIVE |
                LOAD_LIBRARY_AS_IMAGE_RESOURCE | DONT_RESOLVE_DLL_REFERENCES))) {
                if (GetModuleHandleW(L"halo1.dll") == module) {
                    try { attach(module); }
                    catch (const std::exception& e) { report(e.what()); }
                }
            }
            SetLastError(error);
            return module;
        }

        BOOL WINAPI detourFreeLibrary(HMODULE module) {
            UnloadLock unload;
            bool halo = false;
            {
                std::lock_guard lock(stateMutex);
                halo = hookedModule && hookedModule == module;
            }
            if (halo) {
                try { detach(); }
                catch (const std::exception& e) { report(e.what()); }
            }
            auto result = originalFreeLibrary(module);
            const auto error = GetLastError();
            if (halo) {
                try { attach(GetModuleHandleW(L"halo1.dll")); }
                catch (const std::exception& e) { report(e.what()); }
            }
            SetLastError(error);
            return result;
        }
    }

    void installCreateFileHook() {
        if (installed) return;
        injection = std::make_shared<Engine::Map::Spark::ConfiguredInjection>(
            Utils::getHalo1Directory() / "maps", Utils::getModsDirectory().parent_path() / "tags",
            Utils::getTagSchemaPath());
        auto kernel = GetModuleHandleW(L"kernel32.dll");
        loadTarget = reinterpret_cast<void*>(GetProcAddress(kernel, "LoadLibraryExW"));
        freeTarget = reinterpret_cast<void*>(GetProcAddress(kernel, "FreeLibrary"));
        if (!loadTarget || !freeTarget) throw std::runtime_error("Cannot resolve library lifecycle functions");
        check(MH_CreateHook(loadTarget, reinterpret_cast<void*>(&detourLoadLibrary),
            reinterpret_cast<void**>(&originalLoadLibrary)), "Create LoadLibraryExW observer");
        try {
            check(MH_CreateHook(freeTarget, reinterpret_cast<void*>(&detourFreeLibrary),
                reinterpret_cast<void**>(&originalFreeLibrary)), "Create FreeLibrary observer");
            installed = true;
            check(MH_EnableHook(loadTarget), "Enable LoadLibraryExW observer");
            check(MH_EnableHook(freeTarget), "Enable FreeLibrary observer");
            attach(GetModuleHandleW(L"halo1.dll"));
        } catch (const std::exception&) {
            uninstallCreateFileHook();
            throw;
        }
    }

    void uninstallCreateFileHook() {
        installed = false;
        for (auto target : {loadTarget, freeTarget}) {
            if (!target) continue;
            auto status = MH_DisableHook(target);
            if (status != MH_OK && status != MH_ERROR_DISABLED && status != MH_ERROR_NOT_CREATED)
                std::cerr << "[TagInjection] Disable observer: " << MH_StatusToString(status) << '\n';
        }
        try { detach(); }
        catch (const std::exception& e) { std::cerr << "[TagInjection] " << e.what() << '\n'; }
        waitForSafeUnload();
        for (auto target : {loadTarget, freeTarget}) {
            if (!target) continue;
            auto status = MH_RemoveHook(target);
            if (status != MH_OK && status != MH_ERROR_NOT_CREATED)
                std::cerr << "[TagInjection] Remove observer: " << MH_StatusToString(status) << '\n';
        }
        loadTarget = freeTarget = nullptr;
        injection.reset();
        notifications.clear();
    }
}
