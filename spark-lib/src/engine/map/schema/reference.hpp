#pragma once

#include "engine/map/map_file.hpp"
#include "schema.hpp"
#include "spark/SparkAPI.h"

#include <vector>
#include <string>

namespace Engine::Map {

    struct Context {
        MapFile* mapFile;
        Schema* schema;
    };

    struct FieldRef;

    struct StructureRef {
        Context* context;
        StructureNode* node;
        void* address;

        SPARK_API FieldRef getFieldRef(const char* name);
        SPARK_API std::vector<FieldRef> getFieldRefs(); // Potential ABI issue!

        SPARK_API bool valid() const;

        SPARK_API bool allocated() const;

        SPARK_API void createFieldAt(void* address, Type type = Type::U32);
        SPARK_API void insertField(Id id);
    };

    struct FieldRef {
        Context* context;
        FieldNode* node;
        void* address;
        StructureRef parent;

        SPARK_API bool valid() const;
        SPARK_API void deleteField();

        SPARK_API std::string readAsString();
        SPARK_API void writeFromString(const std::string& value); // Potential ABI issue!
        SPARK_API size_t size();
        
        SPARK_API bool createStructure(size_t size = 0x100);
        SPARK_API StructureNode* getReferencedType();

        SPARK_API void* derefDataPointer();

        SPARK_API BlockPointer* getBlockPointer();
        SPARK_API StructureRef getBlockElement(size_t index);

        SPARK_API size_t getBlockElementCount();

        SPARK_API StructureRef getStructure();

        // TagReference accessors
        SPARK_API uint32_t getTagGroupId();
        SPARK_API const char* getTagPath();

        SPARK_API bool is(Type type);
    };

    SPARK_API StructureRef getTagStructure(Context* context, Tag* tag);
    SPARK_API StructureRef getTagStructure(Context* context, uint32_t groupId, const char* path);
    SPARK_API StructureRef getTagStructure(Tag* tag);
    SPARK_API StructureRef getTagStructure(uint32_t groupId, const char* path);
    SPARK_API StructureRef getTagStructure(const char* groupId, const char* path);

}
