#pragma once

#include "spark/SparkAPI.h"
#include <cstdint>
#include <Windows.h>

namespace Spark::Persistence {

    SPARK_API void save(const char* saveIdentifier);
    SPARK_API void load(const char* saveIdentifier);
    
    // Returns a pointer to a stable buffer. Buffer survives until Spark unloads.
    SPARK_API void* getBuffer(const char* name, size_t size);

    template<typename T>
    T* getValue(const char* name) {
        return reinterpret_cast<T*>(getBuffer(name, sizeof(T)));
    }
    
    // Returns a pointer to a stable buffer associated with the given key. Buffer survives until Spark unloads.
    SPARK_API void* getKeyedBuffer(const char* name, uint64_t key, size_t size);

    template<typename T>
    T* getKeyedValue(const char* name, uint64_t key) {
        return reinterpret_cast<T*>(getKeyedBuffer(name, key, sizeof(T)));
    }
}
