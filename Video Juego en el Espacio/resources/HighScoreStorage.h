#pragma once
#include <string>

// =============================================================================
//  HighScoreStorage
//  Guarda y lee el RECORD (mejor puntaje) en un archivo de texto local.
//
//  - No usa base de datos ni servidor: es un archivo "record.txt" con un solo
//    numero entero, que queda junto a la carpeta assets del proyecto.
//  - Si el archivo no existe, esta vacio o fue modificado a mano con basura,
//    el record es 0 y el juego continua sin cerrarse (RNF-03).
//  - Se guarda primero en un archivo temporal y luego se reemplaza el original,
//    asi un cierre inesperado a mitad de la escritura no deja el record danado.
// =============================================================================
class HighScoreStorage
{
public:
    /// Crea el gestor para el archivo indicado (ruta relativa, RNF-10).
    explicit HighScoreStorage(const std::string& filePath = "");

    /// Lee el record. Devuelve 0 si el archivo no existe o su contenido no es valido.
    int load() const;

    /// Guarda el record. Devuelve false si no se pudo escribir (el juego sigue igual).
    bool save(int score) const;

    const std::string& getFilePath() const { return filePath; }

private:
    std::string filePath;
};
