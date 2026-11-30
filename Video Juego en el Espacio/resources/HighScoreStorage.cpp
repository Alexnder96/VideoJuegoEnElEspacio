#include "HighScoreStorage.h"
#include "common/Config.h"
#include <filesystem>
#include <fstream>
#include <system_error>

HighScoreStorage::HighScoreStorage(const std::string& filePath)
    : filePath(filePath)
{
}

// Lee un unico numero entero del archivo. Cualquier problema devuelve 0.
int HighScoreStorage::load() const
{
    if (filePath.empty()) return 0;

    std::ifstream in(filePath);
    if (!in.is_open()) return 0;           // primera vez que se juega: no hay record

    long long value = 0;
    if (!(in >> value)) return 0;          // archivo vacio o con texto no numerico

    if (value < 0) return 0;
    if (value > Config::MAX_RECORD) return Config::MAX_RECORD;
    return static_cast<int>(value);
}

// Escribe el record en "<archivo>.tmp" y luego reemplaza al archivo real.
bool HighScoreStorage::save(int score) const
{
    if (filePath.empty()) return false;
    if (score < 0) score = 0;
    if (score > Config::MAX_RECORD) score = Config::MAX_RECORD;

    const std::string tempPath = filePath + ".tmp";
    {
        std::ofstream out(tempPath, std::ios::trunc);
        if (!out.is_open()) return false;
        out << score << '\n';
        out.flush();
        if (!out.good()) return false;
    }   // se cierra el archivo temporal aqui

    std::error_code error;
    std::filesystem::rename(tempPath, filePath, error);   // reemplaza el archivo anterior
    if (error)
    {
        std::filesystem::remove(tempPath, error);
        return false;
    }
    return true;
}
