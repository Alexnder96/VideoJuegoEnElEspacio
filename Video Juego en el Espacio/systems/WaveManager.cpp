
#include "systems/WaveManager.h"
#include "resources/AssetManager.h"
#include "common/Config.h"
#include "common/Random.h"

// ============================================================
// CONSTRUCTOR: WaveManager
// PROPÓSITO:
// Inicializar el administrador de oleadas del juego.
//
// Se encarga de establecer los valores iniciales de la oleada,
// los enemigos pendientes de aparecer y los temporizadores.
//
// También calcula la configuración inicial correspondiente
// a la primera oleada.
// ============================================================

WaveManager::WaveManager()
    // Inicializa los atributos del administrador de oleadas.
    // currentWave = 0 indica que todavía no se ha iniciado una oleada.
    // enemiesToSpawn = 0 indica que no hay enemigos pendientes.
    // spawnTimer controla el tiempo entre apariciones de enemigos.
    // bannerTimer controla el tiempo que se muestra el anuncio de oleada.
    // config almacena los parámetros de dificultad de la oleada.
    : currentWave(0), enemiesToSpawn(0), spawnTimer(0.0f), bannerTimer(0.0f),
      config(computeConfig(1))
{
}

// ============================================================
// FUNCIÓN: reset
// PROPÓSITO:
// Reiniciar completamente el administrador de oleadas.
//
// Se utiliza cuando se necesita comenzar nuevamente el sistema,
// por ejemplo, al iniciar una nueva partida.
//
// Restablece los contadores, temporizadores y configuración.
// ============================================================

void WaveManager::reset()
{
    // Reinicia el número de oleada.
    currentWave = 0;

    // Elimina la cantidad de enemigos pendientes de aparecer.
    enemiesToSpawn = 0;

    // Reinicia el temporizador de aparición de enemigos.
    spawnTimer = 0.0f;

    // Reinicia el temporizador del anuncio de oleada.
    bannerTimer = 0.0f;

    // Restablece la configuración a los valores de la primera oleada.
    config = computeConfig(1);
}

// ============================================================
// FUNCIÓN: computeConfig
// PROPÓSITO:
// Calcular la configuración de dificultad de una oleada.
//
// La dificultad aumenta progresivamente conforme avanzan
// las oleadas, utilizando los parámetros definidos en Config.
//
// Se calculan:
// - Cantidad de enemigos.
// - Multiplicador de velocidad.
// - Velocidad de los enemigos.
// - Intervalo entre apariciones.
// - Disponibilidad de disparos enemigos.
//
// RNF-11: fórmula de progresión de dificultad.
// La dificultad aumenta hasta MAX_DIFFICULTY_WAVE y después
// permanece limitada a su valor máximo.
// ============================================================

