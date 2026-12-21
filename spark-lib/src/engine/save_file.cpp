#include "save_file.hpp"
#include "common.hpp"
#include "utils/Hash.hpp"
#include "utils/Debugging.hpp"
#include "engine/entity/index.hpp"
#include <span>

namespace Engine {
    
    std::string getSaveGameID() {
        auto digest = Hash::Digest{};

        // Debugging::debug();
        
        Engine::MapHeader* header = Engine::getMapHeader();
        if (!header) return "<<NO_HEADER>>";
        auto headerBytes = std::span<const uint8_t>(reinterpret_cast<const uint8_t*>(header), sizeof(*header));
        digest.appendBytes(headerBytes);
        
        Engine::foreachEntityRecord([&digest](Engine::EntityRecord* rec) {
            if (!rec) return;
            auto entity = rec->entity();

            digest.append(entity->tagID);
            digest.append(entity->ageMilis);
            digest.append(entity->health);
            digest.append(entity->shield);
            digest.append(entity->animFrame);

            Vec3 position = Vec3{
                floorf(entity->pos.x * 10.f),
                floorf(entity->pos.y * 10.f),
                floorf(entity->pos.z * 10.f)
            };
            digest.append(position);
        });
        
        return digest.digest();
    }

    const char* getSavesDirectory() {
        auto halo1 = Engine::dllBase();
        return reinterpret_cast<const char*>(halo1 + 0x2EA800D);
    }

}
