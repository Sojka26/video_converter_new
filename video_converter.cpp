
#include <iostream>
#include <filesystem>
#include <string>
#include <thread>
#include <chrono>
#include <regex>
#include <Windows.h>

namespace fs = std::filesystem;

// Pomocná funkce na získání času v sekundách pomocí ffprobe
int get_video_duration_seconds(const std::string& input_file) {
    std::string command = "ffprobe -v error -show_entries format=duration -of default=noprint_wrappers=1:nokey=1 \"" + input_file + "\"";
    FILE* pipe = _popen(command.c_str(), "r");
    if (!pipe) return 0;
    char buffer[128];
    std::string result;
    while (fgets(buffer, sizeof buffer, pipe) != nullptr) {
        result += buffer;
    }
    _pclose(pipe);
    try {
        return static_cast<int>(std::stod(result));
    } catch (...) {
        return 0;
    }
}

// Hlavní funkce pro konverzi s průběhem
void convert_with_progress(const std::string& input_file) {
    std::string output_file = input_file.substr(0, input_file.find_last_of(".")) + ".mkv";
    if (fs::exists(output_file)) {
        std::cout << "⏭️ Already converted: " << output_file << "\n";
        return;
    }

    int total_duration = get_video_duration_seconds(input_file);
    if (total_duration == 0) {
        std::cerr << "❌ Failed to get duration.\n";
        return;
    }

    std::string command = "ffmpeg -y -i \"" + input_file + "\" -c:v libx264 -preset ultrafast \"" + output_file + "\" 2>&1";

    FILE* pipe = _popen(command.c_str(), "r");
    if (!pipe) {
        std::cerr << "❌ Failed to start ffmpeg.\n";
        return;
    }

    char buffer[1024];
    std::smatch match;
    std::regex time_regex("time=([0-9:.]+)");
    std::string current_line;

    while (fgets(buffer, sizeof(buffer), pipe)) {
        current_line = buffer;
        if (std::regex_search(current_line, match, time_regex)) {
            std::string time_str = match[1];
            int h, m;
            float s;
            if (sscanf(time_str.c_str(), "%d:%d:%f", &h, &m, &s) == 3) {
                int current_seconds = static_cast<int>(h * 3600 + m * 60 + s);
                int percent = static_cast<int>((double)current_seconds / total_duration * 100);
                std::cout << "⏳ " << percent << "% hotovo\r" << std::flush;
            }
        }
    }

    _pclose(pipe);
    std::cout << "\n✅ Hotovo: " << output_file << "\n";

    // 🗑️ Smaž původní AVI soubor po úspěšné konverzi
    try {
        fs::remove(input_file);
        std::cout << "🗑️ Smazán původní soubor: " << input_file << "\n";
    } catch (const std::exception& e) {
        std::cerr << "⚠️ Nepodařilo se smazat soubor: " << input_file << "\n";
    }
}

int main() {
    std::string path;
    std::cout << "📁 Zadej cestu ke složce s AVI soubory: ";
    std::getline(std::cin, path);

    if (!fs::exists(path)) {
        std::cerr << "❌ Složka neexistuje!\n";
        return 1;
    }

    for (const auto& entry : fs::recursive_directory_iterator(path)) {
        if (entry.path().extension() == ".avi") {
            convert_with_progress(entry.path().string());
        }
    }

    return 0;
}

