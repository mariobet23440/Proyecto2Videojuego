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
teclas = {'w': False, 'a': False, 's': False, 'd': False, "f" : False}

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

print("CONTROLES ACTIVOS: W, A, S, D, F | SALIR: ESC")

try:
    while listener.running:
        # Calculamos la máscara de bits según tus #define
        # KEY_UP (1), KEY_DOWN (2), KEY_LEFT (4), KEY_RIGHT (8)
        estado = 0
        if teclas['w']: estado |= 1  # Bit 0
        if teclas['s']: estado |= 2  # Bit 1
        if teclas['a']: estado |= 4  # Bit 2
        if teclas['d']: estado |= 8  # Bit 3
        if teclas['f']: estado |= 16  # Bit 3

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