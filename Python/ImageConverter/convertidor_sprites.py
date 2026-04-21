import os
from PIL import Image

# Configuración
FOLDER_PATH = "./SD_CARD_ASSETS"  
OUTPUT_PATH = "./SD_BINARIOS"     

def convert_to_bin_5byte(image_path, output_path):
    img = Image.open(image_path).convert("RGB")
    filename = os.path.basename(image_path)
    
    # --- LÓGICA DE DETECCIÓN DE FRAMES ---
    try:
        # Extraer el número después de "_f" (ej: MENU1_f1.jpg -> 1)
        frames = int(filename.split("_f")[-1].split(".")[0])
    except:
        frames = 1
        print(f"[!] Aviso: {filename} no tiene formato '_fX', usando 1 frame.")

    total_w, h = img.size
    w_frame = total_w // frames  

    # Cabecera de 5 bytes (Big Endian para consistencia con el bus de datos)
    header = bytearray([
        (w_frame >> 8) & 0xFF, # Byte 0: Ancho High
        w_frame & 0xFF,        # Byte 1: Ancho Low
        (h >> 8) & 0xFF,       # Byte 2: Alto High
        h & 0xFF,              # Byte 3: Alto Low
        frames & 0xFF          # Byte 4: Cantidad de Frames
    ])

    pixel_data = bytearray()
    for y in range(h):
        for x in range(total_w):
            r, g, b = img.getpixel((x, y))
            # Conversión a RGB565
            rgb565 = ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3)
            # Guardamos en Big Endian (MSB primero)
            pixel_data.append((rgb565 >> 8) & 0xFF)
            pixel_data.append(rgb565 & 0xFF)

    with open(output_path, "wb") as f:
        f.write(header)
        f.write(pixel_data)
    
    print(f"[OK] {filename} -> {os.path.basename(output_path)} (W:{w_frame} H:{h} F:{frames})")

if __name__ == "__main__":
    if not os.path.exists(OUTPUT_PATH): os.makedirs(OUTPUT_PATH)

    for root, dirs, files in os.walk(FOLDER_PATH):
        for file in files:
            if file.lower().endswith((".png", ".jpg", ".jpeg")):
                relative_path = os.path.relpath(root, FOLDER_PATH)
                target_dir = os.path.join(OUTPUT_PATH, relative_path)
                if not os.path.exists(target_dir): os.makedirs(target_dir)

                input_file = os.path.join(root, file)
                
                # Forzar formato 8.3: Nombre corto y en MAYÚSCULAS
                name_part = file.split("_f")[0].upper()[:8] 
                output_file = os.path.join(target_dir, name_part + ".BIN")

                convert_to_bin_5byte(input_file, output_file)