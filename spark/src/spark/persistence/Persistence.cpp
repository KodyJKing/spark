#include "Persistence.hpp"

#include <map>
#include <string>
#include <vector>
#include <cstdio>

#include "engine/save_file.hpp"

namespace Spark::Persistence {

    static bool hasLoaded = false;

    static std::map<std::string, std::vector<uint8_t>> buffers;

    std::string getSaveFilePath() {
        const char* savesDir = Engine::getSavesDirectory();
        return std::string(savesDir) + "/spark.dat";
    }

    void zeroBuffers() {
        // Zero out each buffer
        for (auto& [name, buffer] : buffers) {
            std::fill(buffer.begin(), buffer.end(), 0);
        }
    }

    void save(const char * saveIdentifier) {
        std::string filePath = getSaveFilePath();
        FILE* file = std::fopen(filePath.c_str(), "wb");
        if (!file) {
            std::fprintf(stderr, "Error: Failed to open file '%s' for saving.\n", filePath.c_str());
            return;
        }

        // Write the save identifier to the file first.
        uint64_t saveIdentifierLength = static_cast<uint64_t>(std::strlen(saveIdentifier));
        std::fwrite(&saveIdentifierLength, sizeof(saveIdentifierLength), 1, file);
        std::fwrite(saveIdentifier, 1, saveIdentifierLength, file);
        
        for (const auto& [name, buffer] : buffers) {
            uint64_t nameLength = static_cast<uint64_t>(name.size());
            uint64_t bufferSize = static_cast<uint64_t>(buffer.size());

            std::fwrite(&nameLength, sizeof(nameLength), 1, file);
            std::fwrite(name.data(), 1, nameLength, file);
            std::fwrite(&bufferSize, sizeof(bufferSize), 1, file);
            std::fwrite(buffer.data(), 1, bufferSize, file);
        }

        std::fclose(file);
    }

    void load(const char* expectedSaveIdentifier) {
        std::string filePath = getSaveFilePath();
        FILE* file = std::fopen(filePath.c_str(), "rb");
        if (!file) {
            std::fprintf(stderr, "Error: Failed to open file '%s' for loading.\n", filePath.c_str());
            return;
        }

        // Read and verify the save identifier.
        uint64_t saveIdentifierLength;
        if (std::fread(&saveIdentifierLength, sizeof(saveIdentifierLength), 1, file) != 1) {
            std::fprintf(stderr, "Error: Failed to read save identifier length from file '%s'.\n", filePath.c_str());
            std::fclose(file);
            return;
        }
        std::string saveIdentifier(saveIdentifierLength, '\0');
        if (std::fread(saveIdentifier.data(), 1, saveIdentifierLength, file) != saveIdentifierLength) {
            std::fprintf(stderr, "Error: Failed to read save identifier from file '%s'.\n", filePath.c_str());
            std::fclose(file);
            return;
        }
        if (expectedSaveIdentifier && saveIdentifier != expectedSaveIdentifier) {
            // Save isn't for this checkpoint.
            zeroBuffers();
            std::fclose(file);
            return;
        }

        buffers.clear();
        while (true) {
            uint64_t nameLength;
            if (std::fread(&nameLength, sizeof(nameLength), 1, file) != 1) break;

            std::string name(nameLength, '\0');
            if (std::fread(name.data(), 1, nameLength, file) != nameLength) break;

            uint64_t bufferSize;
            if (std::fread(&bufferSize, sizeof(bufferSize), 1, file) != 1) break;

            std::vector<uint8_t> buffer(bufferSize);
            if (std::fread(buffer.data(), 1, bufferSize, file) != bufferSize) break;

            buffers[name] = std::move(buffer);
        }
        hasLoaded = true;
        std::fclose(file);
    }

    void* getBuffer(const char* name, size_t size) {
        if (!hasLoaded) load(nullptr);
        if (buffers.find(name) == buffers.end()) buffers[name] = std::vector<uint8_t>(size, 0);
        auto& buffer = buffers[name];

        // DO NOT RESIZE THE BUFFER. Buffer must remain stable. Size must be consistent across all calls for the same buffer name.
        //    if (buffer.size() < size) { <- BAD
        //        buffer.resize(size);
        //    }

        if (buffer.size() != size) {
            // Buffer size mismatch. This is an error because the buffer must remain stable.
            // You may choose to handle this differently, e.g., assert or throw an exception.
            std::fprintf(stderr, "Error: Buffer size mismatch for '%s'. Expected %zu, got %zu.\n", name, size, buffer.size());
            return nullptr;
        }
        
        return buffer.data();
    }

    void* getKeyedBuffer(const char* name, uint64_t key, size_t size) {
        std::string fullName = std::string(name) + ":" + std::to_string(key);
        return getBuffer(fullName.c_str(), size);
    }
}