// RNF-11: formula de progresion. La dificultad sube hasta la oleada
// MAX_DIFFICULTY_WAVE y desde ahi se mantiene en su valor maximo.
WaveConfig WaveManager::computeConfig(int waveNumber)
{
    // Copia el número de oleada recibido en una variable auxiliar.
    // Esta variable se utilizará para calcular el nivel de dificultad.
    int level = waveNumber;

    // Garantiza que el nivel mínimo de dificultad sea 1.
    // Evita calcular configuraciones con niveles inferiores.
    if (level < 1) level = 1;

    // Limita el nivel de dificultad al máximo establecido
    // en la configuración general del juego.
    //
    // Esto evita que la dificultad siga aumentando indefinidamente.
    if (level > Config::MAX_DIFFICULTY_WAVE) level = Config::MAX_DIFFICULTY_WAVE;

    // Calcula el incremento de dificultad respecto a la primera oleada.
    //
    // Ejemplo:
    // Oleada 1: step = 0
    // Oleada 2: step = 1
    // Oleada 3: step = 2
    //
    // Se convierte a float para realizar operaciones decimales.
    const float step = static_cast<float>(level - 1);

    // Crea una estructura WaveConfig donde se almacenarán
    // todos los parámetros calculados para la oleada actual.
    WaveConfig cfg;

    // ========================================================
    // CÁLCULO DE LA CANTIDAD DE ENEMIGOS
    // ========================================================

    // Calcula la cantidad de enemigos que tendrá la oleada.
    //
    // BASE_ENEMIES:
    // Cantidad inicial de enemigos.
    //
    // ENEMIES_PER_WAVE:
    // Cantidad adicional de enemigos por cada oleada.
    //
    // (level - 1):
    // Representa cuántas oleadas han transcurrido desde la primera.
    cfg.enemyCount = Config::BASE_ENEMIES + Config::ENEMIES_PER_WAVE * (level - 1);

    // Limita la cantidad de enemigos al máximo permitido
    // para evitar oleadas con demasiados enemigos.
    if (cfg.enemyCount > Config::MAX_ENEMIES_PER_WAVE) cfg.enemyCount = Config::MAX_ENEMIES_PER_WAVE;

    // ========================================================
    // CÁLCULO DE LA VELOCIDAD DE LOS ENEMIGOS
    // ========================================================

    // Calcula el multiplicador de velocidad.
    //
    // Comienza en 1.0f y aumenta según SPEED_INCREMENT
    // por cada nivel adicional de dificultad.
    //
    // Ejemplo:
    // Primera oleada: multiplicador = 1.0
    // Segunda oleada: multiplicador = 1.0 + incremento
    // Tercera oleada: multiplicador = 1.0 + 2 * incremento
    cfg.speedMultiplier = 1.0f + Config::SPEED_INCREMENT * step;

    // Calcula la velocidad definitiva de los enemigos.
    //
    // Multiplica la velocidad base por el multiplicador
    // calculado anteriormente.
    cfg.enemySpeed = Config::BASE_ENEMY_SPEED * cfg.speedMultiplier;

    // ========================================================
    // CÁLCULO DEL INTERVALO DE APARICIÓN
    // ========================================================

    // Calcula el tiempo entre la aparición de un enemigo y otro.
    //
    // A medida que aumenta la oleada, el intervalo disminuye.
    // Esto provoca que los enemigos aparezcan más rápidamente.
    cfg.spawnInterval = Config::BASE_SPAWN_INTERVAL - Config::SPAWN_INTERVAL_STEP * step;

    // Garantiza que el intervalo nunca sea inferior
    // al mínimo permitido en la configuración.
    //
    // Evita que los enemigos aparezcan demasiado rápido.
    if (cfg.spawnInterval < Config::MIN_SPAWN_INTERVAL) cfg.spawnInterval = Config::MIN_SPAWN_INTERVAL;

    // ========================================================
    // HABILITACIÓN DE DISPAROS ENEMIGOS
    // ========================================================

    // Determina si los enemigos pueden disparar.
    //
    // La comparación comprueba si la oleada actual alcanza
    // el número de oleada definido en ENEMY_FIRE_START_WAVE.
    //
    // Si se cumple la condición, enemiesCanFire será true.
    // En caso contrario, será false.
    cfg.enemiesCanFire = waveNumber >= Config::ENEMY_FIRE_START_WAVE;

    // Devuelve la configuración completa de la oleada calculada.
    return cfg;
}

// ============================================================
// FUNCIÓN: startWave
// PROPÓSITO:
// Iniciar una nueva oleada de enemigos.
//
// Actualiza el número de oleada, calcula su dificultad,
// establece cuántos enemigos deben aparecer y activa
// el temporizador del anuncio visual.
//
// También reproduce el sonido que indica el inicio
// de una nueva oleada.
// ============================================================

void WaveManager::startWave(int waveNumber)
{
    // Guarda el número de la oleada que acaba de comenzar.
    currentWave = waveNumber;

    // Calcula todos los parámetros de dificultad
    // correspondientes a la nueva oleada.
    config = computeConfig(waveNumber);

    // Establece la cantidad total de enemigos que deben aparecer
    // durante esta oleada.
    enemiesToSpawn = config.enemyCount;

    // Reinicia el temporizador de aparición.
    // Permite que el primer enemigo pueda aparecer inmediatamente
    // después de que termine el anuncio de la oleada.
    spawnTimer = 0.0f;

    // Activa el tiempo durante el cual se mostrará el anuncio
    // visual de la nueva oleada.
    bannerTimer = Config::WAVE_BANNER_TIME;

    // Reproduce el sonido que anuncia el inicio de una oleada.
    AssetManager::getInstance().playSound(SND_WAVE);
}

// ============================================================
// FUNCIÓN: update
// PROPÓSITO:
// Actualizar continuamente el sistema de oleadas.
//
// Recibe:
// - deltaTime: tiempo transcurrido desde el último fotograma.
// - enemies: pool de objetos que administra las naves enemigas.
//
// Controla el anuncio de la oleada y el temporizador
// encargado de determinar cuándo debe aparecer otro enemigo.
//
// RF-02: temporizador de aparición de enemigos.
// ============================================================

