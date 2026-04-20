import serial
import time
from pynput import keyboard

# --- Configuración UART ---
PUERTO = 'COM10' 
BAUDIOS = 115200

try:
    # Agregamos write_timeout para evitar que el script se congele si el cable se suelta
    ser = serial.Serial(PUERTO, BAUDIOS, timeout=0.1, write_timeout=0.1)
    print(f"Conectado a {PUERTO} a {BAUDIOS} baudios.")
except Exception as e:
    print(f"ERROR: No se pudo abrir el puerto. Verifica que no esté en uso por otro programa.\n{e}")
    exit()

# Diccionario para rastrear el estado de cada tecla
teclas = {'w': False, 'a': False, 'd': False, "f": False,
          "j": False, "i": False, "l": False, "p": False}

def on_press(key):
    try:
        char = key.char.lower()
        if char in teclas:
            teclas[char] = True
    except AttributeError:
        pass

def on_release(key):
    try:
        char = key.char.lower()
        if char in teclas:
            teclas[char] = False
    except AttributeError:
        if key == keyboard.Key.esc:
            return False

# Iniciar el escucha en segundo plano
listener = keyboard.Listener(on_press=on_press, on_release=on_release)
listener.start()

print("CONTROLES JUGADOR 1: W, A, D, F | SALIR: ESC")
print("CONTROLES JUGADOR 2: J, I, L, P | SALIR: ESC")

try:
    while listener.running:
        # Calculamos la máscara de bits según tus #define
        # KEY_UP (1), KEY_DOWN (2), KEY_LEFT (4), KEY_RIGHT (8)
        estado = 0
        if teclas['w']: estado |= 1  # Bit 0
        if teclas['a']: estado |= 2  # Bit 1
        if teclas['d']: estado |= 4  # Bit 3
        if teclas['f']: estado |= 8  # Bit 
        if teclas['i']: estado |= 16  # Bit 0
        if teclas['j']: estado |= 32  # Bit 1
        if teclas['l']: estado |= 64  # Bit 3
        if teclas['p']: estado |= 128  # Bit 

        # ENVIAR COMO BYTE PURO
        # bytes([estado]) convierte el número 5 en el binario 00000101
        ser.write(bytes([estado]))
        
        # Esperamos 20ms para una respuesta suave de 50Hz
        time.sleep(0.02)

except Exception as e:
    print(f"Error durante la ejecución: {e}")
finally:
    ser.close()
    print("\nPuerto cerrado correctamente.")