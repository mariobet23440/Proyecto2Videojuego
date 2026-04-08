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

# --- FUNCIÓN DE OPTIMIZACIÓN (BATCHING) ---
def obtener_rectangulos_optimizados(tilemap, indice_objetivo):
    filas = len(tilemap)
    cols = len(tilemap[0])
    visitados = [[False for _ in range(cols)] for _ in range(filas)]
    rectangulos = []

    for y in range(filas):
        for x in range(cols):
            if tilemap[y][x] == indice_objetivo and not visitados[y][x]:
                # 1. Expandir horizontalmente
                ancho = 0
                while (x + ancho < cols and 
                       tilemap[y][x + ancho] == indice_objetivo and 
                       not visitados[y][x + ancho]):
                    ancho += 1
                
                # 2. Expandir verticalmente (manteniendo ese ancho)
                alto = 1
                while y + alto < filas:
                    fila_valida = True
                    for k in range(ancho):
                        if (tilemap[y + alto][x + k] != indice_objetivo or 
                            visitados[y + alto][x + k]):
                            fila_valida = False
                            break
                    if fila_valida:
                        alto += 1
                    else:
                        break
                
                # Marcar tiles procesados
                for r in range(y, y + alto):
                    for c in range(x, x + ancho):
                        visitados[r][c] = True
                
                # Guardar coordenadas finales
                rectangulos.append((x * TILE_SIZE, y * TILE_SIZE, 
                                    (x + ancho) * TILE_SIZE, (y + alto) * TILE_SIZE))
    return rectangulos

# --- APLICACIÓN PRINCIPAL ---
class App:
    def __init__(self, root):
        self.root = root
        self.root.title("Optimización de Renderizado")
        
        self.canvas = tk.Canvas(root, width=SCREEN_PX_WIDTH, height=SCREEN_PX_HEIGHT, bg="white")
        self.canvas.pack(padx=20, pady=20)
        
        self.label_info = tk.Label(root, text="Presiona el botón para renderizar con optimización", font=("Arial", 10))
        self.label_info.pack()

        self.btn = tk.Button(root, text="Renderizar Optimizado", command=self.render)
        self.btn.pack(pady=10)

    def render(self):
        self.canvas.delete("all")
        total_rects_dibujados = 0
        total_tiles_originales = len(sample_tilemap) * len(sample_tilemap[0])

        # Procesamos cada color
        for indice, color in COLORES.items():
            rects_optimizados = obtener_rectangulos_optimizados(sample_tilemap, indice)
            
            for r in rects_optimizados:
                # Dibujamos el rectángulo grande
                # Puse outline="black" para que veas cómo se agruparon
                self.canvas.create_rectangle(r[0], r[1], r[2], r[3], fill=color, outline="#444444")
                total_rects_dibujados += 1

        self.label_info.config(
            text=f"Tiles originales: {total_tiles_originales} | Rectángulos dibujados: {total_rects_dibujados}\n"
                 f"¡Reducción del {100 - (total_rects_dibujados/total_tiles_originales*100):.1f}% en llamadas de dibujo!"
        )

if __name__ == "__main__":
    root = tk.Tk()
    app = App(root)
    root.mainloop()