void WaveManager::update(float deltaTime, ObjectPool<Enemy>& enemies)
{
    // Mientras se muestra "OLEADA N" no aparecen naves.
    // Comprueba si el temporizador del anuncio sigue activo.
    if (bannerTimer > 0.0f)
    {
        // Reduce el tiempo restante del anuncio utilizando deltaTime.
        //
        // deltaTime representa el tiempo transcurrido entre fotogramas.
        // Esto permite que la duración del anuncio no dependa
        // directamente de la cantidad de FPS del juego.
        bannerTimer -= deltaTime;

        // Finaliza la actualización actual.
        // Mientras se muestra el anuncio no se generan enemigos.
        return;
    }

    // Comprueba si todavía quedan enemigos pendientes de aparecer.
    // Si el valor es 0 o menor, no es necesario generar más enemigos.
    if (enemiesToSpawn <= 0) return;

    // Temporizador de aparicion (RF-02)
    // Reduce el temporizador de aparición según el tiempo transcurrido.
    spawnTimer -= deltaTime;

    // Comprueba si el tiempo de espera ha terminado.
    // Cuando llega a cero o a un valor negativo, puede aparecer
    // un nuevo enemigo.
    if (spawnTimer <= 0.0f)
    {
        // Ejecuta el método encargado de crear y configurar un enemigo.
        spawnEnemy(enemies);

        // Reinicia el temporizador con el intervalo definido
        // en la configuración de la oleada actual.
        //
        // Así se establece cuánto tiempo debe pasar antes
        // de intentar generar el siguiente enemigo.
        spawnTimer = config.spawnInterval;
    }
}

// ============================================================
// FUNCIÓN: spawnEnemy
// PROPÓSITO:
// Crear y configurar un nuevo enemigo dentro del juego.
//
// Utiliza ObjectPool para reutilizar objetos enemigos
// en lugar de crear constantemente nuevos objetos.
//
// También determina una posición inicial aleatoria,
// selecciona el tipo de enemigo y configura sus velocidades
// y capacidades de disparo según la oleada actual.
// ============================================================

void WaveManager::spawnEnemy(ObjectPool<Enemy>& enemies)
{
    // Solicita un enemigo disponible al pool de objetos.
    //
    // acquire() devuelve un puntero al enemigo disponible
    // para reutilizarlo.
    //
    // Esto permite optimizar el uso de memoria y reducir
    // la creación y destrucción constante de objetos.
    Enemy* enemy = enemies.acquire();

    // Comprueba si el pool no pudo proporcionar un enemigo.
    //
    // Si devuelve nullptr, significa que no hay objetos
    // disponibles en el pool.
    if (enemy == nullptr) return;   // pool lleno: se intenta en el siguiente intervalo

    // Margen lateral para que la onda sinusoidal no choque con los bordes.
    // Define una distancia de seguridad respecto a los extremos
    // horizontales de la pantalla.
    const float margin = 90.0f;

    // Calcula una posición horizontal inicial aleatoria.
    //
    // RandomFloat() genera un número decimal dentro del rango indicado.
    //
    // El rango comienza en el margen lateral y termina antes
    // del borde derecho de la pantalla, considerando el ancho
    // aproximado de la nave y el margen de seguridad.
    //
    // SCREEN_WIDTH representa el ancho total de la pantalla.
    const float startX = RandomFloat(margin, static_cast<float>(Config::SCREEN_WIDTH) - 40.0f - margin);

    // Calcula la posición vertical inicial del enemigo.
    //
    // HUD_HEIGHT representa el espacio superior reservado
    // para la interfaz del juego.
    //
    // Se resta 40.0f para que el enemigo ingrese desde la zona
    // superior de juego.
    const float startY = static_cast<float>(Config::HUD_HEIGHT) - 40.0f;   // entra desde arriba

    // El tipo lo decide Enemy: este gestor no conoce los tipos de nave (RNF-07).
    //
    // Configura y activa el enemigo mediante spawn().
    //
    // Parámetros enviados:
    //
    // startX:
    // Posición horizontal inicial.
    //
    // startY:
    // Posición vertical inicial.
    //
    // Enemy::randomTypeForWave(currentWave):
    // Selecciona aleatoriamente un tipo de enemigo según
    // la oleada actual.
    //
    // config.enemySpeed:
    // Velocidad calculada para los enemigos de esta oleada.
    //
    // config.speedMultiplier:
    // Multiplicador de velocidad de la oleada.
    //
    // config.enemiesCanFire:
    // Indica si los enemigos tienen permitido disparar.
    enemy->spawn(startX, startY, Enemy::randomTypeForWave(currentWave),
                 config.enemySpeed, config.speedMultiplier, config.enemiesCanFire);

    // Reduce el contador de enemigos pendientes de aparecer.
    //
    // Cada vez que se genera correctamente un enemigo,
    // la cantidad pendiente disminuye en una unidad.
    enemiesToSpawn--;
}

