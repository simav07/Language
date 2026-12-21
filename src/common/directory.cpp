#include <filesystem>

int CreateDir(const char * path) {
    std::error_code error;
    std::filesystem::create_directories(path, error);
    if (error) return -1;

    return 0;
}