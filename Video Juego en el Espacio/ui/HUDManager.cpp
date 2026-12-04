
#include "ui/HUDManager.h"          // Declaracion de la clase HUDManager y sus funciones.
#include "resources/AssetManager.h" // Administrador encargado de cargar y proporcionar las texturas del juego.
#include "common/Config.h"          // Configuracion global: dimensiones de pantalla, HUD y parametros del juego.
#include <cmath>                    // Funciones matematicas, como sin(), utilizadas para animaciones.

// Espacio de nombres anonimo: las constantes declaradas aqui
// solamente pueden utilizarse dentro de este archivo .cpp.
namespace
{
    // Color de fondo principal de la interfaz superior (HUD).
    const Color HUD_BG     = { 12, 16, 38, 235 };

    // Color de la linea que separa el HUD del area de juego.
    const Color HUD_LINE   = { 70, 110, 200, 255 };

    // Color gris utilizado para etiquetas y textos secundarios.
    const Color LABEL_GRAY = { 150, 160, 190, 255 };

    // Color de fondo de los paneles de menus y ventanas informativas.
    const Color PANEL_BG   = { 10, 14, 34, 220 };
}

// Constructor de HUDManager.
// Inicializa los atributos que controlan las notificaciones.
HUDManager::HUDManager()
    : notificationText(), notificationColor(WHITE), notificationTimer(0.0f)
{
    // notificationText comienza vacio.
    // notificationColor comienza en blanco.
    // notificationTimer comienza en cero, por lo que no hay notificaciones activas.
}

// Actualiza el estado interno del HUD utilizando el tiempo transcurrido.
void HUDManager::update(float deltaTime)
{
    // Si existe una notificacion activa, se reduce su tiempo de duracion.
    // deltaTime permite que el temporizador funcione independientemente de los FPS.
    if (notificationTimer > 0.0f) notificationTimer -= deltaTime;
}

// Limpia el estado de las notificaciones.
void HUDManager::clear()
{
    // Coloca el temporizador en cero para desactivar cualquier notificacion.
    notificationTimer = 0.0f;

    // Elimina el texto almacenado.
    notificationText.clear();
}

// Dibuja un texto horizontalmente centrado en la pantalla.
// Recibe el texto, la posicion vertical, el tamano de fuente y el color.
void HUDManager::drawCentered(const char* text, int y, int fontSize, Color color) const
{
    // Calcula el ancho que ocupara el texto con el tamano de fuente indicado.
    const int w = MeasureText(text, fontSize);

    // Calcula la coordenada X para que el texto quede centrado.
    // Se utiliza la mitad del ancho de pantalla menos la mitad del ancho del texto.
    DrawText(text, Config::SCREEN_WIDTH / 2 - w / 2, y, fontSize, color);
}

// Corazon hecho con dos circulos y un triangulo.
// Se utiliza para representar visualmente la vida del jugador.
void HUDManager::drawHeart(float cx, float cy, float size, Color color) const
{
    // Calcula el radio de los dos circulos que forman la parte superior del corazon.
    const float r = size * 0.28f;

    // Dibuja el circulo izquierdo del corazon.
    DrawCircleV({ cx - r, cy - r * 0.3f }, r, color);

    // Dibuja el circulo derecho del corazon.
    DrawCircleV({ cx + r, cy - r * 0.3f }, r, color);

    // Dibuja un triangulo invertido que conecta los circulos y forma la punta inferior.
    DrawTriangle({ cx - 2.0f * r, cy - r * 0.05f },
                 { cx, cy + size * 0.5f },
                 { cx + 2.0f * r, cy - r * 0.05f }, color);
}

