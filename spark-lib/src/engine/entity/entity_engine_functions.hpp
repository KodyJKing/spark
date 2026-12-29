#pragma once

#include <cstdint>
#include "spark/SparkAPI.h"

namespace Engine {
    SPARK_API void entitiesAttach(uint32_t parentHandle, const char* parentBone, uint32_t childHandle, const char* childBone);
    SPARK_API void entitiesDetach(uint32_t parentHandle, uint32_t childHandle);
    SPARK_API void objectCreateAnew(uint32_t entityHandle);
    SPARK_API void killEntity(uint32_t entityHandle);
}
