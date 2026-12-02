// Dependencias del sistema de pociones, constantes de configuración y utilidades aleatorias
#include "systems/PotionSystem.h"
#include "common/Config.h"
#include "common/Random.h"

// Inicializa el temporizador de aparición de pociones en 0 al crear el sistema
PotionSystem::PotionSystem()
    : potionTimer(0.0f)
{
}

// Reinicia el temporizador a la mitad del intervalo mínimo (por ejemplo, al iniciar o reiniciar partida)
void PotionSystem::reset()
{
    potionTimer = Config::POTION_MIN_INTERVAL * 0.5f;
}

// Actualiza la lógica de aparición de pociones en cada frame según la vida del jugador
void PotionSystem::update(float deltaTime, GameWorld& world)
{
    // Obtiene el porcentaje de salud actual del jugador (1.0f equivale al 100% de vida)
    const float healthPct = world.player.getHealthPercent();

    // Si el jugador tiene vida completa, limpia pociones activas y reinicia el temporizador
    if (healthPct >= 1.0f)
    {
        world.potions.releaseAll();
        potionTimer = Config::POTION_MIN_INTERVAL * 0.5f;
        return;
    }

    if (healthPct > Config::POTION_HEALTH_THRESHOLD) return;

    potionTimer -= deltaTime;
    if (potionTimer > 0.0f) return;
    
    // Solicita una poción disponible del pool para evitar asignaciones dinámicas en tiempo de ejecución
    Potion* potion = world.potions.acquire();
    if (potion != nullptr)
    {
        const float x = RandomFloat(40.0f, static_cast<float>(Config::SCREEN_WIDTH) - 64.0f);
        potion->spawn(x, Config::POTION_FALL_SPEED);
    }
    // Programa el siguiente intervalo aleatorio antes de intentar generar otra poción
    potionTimer = RandomFloat(Config::POTION_MIN_INTERVAL, Config::POTION_MAX_INTERVAL);
}
