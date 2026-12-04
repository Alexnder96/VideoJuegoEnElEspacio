
#include "systems/CollisionSystem.h"
#include "resources/AssetManager.h"
#include "common/Config.h"

// ============================================================
// FUNCIÓN: resolve
// PROPÓSITO:
// Coordina la detección y resolución de todas las colisiones
// existentes dentro del mundo del juego.
//
// Recibe el mundo del juego (GameWorld) y ejecuta los diferentes
// métodos encargados de comprobar las colisiones.
//
// También obtiene la cantidad de pociones recogidas para
// devolverla mediante CollisionReport.
// ============================================================

CollisionReport CollisionSystem::resolve(GameWorld& world) const
{
    // Inicializa el reporte de colisiones con todos sus valores en 0.
    CollisionReport report{};

    // Comprueba las colisiones entre las balas y las naves.
    bulletsVsShips(world, report);

    // Comprueba las colisiones entre los enemigos y el jugador.
    enemiesVsPlayer(world);

    // Comprueba las colisiones entre las pociones y el jugador.
    // Guarda la cantidad de pociones recogidas durante esta ejecución.
    report.potionsCollected = potionsVsPlayer(world);

    // Devuelve el reporte con los resultados de las colisiones.
    return report;
}

// ============================================================
// FUNCIÓN: bulletsVsShips
// PROPÓSITO:
// Detectar y resolver las colisiones entre los proyectiles,
// los enemigos y el jugador.
//
// Existen dos situaciones:
// a) Las balas disparadas por el jugador golpean a los enemigos.
// b) Las balas disparadas por los enemigos golpean al jugador.
//
// También se gestionan los sonidos, el daño, las explosiones
// y la puntuación obtenida.
// ============================================================

void CollisionSystem::bulletsVsShips(GameWorld& world, CollisionReport& report) const
{
    // Obtiene una referencia constante al administrador de recursos.
    // Se utiliza para reproducir los efectos de sonido.
    const AssetManager& assets = AssetManager::getInstance();

    // Obtiene una referencia al jugador del mundo actual.
    Player& player = world.player;

    // Obtiene el rectángulo que representa los límites de colisión
    // del jugador. Se utiliza para comprobar si recibe disparos.
    const Rectangle playerBox = player.getGlobalBounds();

    // Recorre todos los proyectiles existentes en el mundo.
    for (int b = 0; b < world.projectiles.size(); b++)
    {
        // Obtiene una referencia al proyectil actual.
        Projectile& bullet = world.projectiles.get(b);

        // Comprueba si el proyectil está activo.
        // Si está inactivo, no necesita participar en colisiones.
        if (!bullet.isEntityActive()) continue;

        // ====================================================
        // a) BALA DEL JUGADOR CONTRA ENEMIGO
        // ====================================================

        if (bullet.isFromPlayer())
        {
            // Recorre todos los enemigos existentes en el mundo.
            for (int e = 0; e < world.enemies.size(); e++)
            {
                // Obtiene una referencia al enemigo actual.
                Enemy& enemy = world.enemies.get(e);

                // Si el enemigo está inactivo, pasa al siguiente.
                if (!enemy.isEntityActive()) continue;

                // Comprueba si el rectángulo de la bala intersecta
                // con el rectángulo de colisión del enemigo.
                //
                // Si no existe intersección, continúa buscando
                // otros enemigos.
                if (!CheckCollisionRecs(bullet.getGlobalBounds(), enemy.getGlobalBounds())) continue;

                // Desactiva la bala porque ya impactó contra un enemigo.
                bullet.setActive(false);

                // Guarda los límites del enemigo antes de aplicar daño.
                // Se utilizan posteriormente para calcular el centro
                // donde aparecerá la explosión.
                const Rectangle box = enemy.getGlobalBounds();

                // Aplica al enemigo el daño que contiene el proyectil.
                //
                // takeDamage() devuelve true cuando el enemigo es
                // destruido y false cuando todavía tiene vida.
                if (enemy.takeDamage(bullet.getDamage()))
                {
                    // Informa los puntos base para que Game aplique el combo.
                    if (report.enemiesDestroyed < Config::MAX_ENEMIES)
                    {
                        report.destroyedEnemyPoints[report.enemiesDestroyed] = enemy.getPointsValue();
                        report.enemiesDestroyed++;
                    }

                    // Genera una explosión en el centro de la nave enemiga.
                    world.spawnExplosion(box.x + box.width / 2.0f, box.y + box.height / 2.0f);

                    // Reproduce el sonido de explosión.
                    assets.playSound(SND_EXPLOSION);
                }
                else
                {
                    // Si el enemigo recibió daño, pero no fue destruido,
                    // reproduce el sonido de impacto.
                    assets.playSound(SND_HIT);                        // la nave resistio
                }

                // Finaliza el recorrido de enemigos.
                // Una misma bala solamente puede golpear a una nave.
                break;   // una bala solo golpea a una nave
            }
        }

        // ====================================================
        // b) BALA ENEMIGA CONTRA EL JUGADOR
        // ====================================================

        else
        {
            // Comprueba dos condiciones:
            //
            // 1. La bala enemiga colisiona con el jugador.
            // 2. El jugador recibe correctamente el daño.
            //
            // Si ambas condiciones son verdaderas, se ejecuta
            // el bloque encargado de procesar el impacto.
            if (CheckCollisionRecs(bullet.getGlobalBounds(), playerBox) &&
                player.takeDamage(bullet.getDamage()))
            {
                // Desactiva la bala enemiga después del impacto.
                bullet.setActive(false);

                // Reproduce el sonido de impacto recibido por el jugador.
                assets.playSound(SND_HIT);
            }
        }
    }
}

