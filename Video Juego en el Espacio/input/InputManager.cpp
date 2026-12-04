
#include "input/InputManager.h" // Declaracion de la clase InputManager y la estructura GameplayInput.
#include "common/Config.h"      // Contiene la configuracion global, como el identificador del mando y la zona muerta.
#include "raylib.h"             // Biblioteca Raylib: permite detectar las entradas del teclado y del mando.
#include <cmath>                // Proporciona funciones matematicas como fabs() para obtener valores absolutos.

// Junta teclado y mando en un solo resultado. Con el stick analogico la
// direccion puede ser intermedia (ej. 0.4): la nave acelera mas suave.

// Lee las entradas del teclado y del mando para controlar al jugador durante la partida.
// Devuelve una estructura GameplayInput con la direccion de movimiento y el estado del disparo.
GameplayInput InputManager::readGameplay() const
{
    // Inicializa el resultado:
    // moveDirection = 0.0f significa que no hay movimiento horizontal.
    // shootPressed = false significa que no se ha solicitado disparar.
    GameplayInput result{ 0.0f, false };

    // Teclado
    // Comprueba si se mantiene presionada la tecla A o la flecha izquierda.
    // Si alguna esta presionada, disminuye la direccion para mover la nave hacia la izquierda.
    if (IsKeyDown(KEY_A) || IsKeyDown(KEY_LEFT))  result.moveDirection -= 1.0f;

    // Comprueba si se mantiene presionada la tecla D o la flecha derecha.
    // Si alguna esta presionada, aumenta la direccion para mover la nave hacia la derecha.
    if (IsKeyDown(KEY_D) || IsKeyDown(KEY_RIGHT)) result.moveDirection += 1.0f;

    // Comprueba si se acaba de presionar la barra espaciadora.
    // IsKeyPressed detecta una pulsacion nueva, no que la tecla permanezca presionada.
    // RF-04: permite realizar un disparo por cada pulsacion.
    if (IsKeyPressed(KEY_SPACE)) result.shootPressed = true;   // RF-04: una bala por pulsacion

    // Mando (gamepad)
    // Obtiene el identificador del mando que se utilizara, definido en Config.
    const int pad = Config::GAMEPAD_ID;

    // Comprueba si el mando indicado esta conectado y disponible.
    // Solo se consultan sus controles cuando esta conectado.
    if (IsGamepadAvailable(pad))
    {
        // Obtiene la posicion del stick analogico izquierdo en su eje horizontal.
        // El valor normalmente se encuentra entre -1.0 y 1.0.
        // Los valores negativos representan izquierda y los positivos derecha.
        const float stick = GetGamepadAxisMovement(pad, GAMEPAD_AXIS_LEFT_X);

        // Comprueba si el movimiento del stick supera la zona muerta configurada.
        // La zona muerta evita movimientos involuntarios causados por pequenas variaciones
        // del stick cuando el jugador no lo esta utilizando.
        // Si supera ese limite, agrega su valor a la direccion de movimiento.
        if (std::fabs(stick) > Config::GAMEPAD_DEADZONE) result.moveDirection += stick;

        // Comprueba si se mantiene presionado el boton izquierdo de la cruceta.
        // Si esta presionado, disminuye la direccion para mover hacia la izquierda.
        if (IsGamepadButtonDown(pad, GAMEPAD_BUTTON_LEFT_FACE_LEFT))  result.moveDirection -= 1.0f;

        // Comprueba si se mantiene presionado el boton derecho de la cruceta.
        // Si esta presionado, aumenta la direccion para mover hacia la derecha.
        if (IsGamepadButtonDown(pad, GAMEPAD_BUTTON_LEFT_FACE_RIGHT)) result.moveDirection += 1.0f;

        // Comprueba si se acaba de presionar el boton inferior de los botones frontales.
        // Si ocurre, activa la solicitud de disparo.
        if (IsGamepadButtonPressed(pad, GAMEPAD_BUTTON_RIGHT_FACE_DOWN)) result.shootPressed = true;
    }

    // Si se usan teclado y mando a la vez, la direccion no pasa de -1 a 1
    // Limita la direccion de movimiento para evitar valores superiores al rango permitido.
    // Esto tambien permite combinar entradas del teclado y del mando sin superar el limite.
    if (result.moveDirection > 1.0f)  result.moveDirection = 1.0f;

    // Limita la direccion inferior para impedir valores menores que -1.0.
    if (result.moveDirection < -1.0f) result.moveDirection = -1.0f;

    // Devuelve el resultado final con la direccion horizontal y el estado del disparo.
    return result;
}

// Comprueba si el jugador solicita confirmar una accion.
// Puede utilizar el teclado o el boton correspondiente del mando.
bool InputManager::isConfirmPressed() const
{
    // Devuelve true si se acaba de presionar ENTER.
    // Tambien devuelve true si el mando esta conectado y se presiono su boton de confirmacion.
    return IsKeyPressed(KEY_ENTER) ||
           (IsGamepadAvailable(Config::GAMEPAD_ID) &&
            IsGamepadButtonPressed(Config::GAMEPAD_ID, GAMEPAD_BUTTON_MIDDLE_RIGHT));
}

// Comprueba si el jugador solicita pausar la partida.
// Permite utilizar tanto el teclado como el mando.
bool InputManager::isPausePressed() const
{
    // Devuelve true si se acaba de presionar P.
    // Alternativamente, comprueba que el mando este conectado y que se haya presionado
    // el boton de pausa configurado.
    return IsKeyPressed(KEY_P) ||
           (IsGamepadAvailable(Config::GAMEPAD_ID) &&
            IsGamepadButtonPressed(Config::GAMEPAD_ID, GAMEPAD_BUTTON_MIDDLE_RIGHT));
}

// Comprueba si el jugador solicita reiniciar la partida.
bool InputManager::isRestartPressed() const
{
    // Permite reiniciar al presionar R.
    // Tambien acepta la entrada de confirmacion definida en isConfirmPressed().
    // Devuelve true si cualquiera de las dos condiciones se cumple.
    return IsKeyPressed(KEY_R) || isConfirmPressed();
}

// Comprueba si el jugador solicita regresar al menu.
bool InputManager::isMenuPressed() const
{
    // Devuelve true cuando se detecta una nueva pulsacion de la tecla M.
    return IsKeyPressed(KEY_M);
}

// Comprueba si el mando configurado esta conectado y disponible.
bool InputManager::isGamepadConnected() const
{
    // IsGamepadAvailable devuelve true cuando Raylib detecta el mando indicado.
    // Este resultado permite mostrar u ocultar el indicador de mando conectado en el HUD.
    return IsGamepadAvailable(Config::GAMEPAD_ID);
}
