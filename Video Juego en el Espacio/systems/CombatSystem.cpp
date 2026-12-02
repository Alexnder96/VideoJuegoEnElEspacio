// Dependencias del sistema de combate, gestión de recursos y parámetros globales
#include "systems/CombatSystem.h"
#include "resources/AssetManager.h"
#include "common/Config.h"

// Dispara un proyectil del jugador reutilizando un espacio libre del pool de balas.
// Devuelve true si se logró disparar; false si el pool está agotado (evita reservar memoria en tiempo real).
bool CombatSystem::firePlayerProjectile(GameWorld& world) const
{
    Projectile* bullet = world.projectiles.acquire();
    if (bullet == nullptr) return false;
    // Calcula el punto de origen del disparo desde la posición actual del arma del jugador
    const Vector2 gun = world.player.getGunPosition();
    // Inicializa la bala con velocidad hacia arriba/adelante y marca true como proyectil del jugador
    bullet->reset(gun.x, gun.y, Config::PLAYER_BULLET_SPEED, true);
    // Notifica el disparo al jugador (p. ej. cooldown o animación) y reproduce el efecto de sonido
    world.player.shoot();
    AssetManager::getInstance().playSound(SND_SHOOT);
    return true;
}

// Evalúa la IA de los enemigos activos para decidir si alguno debe disparar en este frame
void CombatSystem::updateEnemyAI(GameWorld& world) const
{
    const Rectangle p = world.player.getGlobalBounds();
    const float playerCenterX = p.x + p.width / 2.0f;

    for (int i = 0; i < world.enemies.size(); i++)
    {
        Enemy& enemy = world.enemies.get(i);
        if (enemy.isEntityActive() && enemy.decideToFire(playerCenterX))
            fireEnemyProjectile(world, enemy);
    }
}

// Genera y posiciona un proyectil enemigo reutilizando el pool compartido de proyectiles
void CombatSystem::fireEnemyProjectile(GameWorld& world, const Enemy& enemy) const
{
    Projectile* bullet = world.projectiles.acquire();
    if (bullet == nullptr) return;

    const Vector2 gun = enemy.getGunPosition();
    bullet->reset(gun.x, gun.y, Config::ENEMY_BULLET_SPEED, false);
}
