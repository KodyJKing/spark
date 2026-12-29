#pragma once
#include <span>
#include <string>
#include <vector>

namespace Hash {
    std::string hash(std::span<const uint8_t> bytes);

    class Digest {
        public:
        void appendBytes(std::span<const uint8_t> bytes) {
            data.insert(data.end(), bytes.begin(), bytes.end());
        }
        template<typename T>
        void append(const T& value) {
            appendBytes(std::span<const uint8_t>(reinterpret_cast<const uint8_t*>(&value), sizeof(value)));
        }
        std::string digest() const {
            return Hash::hash(data);
        }
        private:
        std::vector<uint8_t> data;
    };

}
