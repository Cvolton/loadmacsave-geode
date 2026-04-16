#include <Geode/Geode.hpp>
#include "tiny-aes-c/aes.hpp" // IWYU pragma: keep

using namespace geode::prelude;

void decryptSave(const std::filesystem::path& filepath) {
    log::info("Decrypting save file: {}", filepath);

    auto file = file::readBinary(filepath);
    if(!file) return;

    auto buffer = std::move(file.unwrap());


    const std::array<uint8_t, 32> key = {0x69, 0x70, 0x75, 0x39, 0x54, 0x55, 0x76, 0x35, 0x34, 0x79, 0x76, 0x5d, 0x69, 0x73, 0x46, 0x4d,
                           0x68, 0x35, 0x40, 0x3b, 0x74, 0x2e, 0x35, 0x77, 0x33, 0x34, 0x45, 0x32, 0x52, 0x79, 0x40, 0x7b};

    struct AES_ctx ctx;
    AES_init_ctx(&ctx, key.data());
    
    for (size_t i = 0; i + 16 <= buffer.size(); i += 16) {
        AES_ECB_decrypt(&ctx, buffer.data() + i);
    }

    if (!buffer.empty()) {
        uint8_t padding = buffer.back();
        if (padding > 0 && padding <= 16 && buffer.size() >= padding) {
            bool isValid = true;
            for (size_t i = 1; i <= padding; ++i) {
                if (buffer[buffer.size() - i] != padding) {
                    isValid = false;
                    break;
                }
            }

            if (isValid) {
                buffer.resize(buffer.size() - padding);
            }
        }
    }

    if(buffer.size() >= 5 && std::memcmp(buffer.data(), "<?xml", 5) == 0) {
        std::error_code ec;
        std::filesystem::copy(filepath, filepath.string() + ".mac_bak", std::filesystem::copy_options::overwrite_existing, ec);
        if(file::writeBinary(filepath, buffer)) {
            log::info("Decrypted save file: {}", filepath);
        }
        else {
            log::error("Failed to write decrypted save file: {}", filepath);
        }
    }
    else {
        log::error("Failed to decrypt save file: {}", filepath);
    }
}

#include <Geode/modify/GManager.hpp>
class $modify(GManager) {
    void loadDataFromFile(gd::string const& filename) {
        log::info("Loading file: {}", filename);
        auto filepath = dirs::getSaveDir() / filename;
        if (std::filesystem::exists(filepath)) {
            //read first 4 bytes to check if it's encrypted
            std::ifstream file(filepath, std::ios::binary);
            if (file) {
                char magic[5] = {0};
                file.read(magic, 5);
                file.close();
                if (std::memcmp(magic, "<?xml", 5) != 0 && std::memcmp(magic, "C?xBJ", 5) != 0) {
                    decryptSave(filepath);
                }
            }
        }

        GManager::loadDataFromFile(filename);
    }
};