import tkinter as tk

# --- CONFIGURACIÓN ---
TILE_SIZE = 16  # Lo aumenté un poco para que se vea mejor en la prueba
SCREEN_PX_WIDTH = 320
SCREEN_PX_HEIGHT = 240

sample_tilemap = [
    [0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0],
    [0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0],
    [0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0],
    [0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0],
    [0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0],
    [0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0],
    [0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0],
    [0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0],
    [0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0],
    [0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 0],
    [0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 2, 2, 0, 0, 2, 2, 0, 0, 0, 0, 3, 4, 3, 0],
    [0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 2, 2, 2, 0, 0, 2, 2, 2, 0, 0, 0, 0, 0, 0, 0],
    [0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 2, 2, 2, 2, 0, 0, 2, 2, 2, 2, 0, 0, 0, 0, 0, 0],
    [1, 1, 1, 1, 1, 1, 1, 0, 0, 1, 1, 1, 1, 1, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1],
    [1, 1, 1, 1, 1, 1, 1, 0, 0, 1, 1, 1, 1, 1, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1]
]

COLORES = {
    0: "#87CEEB", # Cielo
    1: "#795548", # Tierra
    2: "#9E9E9E", # Piedra
    3: "#4CAF50"  # Pasto
}


def obtener_rectangulos_pro(tilemap, indice_objetivo):
    filas = len(tilemap)
    cols = len(tilemap[0])
    
    visitados = [[False for _ in range(cols)] for _ in range(filas)]
    rects = []

    for y in range(filas):
        for x in range(cols):
            if tilemap[y][x] == indice_objetivo and not visitados[y][x]:
                # 1. Expandir horizontalmente todo lo posible
                ancho = 0
                while (x + ancho < cols and 
                       tilemap[y][x + ancho] == indice_objetivo and 
                       not visitados[y][x + ancho]):
                    ancho += 1
                
                # 2. Expandir verticalmente para ese ancho específico
                alto = 0
                while y + alto < filas:
                    es_valida = True
                    for k in range(ancho):
                        if (tilemap[y + alto][x + k] != indice_objetivo or 
                            visitados[y + alto][x + k]):
                            es_valida = False
                            break
                    if not es_valida:
                        break
                    alto += 1
                
                # 3. Marcar área como procesada
                for r in range(y, y + alto):
                    for c in range(x, x + ancho):
                        visitados[r][c] = True
                
                # 4. Guardar coordenadas (x1, y1, x2, y2)
                rects.append((x * TILE_SIZE, y * TILE_SIZE, 
                              (x + ancho) * TILE_SIZE, (y + alto) * TILE_SIZE))
    return rects

def main():
    root = tk.Tk()
    root.title("Visualizador de Algoritmo Pro")

    # Calculamos tamaño según el mapa
    canvas_w = len(sample_tilemap[0]) * TILE_SIZE
    canvas_h = len(sample_tilemap) * TILE_SIZE
    
    canvas = tk.Canvas(root, width=canvas_w, height=canvas_h, bg="white")
    canvas.pack(padx=20, pady=20)

    # Dibujamos el fondo primero (índice 0)
    # Lo agrupamos también para ser eficientes
    for idx in COLORES.keys():
        rectangulos = obtener_rectangulos_pro(sample_tilemap, idx)
        
        for r in rectangulos:
            # Dibujamos con un borde blanco para ver la separación de los bloques
            canvas.create_rectangle(r[0], r[1], r[2], r[3], 
                                    fill=COLORES[idx], 
                                    outline="white", 
                                    width=1)
            
            # Etiqueta opcional para ver el área
            print(f"Dibujando área para índice {idx}: {r}")

    info = tk.Label(root, text="Cada borde blanco indica una 'ventana' de dibujo única.")
    info.pack()

    root.mainloop()

if __name__ == "__main__":
    main()