// ============================================================
// FUNCIÓN: enemiesVsPlayer
// PROPÓSITO:
// Detectar las colisiones físicas entre las naves enemigas
// y la nave controlada por el jugador.
//
// Cuando un enemigo choca con el jugador:
// - Se aplica 1 punto de daño al jugador.
// - Se desactiva el enemigo.
// - Se genera una explosión.
// - Se reproduce el sonido correspondiente.
//
// Esta función representa el daño por contacto directo,
// independientemente de los proyectiles.
// ============================================================

// c) Enemigo contra el jugador: la nave enemiga explota y el jugador pierde vida
void CollisionSystem::enemiesVsPlayer(GameWorld& world) const
{
    // Obtiene una referencia al jugador.
    Player& player = world.player;

    // Obtiene los límites rectangulares de colisión del jugador.
    const Rectangle playerBox = player.getGlobalBounds();

    // Recorre todos los enemigos registrados en el mundo.
    for (int e = 0; e < world.enemies.size(); e++)
    {
        // Obtiene una referencia al enemigo actual.
        Enemy& enemy = world.enemies.get(e);

        // Si el enemigo no está activo, no puede colisionar.
        if (!enemy.isEntityActive()) continue;

        // Comprueba si los límites del enemigo intersectan
        // con los límites del jugador.
        //
        // Si no existe colisión, pasa al siguiente enemigo.
        if (!CheckCollisionRecs(enemy.getGlobalBounds(), playerBox)) continue;

        // Intenta aplicar 1 punto de daño al jugador.
        //
        // Si takeDamage(1) devuelve true, significa que el jugador
        // recibió el daño correctamente.
        if (player.takeDamage(1))
        {
            // Obtiene los límites del enemigo antes de desactivarlo.
            // Estos datos permiten calcular la posición de la explosión.
            const Rectangle box = enemy.getGlobalBounds();

            // Desactiva al enemigo que chocó con el jugador.
            enemy.setActive(false);

            // Genera una explosión en el centro del enemigo.
            world.spawnExplosion(box.x + box.width / 2.0f, box.y + box.height / 2.0f);

            // Obtiene el administrador de recursos y reproduce
            // el sonido correspondiente a la explosión.
            AssetManager::getInstance().playSound(SND_EXPLOSION);
        }
    }
}

// ============================================================
// FUNCIÓN: potionsVsPlayer
// PROPÓSITO:
// Detectar cuándo el jugador recoge una poción.
//
// Cuando ocurre una colisión:
// - Se calcula la cantidad de vida que debe recuperarse.
// - Se aplica la curación al jugador.
// - Se desactiva la poción para evitar recogerla nuevamente.
// - Se reproduce el sonido de recolección.
// - Se incrementa el contador de pociones recogidas.
//
// La curación corresponde al porcentaje configurado en Config.
// RF-11: recuperación de vida mediante pociones.
// ============================================================

// d) Pocion contra el jugador: recupera un porcentaje de vida (RF-11)
int CollisionSystem::potionsVsPlayer(GameWorld& world) const
{
    // Obtiene una referencia al jugador.
    Player& player = world.player;

    // Obtiene el rectángulo que representa los límites del jugador.
    // Se utilizará para detectar el contacto con las pociones.
    const Rectangle playerBox = player.getGlobalBounds();

    // Inicializa el contador de pociones recogidas en cero.
    int collected = 0;

    // Recorre todas las pociones existentes en el mundo.
    for (int i = 0; i < world.potions.size(); i++)
    {
        // Obtiene una referencia a la poción actual.
        Potion& potion = world.potions.get(i);

        // Comprueba si la poción está activa.
        // Las pociones inactivas no pueden recogerse nuevamente.
        if (!potion.isEntityActive()) continue;

        // Comprueba si los límites de la poción intersectan
        // con los límites de colisión del jugador.
        //
        // Si no existe colisión, continúa con la siguiente poción.
        if (!CheckCollisionRecs(potion.getGlobalBounds(), playerBox)) continue;

        // Calcula la cantidad de vida que recuperará el jugador.
        //
        // getMaxHealth() obtiene la vida máxima del jugador.
        // Config::POTION_HEAL_PERCENT contiene el porcentaje de curación.
        //
        // Se multiplica la vida máxima por el porcentaje configurado.
        // Se suma 0.5f para redondear el resultado al convertirlo
        // posteriormente a un número entero.
        //
        // Ejemplo:
        // Vida máxima = 5
        // Porcentaje = 0.20 (20 %)
        // Resultado = 5 * 0.20 = 1 vida.
        int heal = static_cast<int>(static_cast<float>(player.getMaxHealth()) * Config::POTION_HEAL_PERCENT + 0.5f);

        // Garantiza que la poción siempre recupere como mínimo 1 vida.
        // Esto evita que el redondeo produzca una curación de cero.
        if (heal < 1) heal = 1;

        // Aplica la curación calculada al jugador.
        player.heal(heal);

        // Desactiva la poción después de recogerla.
        // Así se evita que el jugador pueda utilizarla varias veces.
        potion.setActive(false);

        // Reproduce el efecto de sonido de recolección de poción.
        AssetManager::getInstance().playSound(SND_POTION);

        // Incrementa el contador de pociones recogidas.
        collected++;
    }

    // Devuelve la cantidad total de pociones recogidas
    // durante la ejecución de esta función.
    return collected;
}
