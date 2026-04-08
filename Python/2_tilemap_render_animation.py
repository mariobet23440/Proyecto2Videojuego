import tkinter as tk
import time

# ... (Mantenemos sample_tilemap y constantes iguales al código anterior) ...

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

SCREEN_PX_WIDTH = 320
SCREEN_PX_HEIGHT = 240
TILE_SIZE = 16
COLORES = {0: "#000000", 1: "#C5E1A5", 2: "#9CCC65", 3: "#4CAF50", 4: "#2E7D32"}

class Tilemap():
    def __init__(self, canvas : tk.Canvas, tilemap, colors : dict):
        self.tilemap = tilemap
        self.colors = colors
        self.canvas = canvas

    def render_animado(self):
        """Dibuja el mapa tile por tile con una pequeña pausa."""
        self.canvas.delete("all")
        
        # Obtenemos dimensiones basadas en la matriz
        rows = len(self.tilemap)
        cols = len(self.tilemap[0])

        for idy in range(rows):
            for idx in range(cols):
                # Calcular coordenadas
                x1, y1 = idx * TILE_SIZE, idy * TILE_SIZE
                x2, y2 = x1 + TILE_SIZE, y1 + TILE_SIZE
                
                # Obtener color
                color_id = self.tilemap[idy][idx]
                tile_color = self.colors.get(color_id, "#FF00FF") # Magenta si falla
                
                # Dibujar el tile
                self.canvas.create_rectangle(x1, y1, x2, y2, fill=tile_color, outline="#333333")
                
                # --- TRUCO PARA LA ANIMACIÓN ---
                # 1. Actualizamos el canvas para que el usuario vea el nuevo rectángulo
                self.canvas.update()
                # 2. Dormimos un poquito (0.01 segundos por tile)
                time.sleep(0.01)

def main():
    root = tk.Tk()
    root.title("Animación de Renderizado")

    canvas = tk.Canvas(root, width=SCREEN_PX_WIDTH + 100, height=SCREEN_PX_HEIGHT, bg="white")
    canvas.pack(padx=10, pady=10)

    engine = Tilemap(canvas, sample_tilemap, COLORES)
    
    # Botón para iniciar la animación
    btn = tk.Button(root, text="Iniciar Renderizado", command=engine.render_animado)
    btn.pack(pady=5)

    root.mainloop()

if __name__ == "__main__":
    main()