// Dibuja la barra de vida del jugador.
// Tambien muestra el porcentaje de salud y una marca que indica el umbral de aparicion de pociones.
void HUDManager::drawHealthBar(const Player& player, float x, float y, float w, float h) const
{
    // Obtiene el porcentaje actual de vida del jugador, expresado entre 0.0 y 1.0.
    const float pct = player.getHealthPercent();

    // El color inicial de la barra es verde, indicando que la vida es buena.
    Color fill = LIME;

    // Si la vida alcanza o baja del umbral configurado para las pociones,
    // la barra cambia a amarillo para advertir al jugador.
    if (pct <= Config::POTION_HEALTH_THRESHOLD) fill = GOLD;

    // Si la vida es igual o inferior al 20%, la barra cambia a rojo.
    if (pct <= 0.2f) fill = RED;

    // Dibuja el fondo oscuro de la barra de vida.
    DrawRectangleRec({ x, y, w, h }, Color{ 40, 40, 60, 255 });

    // Dibuja la parte rellena de la barra.
    // Su ancho depende del porcentaje de vida actual.
    DrawRectangleRec({ x, y, w * pct, h }, fill);

    // Dibuja el contorno de la barra para delimitarla visualmente.
    DrawRectangleLinesEx({ x, y, w, h }, 1.0f, LABEL_GRAY);

    // Calcula la posicion horizontal correspondiente al umbral de salud.
    // Esta marca permite identificar visualmente cuando pueden aparecer pociones.
    const float markX = x + w * Config::POTION_HEALTH_THRESHOLD;

    // Dibuja una linea vertical azul que representa el umbral de aparicion de pociones.
    DrawLineEx({ markX, y - 2.0f }, { markX, y + h + 2.0f }, 2.0f, SKYBLUE);

    // Convierte el porcentaje de vida a un numero entero entre 0 y 100.
    // Se suma 0.5 para redondear el resultado.
    const char* txt = TextFormat("%i%%", static_cast<int>(pct * 100.0f + 0.5f));

    // Muestra el porcentaje de vida a la derecha de la barra.
    DrawText(txt, static_cast<int>(x + w + 8.0f), static_cast<int>(y - 1.0f), 14, WHITE);
}