// ============================================================
// FUNCIÓN: isWaveCleared
// PROPÓSITO:
// Comprobar si la oleada actual ha sido completada.
//
// Para considerar una oleada finalizada deben cumplirse
// simultáneamente las siguientes condiciones:
//
// 1. Debe existir una oleada iniciada.
// 2. El anuncio visual de la oleada debe haber terminado.
// 3. No deben quedar enemigos pendientes de aparecer.
// 4. No deben existir enemigos activos en pantalla.
//
// Devuelve true si todas las condiciones se cumplen.
// ============================================================

bool WaveManager::isWaveCleared(const ObjectPool<Enemy>& enemies) const
{
    // Comprueba todas las condiciones necesarias para considerar
    // que la oleada ha sido superada.
    //
    // currentWave > 0:
    // Garantiza que ya se haya iniciado una oleada.
    //
    // bannerTimer <= 0.0f:
    // Comprueba que el anuncio visual haya terminado.
    //
    // enemiesToSpawn <= 0:
    // Comprueba que ya se hayan generado todos los enemigos
    // programados para la oleada.
    //
    // enemies.activeCount() == 0:
    // Comprueba que no quede ningún enemigo activo en el pool.
    //
    // El operador && exige que todas las condiciones sean verdaderas.
    return currentWave > 0 && bannerTimer <= 0.0f &&
           enemiesToSpawn <= 0 && enemies.activeCount() == 0;
}

// ============================================================
// FUNCIÓN: getCurrentWave
// PROPÓSITO:
// Obtener el número de la oleada actual.
//
// Devuelve el valor almacenado en currentWave.
// Se utiliza cuando otras partes del juego necesitan
// consultar qué oleada está activa.
// ============================================================

int        WaveManager::getCurrentWave() const  { return currentWave; }

// ============================================================
// FUNCIÓN: isShowingBanner
// PROPÓSITO:
// Comprobar si actualmente se está mostrando el anuncio
// de una nueva oleada.
//
// Devuelve true mientras bannerTimer sea mayor que cero.
// ============================================================

bool       WaveManager::isShowingBanner() const { return bannerTimer > 0.0f; }

// ============================================================
// FUNCIÓN: getBannerTimer
// PROPÓSITO:
// Obtener el tiempo restante del anuncio de oleada.
//
// Devuelve el valor actual de bannerTimer.
// Puede utilizarse para controlar o visualizar
// la duración restante del anuncio.
// ============================================================

float      WaveManager::getBannerTimer() const  { return bannerTimer; }

// ============================================================
// FUNCIÓN: getConfig
// PROPÓSITO:
// Obtener la configuración actual de la oleada.
//
// Devuelve una copia de WaveConfig que contiene:
// - Cantidad de enemigos.
// - Velocidad de los enemigos.
// - Multiplicador de velocidad.
// - Intervalo de aparición.
// - Capacidad de disparo de los enemigos.
// ============================================================

WaveConfig WaveManager::getConfig() const       { return config; }

// ============================================================
// FUNCIÓN: getRemainingEnemies
// PROPÓSITO:
// Calcular la cantidad total de enemigos que todavía
// faltan por eliminar en la oleada actual.
//
// Suma dos cantidades:
//
// 1. enemiesToSpawn:
//    Enemigos que todavía no han aparecido.
//
// 2. enemies.activeCount():
//    Enemigos que ya aparecieron y continúan activos.
//
// El resultado representa los enemigos pendientes
// de ser derrotados para completar la oleada.
// ============================================================

int WaveManager::getRemainingEnemies(const ObjectPool<Enemy>& enemies) const
{
    // Suma los enemigos pendientes de aparecer y los enemigos
    // que actualmente siguen activos en el juego.
    //
    // Ejemplo:
    // Enemigos pendientes de aparecer = 3
    // Enemigos activos = 2
    // Total restante = 5 enemigos.
    return enemiesToSpawn + enemies.activeCount();
}
