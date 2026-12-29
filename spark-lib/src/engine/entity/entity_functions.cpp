#include "entity_functions.hpp"
#include "entity_list.hpp"

#include "memory/Memory.hpp"
#include "types.hpp"

namespace Engine {

    Tag* Entity::tag() { return Engine::getTag( tagID ); }
    char* Entity::getTagResourcePath() {
        auto pTag = tag();
        if ( !pTag ) return nullptr;
        return pTag->getResourcePath();
    };
    bool Entity::fromResourcePath( const char* str ) {
        auto resourcePath = getTagResourcePath();
        return resourcePath && strncmp( resourcePath, str, 1024 ) == 0;
    }
    bool Entity::resourcePathContains(const char* str) {
        auto resourcePath = getTagResourcePath();
        return resourcePath && strstr(resourcePath, str) != nullptr;
    }
    bool Entity::resourcePathStartsWith(const char* str) {
        auto resourcePath = getTagResourcePath();
        return resourcePath && strncmp(resourcePath, str, strlen(str)) == 0;
    }

    std::vector<QuatTransform> Entity::copyBoneTransforms() {
        std::vector<QuatTransform> result;
        auto boneCount = this->bones.count();
        if ( !boneCount ) return result;
        auto bones = this->getBoneTransforms();
        for ( uint16_t i = 0; i < boneCount; i++ )
            result.push_back( bones[i] );
        return result;
    }

    uint16_t Entity::getBspPermutation(uint16_t index) {
        if (index >= 1024) return 0;
        auto ptr = (uintptr_t)this + 0x13c + index;
        auto value = Memory::safeRead<uint8_t>(ptr).value_or(0);
        return value;
    }

    bool isReloading( Entity* entity ) { return entity->weaponAnim == 0x05; }
    bool isDoingMelee( Entity* entity ) { return entity->weaponAnim == 0x07; }

    bool isTransport( Entity* entity ) {
        return
            entity->fromResourcePath( "vehicles\\pelican\\pelican" ) ||
            entity->fromResourcePath( "vehicles\\c_dropship\\c_dropship" );
    }

    bool isRidingTransport( Entity* entity ) {
        if ( !entity )
            return false;
        auto vehicleRec = getEntityRecord( entity->parentHandle );
        if ( !vehicleRec )
            return false;
        auto vehicle = getEntityPointer( vehicleRec );
        return isTransport( vehicle );
    }

    uint16_t boneCount(void* anim) {
        // Todo: Create a type for anim.
        return Memory::safeRead<uint16_t>( (uintptr_t) anim + 0x2c ).value_or( 0 );
    }
    
    bool entityValid( Entity* entity ) {
        return entity && entity->tagID != NULL_HANDLE;
    }

    bool entityValid( uint32_t entityHandle ) {
        auto entity = getEntityPointer( entityHandle );
        if (!entity) return false;
        return entityValid( entity );
    }

    bool entityHandleStale( uint32_t entityHandle ) {
        return entityHandleFromIndex( entityHandle & 0xFFFF ) != entityHandle;
    }

}