// Renderiza el HUD principal durante la partida.
// Recibe al jugador, la oleada actual, los enemigos restantes, el record y el estado del mando.
void HUDManager::renderHUD(const Player& player, int wave, int remainingEnemies, int highScore,
                           bool gamepadConnected, int comboKills, int comboMultiplier, float comboTimer) const
{
    // Dibuja el fondo del HUD en la parte superior de la pantalla.
    DrawRectangle(0, 0, Config::SCREEN_WIDTH, Config::HUD_HEIGHT, HUD_BG);

    // Dibuja una linea horizontal para separar la interfaz del area de juego.
    DrawLine(0, Config::HUD_HEIGHT, Config::SCREEN_WIDTH, Config::HUD_HEIGHT, HUD_LINE);

    // Puntaje
    // Muestra la etiqueta que identifica el puntaje del jugador.
    DrawText("PUNTAJE", 16, 8, 14, LABEL_GRAY);

    // Muestra el puntaje actual con siete digitos, completando con ceros a la izquierda.
    DrawText(TextFormat("%07i", player.getScore()), 16, 26, 26, WHITE);

    // Oleada
    // Muestra la etiqueta de la oleada actual.
    DrawText("OLEADA", 180, 8, 14, LABEL_GRAY);

    // Muestra el numero de la oleada en color azul.
    DrawText(TextFormat("%i", wave), 180, 26, 26, SKYBLUE);

    // Enemigos restantes
    // Muestra la etiqueta correspondiente a los enemigos pendientes.
    DrawText("ENEMIGOS", 270, 8, 14, LABEL_GRAY);

    // Muestra la cantidad de enemigos que quedan por eliminar en la oleada.
    DrawText(TextFormat("%i", remainingEnemies), 270, 26, 26, ORANGE);

    // Vida: corazones + barra porcentual
    // Muestra la etiqueta que identifica la vida del jugador.
    DrawText("VIDA", 390, 8, 14, LABEL_GRAY);

    // Recorre la cantidad maxima de puntos de vida del jugador.
    for (int i = 0; i < player.getMaxHealth(); ++i)
    {
        // Si el indice es menor que la vida actual, el corazon aparece rojo.
        // En caso contrario, se muestra en un tono oscuro para representar vida perdida.
        const Color c = (i < player.getHealth()) ? Color{ 235, 50, 80, 255 } : Color{ 60, 60, 80, 255 };

        // Dibuja cada corazon con una separacion horizontal de 24 pixeles.
        // La posicion se calcula segun el indice del ciclo.
        drawHeart(400.0f + static_cast<float>(i) * 24.0f, 36.0f, 20.0f, c);
    }

    // Dibuja la barra que representa el porcentaje exacto de vida del jugador.
    drawHealthBar(player, 530.0f, 30.0f, 150.0f, 12.0f);

    // Muestra el texto que identifica la funcion de las pociones de vida.
    DrawText("pociones", 530, 8, 14, Fade(SKYBLUE, 0.8f));

    // Record de la sesion
    // Muestra la etiqueta del record obtenido.
    DrawText("RECORD", 760, 8, 14, LABEL_GRAY);

    // Muestra el puntaje record con siete digitos y color dorado.
    DrawText(TextFormat("%07i", highScore), 760, 26, 22, GOLD);

    // Indicador compacto de la racha activa y el tiempo restante para mantenerla.
    if (comboKills > 0 && comboTimer > 0.0f)
    {
        const float ratio = comboTimer / Config::COMBO_WINDOW_SECONDS;
        const Color comboColor = (comboMultiplier >= 3) ? GOLD : SKYBLUE;
        const int panelX = Config::SCREEN_WIDTH / 2 - 92;
        DrawRectangle(panelX, 74, 184, 54, Fade(Color{ 10, 14, 34, 255 }, 0.82f));
        DrawRectangleLines(panelX, 74, 184, 54, Fade(comboColor, 0.8f));
        DrawText(TextFormat("COMBO x%i  |  %i bajas", comboMultiplier, comboKills),
                 panelX + 10, 82, 17, comboColor);
        DrawRectangle(panelX + 10, 108, 164, 6, Color{ 45, 50, 70, 255 });
        DrawRectangle(panelX + 10, 108, static_cast<int>(164.0f * ratio), 6, comboColor);
    }

    // Indicador de mando conectado
    // Comprueba si existe un mando conectado al juego.
    if (gamepadConnected)
        // Si esta conectado, muestra un indicador en la parte inferior izquierda.
        DrawText("MANDO", 16, Config::SCREEN_HEIGHT - 20, 14, Fade(SKYBLUE, 0.8f));

    // FPS en la esquina inferior derecha (RNF-03)
    // Obtiene los fotogramas por segundo actuales y los muestra en pantalla.
    DrawText(TextFormat("%i FPS", GetFPS()), Config::SCREEN_WIDTH - 70, Config::SCREEN_HEIGHT - 20, 14, Fade(LIME, 0.7f));
}

// Renderiza el banner que informa el inicio de una nueva oleada.
// Recibe el numero de oleada, el tiempo restante de visualizacion y su configuracion.
void HUDManager::renderWaveBanner(int wave, float timer, const WaveConfig& config) const
{
    // Calcula la proporcion del tiempo restante respecto a la duracion total del banner.
    const float t = timer / Config::WAVE_BANNER_TIME;

    // Calcula la transparencia del banner para crear una animacion de aparicion y desaparicion.
    // Cuando el tiempo esta al inicio, aumenta la transparencia.
    // Cuando esta cerca del final, disminuye progresivamente.
    // Durante la parte intermedia, permanece completamente visible.
    const float alpha = (t > 0.85f) ? (1.0f - t) / 0.15f : (t < 0.2f ? t / 0.2f : 1.0f);

    // Dibuja un panel horizontal semitransparente en el centro de la pantalla.
    DrawRectangle(0, 250, Config::SCREEN_WIDTH, 130, Fade(PANEL_BG, 0.85f * alpha));

    // Muestra el numero de la oleada centrado y con un tamano de fuente grande.
    drawCentered(TextFormat("OLEADA %i", wave), 268, 56, Fade(SKYBLUE, alpha));

    // Muestra informacion de la configuracion de la oleada:
    // cantidad de naves, multiplicador de velocidad y si los enemigos pueden disparar.
    drawCentered(TextFormat("%i naves  |  velocidad x%.2f%s", config.enemyCount, config.speedMultiplier,
                            config.enemiesCanFire ? "  |  disparan!" : ""),
                 338, 20, Fade(LIGHTGRAY, alpha));
}

