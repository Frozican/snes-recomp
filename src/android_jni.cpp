#include "snes/game_profile.hpp"
#include "snes/header.hpp"
#include "snes/rom_image.hpp"
#include <jni.h>
#include <exception>
#include <iomanip>
#include <sstream>
#include <string>

extern "C" JNIEXPORT jstring JNICALL
Java_dev_frozican_snesrecomp_MainActivity_inspectRomNative(JNIEnv* env, jobject, jstring path) {
    const char* raw = env->GetStringUTFChars(path, nullptr);
    if (!raw) return env->NewStringUTF("Could not read selected file path.");
    const std::string file_path(raw);
    env->ReleaseStringUTFChars(path, raw);
    try {
        const auto rom = snes::RomImage::load(file_path);
        const auto h = snes::inspect_header(rom);
        std::ostringstream out;
        out << "ROM inspection complete\n\nTitle: " << h.title
            << "\nFile size: " << rom.size() << " bytes"
            << "\nMapping candidate: " << snes::mapping_name(h.mapping)
            << "\nHeader confidence: " << h.confidence_score << " / 13"
            << "\nReset vector: $" << std::hex << h.reset_vector
            << "\nChecksum/complement: $" << h.checksum << " / $" << h.checksum_complement
            << "\nChecksum pair: " << (h.checksum_complement_valid ? "valid" : "invalid");
        if (const auto* p = snes::identify_game_profile(h, rom.size()))
            out << "\n\nProfile candidate: " << p->title << "\nProfile ID: " << p->id;
        out << "\n\nThis is an inspector preview. It does NOT run or recompile games yet.";
        return env->NewStringUTF(out.str().c_str());
    } catch (const std::exception& ex) {
        return env->NewStringUTF((std::string("Inspection failed: ") + ex.what()).c_str());
    }
}
