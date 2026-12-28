#include "entity_engine_functions.hpp"
#include "engine/common.hpp"

namespace Engine {

    void entitiesAttach(uint32_t parentHandle, const char* parentBone, uint32_t childHandle, const char* childBone) {
        auto halo1 = Engine::dllBase();
        using Function = void(__fastcall*)(uint32_t, const char*, uint32_t, const char*);
        auto function = reinterpret_cast<Function>(halo1 + 0xB3BFB0);
        function(parentHandle, parentBone, childHandle, childBone);
    }

    void entitiesDetach(uint32_t parentHandle, uint32_t childHandle) {
        auto halo1 = Engine::dllBase();
        using Function = void(__fastcall*)(uint32_t, uint32_t);
        auto function = reinterpret_cast<Function>(halo1 + 0xB3C03C);
        function(parentHandle, childHandle);
    }
    
    void objectCreateAnew(uint32_t entityHandle) {
        auto halo1 = Engine::dllBase();
        using Function = void(__fastcall*)(uint32_t);
        auto function = reinterpret_cast<Function>(halo1 + 0xC5798C);
        function(entityHandle);
    }

    void killEntity(uint32_t entityHandle) {
        auto halo1 = Engine::dllBase();
        using Function = void(__fastcall*)(uint32_t);
        auto function = reinterpret_cast<Function>(halo1 + 0xB367C4);
        function(entityHandle);
    }

}