// Activa una notificacion temporal en pantalla.
void HUDManager::showNotification(const std::string& text, Color color)
{
    // Guarda el mensaje que se desea mostrar.
    notificationText = text;

    // Guarda el color con el que aparecera el mensaje.
    notificationColor = color;

    // Establece una duracion inicial de 1.6 segundos para la notificacion.
    notificationTimer = 1.6f;
}

// Dibuja la notificacion activa en pantalla.
void HUDManager::renderNotification() const
{
    // Si el temporizador termino o no existe texto, no se dibuja nada.
    if (notificationTimer <= 0.0f || notificationText.empty()) return;

    // Calcula la transparencia del mensaje.
    // Durante los ultimos 0.5 segundos, el texto desaparece progresivamente.
    // Antes de ese momento permanece completamente visible.
    const float alpha = notificationTimer < 0.5f ? notificationTimer / 0.5f : 1.0f;

    // Calcula cuanto debe desplazarse verticalmente el mensaje.
    // A medida que pasa el tiempo, aumenta el desplazamiento hacia arriba.
    const int rise = static_cast<int>((1.6f - notificationTimer) * 20.0f);

    // Dibuja el mensaje centrado, aplicando el desplazamiento y la transparencia calculados.
    drawCentered(notificationText.c_str(), 430 - rise, 32, Fade(notificationColor, alpha));
}

// Fila de la leyenda de enemigos del menu (sprite + nombre + detalle).
// Permite mostrar una imagen representativa y su informacion correspondiente.
void HUDManager::drawLegendRow(TextureId tex, const char* name, const char* detail, int y) const
{
    // Se dibuja solo el PRIMER cuadro del sprite sheet (cuadros cuadrados)
    // Obtiene la textura solicitada a traves del administrador de recursos.
    const Texture2D* t = AssetManager::getInstance().getTexture(tex);

    // Utiliza la altura de la textura como tamano del cuadro cuadrado del sprite sheet.
    const float frameSize = static_cast<float>(t->height);

    // Calcula la coordenada izquierda para ubicar la fila respecto al centro de la pantalla.
    const int left = Config::SCREEN_WIDTH / 2 - 190;

    // Dibuja unicamente el primer cuadro de la textura.
    // El rectangulo de origen comienza en (0, 0) y utiliza frameSize como ancho y alto.
    DrawTextureRec(*t, Rectangle{ 0.0f, 0.0f, frameSize, frameSize },
                   Vector2{ static_cast<float>(left), static_cast<float>(y) }, WHITE);

    // Dibuja el nombre del enemigo o elemento a la derecha de su imagen.
    DrawText(name, left + 60, y + 4, 20, WHITE);

    // Dibuja una descripcion adicional debajo del nombre.
    DrawText(detail, left + 60, y + 26, 16, LABEL_GRAY);
}

// Renderiza la pantalla principal del menu.
// Recibe el record actual y el tiempo transcurrido para controlar las animaciones.
void HUDManager::renderMenu(int highScore, float time) const
{
    // Calcula un movimiento vertical oscilatorio para animar el titulo.
    // La funcion seno genera un movimiento suave de subida y bajada.
    const float bob = std::sin(time * 2.0f) * 6.0f;

    // Dibuja el titulo principal con el movimiento vertical calculado.
    drawCentered("SPACE SHOOTER", 70 + static_cast<int>(bob), 64, SKYBLUE);

    // Muestra el subtitulo debajo del titulo principal.
    drawCentered("Videojuego en el Espacio", 142, 24, LIGHTGRAY);

    // Dibuja el panel central que contiene la leyenda de enemigos y objetos.
    DrawRectangle(Config::SCREEN_WIDTH / 2 - 220, 190, 440, 240, PANEL_BG);

    // Dibuja el contorno del panel para diferenciarlo del fondo.
    DrawRectangleLines(Config::SCREEN_WIDTH / 2 - 220, 190, 440, 240, HUD_LINE);

    // Muestra los distintos tipos de enemigos, sus puntuaciones y la oleada desde la que aparecen.
    drawLegendRow(TEX_ENEMY_STRAIGHT, "Nave recta",      "100 pts  -  desde la oleada 1", 205);
    drawLegendRow(TEX_ENEMY_SINE, "Nave sinusoidal", "150 pts  -  desde la oleada 2", 260);
    drawLegendRow(TEX_ENEMY_ZIGZAG, "Nave zig-zag",    "200 pts  -  desde la oleada 3", 315);

    // Muestra la pocion de vida y explica su condicion de aparicion y su efecto.
    drawLegendRow(TEX_POTION, "Pocion de vida",  "Cae con vida <= 60%: +20% vida", 375);

    // Muestra las instrucciones de movimiento, disparo y pausa para el teclado.
    drawCentered("Teclado:  A / D o FLECHAS mover  -  ESPACIO disparar  -  P pausa", 450, 18, LIGHTGRAY);

    // Muestra las instrucciones equivalentes para los controles del mando.
    drawCentered("Mando:  stick / cruceta mover  -  boton A disparar  -  START pausa", 475, 18, LIGHTGRAY);

    // Calcula un valor oscilatorio para producir un efecto de parpadeo en el mensaje de inicio.
    // El resultado varia entre 0 y 1.
    const float blink = 0.5f + 0.5f * std::sin(time * 4.0f);

    // Muestra el mensaje para comenzar la partida.
    // Su transparencia cambia continuamente para llamar la atencion del jugador.
    drawCentered("Presiona ENTER o START para comenzar", 525, 30, Fade(GOLD, 0.4f + 0.6f * blink));

    // Si existe un record mayor que cero, se muestra en la pantalla del menu.
    if (highScore > 0)
        drawCentered(TextFormat("Record: %07i", highScore), 580, 20, GOLD);

    // Muestra la indicacion para salir del juego.
    drawCentered("ESC : salir", 650, 16, Fade(LABEL_GRAY, 0.8f));
}

// Renderiza la pantalla de pausa.
// Oscurece el juego y muestra las opciones para continuar o volver al menu.
void HUDManager::renderPause() const
{
    // Dibuja un rectangulo negro semitransparente sobre toda la pantalla.
    // Esto oscurece el escenario sin ocultarlo completamente.
    DrawRectangle(0, 0, Config::SCREEN_WIDTH, Config::SCREEN_HEIGHT, Fade(BLACK, 0.6f));

    // Muestra el titulo PAUSA en el centro de la pantalla.
    drawCentered("PAUSA", 270, 64, WHITE);

    // Indica las teclas y botones que permiten continuar o regresar al menu.
    drawCentered("P / START : continuar      M : volver al menu", 350, 22, LIGHTGRAY);
}

// Renderiza la pantalla de finalizacion de la partida.
// Recibe el puntaje final, la oleada alcanzada, el record y si se consiguio un nuevo record.
void HUDManager::renderGameOver(int score, int wave, int highScore, bool newRecord) const
{
    // Dibuja un fondo rojizo semitransparente sobre toda la pantalla.
    // Este efecto comunica visualmente que la partida ha terminado.
    DrawRectangle(0, 0, Config::SCREEN_WIDTH, Config::SCREEN_HEIGHT, Color{ 40, 0, 15, 190 });

    // Muestra el mensaje GAME OVER en color rojo y tamano grande.
    drawCentered("GAME OVER", 200, 72, RED);

    // Muestra el puntaje conseguido durante la partida.
    drawCentered(TextFormat("Puntaje final: %07i", score), 300, 30, WHITE);

    // Muestra el numero de la ultima oleada alcanzada.
    drawCentered(TextFormat("Oleada alcanzada: %i", wave), 342, 24, SKYBLUE);

    // Comprueba si el jugador supero el record anterior.
    if (newRecord)
        // Si consiguio un nuevo record, muestra un mensaje destacado en dorado.
        drawCentered("NUEVO RECORD!", 385, 28, GOLD);
    else
        // Si no consiguio un nuevo record, muestra el record que ya existia.
        drawCentered(TextFormat("Record: %07i", highScore), 385, 22, GOLD);

    // Muestra las opciones para reiniciar la partida o regresar al menu principal.
    drawCentered("R / START : reiniciar      M : menu", 460, 24, LIGHTGRAY);
}
