import tkinter as tk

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

SCREEN_PX_WIDTH     = 320
SCREEN_PX_HEIGHT    = 240
TILE_SIZE           = 16
COLORES = {
    0: "#FFFFFF", # Negro (Cielo) - Nota: #FFFFFF es blanco, asumo que quieres el fondo blanco de momento
    1: "#C5E1A5", # Verde claro (Suelo)
    2: "#9CCC65", # Verde montaña (Estructura)
    3: "#4CAF50", # Verde plataforma
    4: "#2E7D32"  # Verde oscuro centro plataforma
}

class Tilemap():
    def __init__(self, canvas : tk.Canvas, tilemap, colors : dict):
        self.screen_px_width   = SCREEN_PX_WIDTH
        self.screen_px_height  = SCREEN_PX_HEIGHT
        self.tile_width        = TILE_SIZE
        self.tile_height       = TILE_SIZE
        self.tilemap           = tilemap
        self.colors            = colors
        self.canvas            = canvas
        self.start_column      = 0 # Guardamos el estado de la cámara aquí

    def render_tilemap(self):
        # ¡IMPORTANTE! Limpiar el canvas antes de dibujar para no consumir memoria infinita
        self.canvas.delete("all")

        N = int(self.screen_px_width / self.tile_width)
        M = int(self.screen_px_height / self.tile_height)

        for idy in range(M):
            for idx in range(N):
                # Las coordenadas en la PANTALLA son fijas
                x1 = idx * self.tile_width
                x2 = (idx + 1) * self.tile_width
                y1 = idy * self.tile_height
                y2 = (idy + 1) * self.tile_height
                
                # Las coordenadas en el MAPA se desplazan con start_column
                map_x = idx + self.start_column

                # Comprobamos que no nos salgamos de la lista para evitar errores (IndexError)
                if map_x < len(self.tilemap[idy]):
                    tile_color = self.colors[self.tilemap[idy][map_x]]
                else:
                    tile_color = self.colors[0] # Color por defecto si se sale de los límites
                
                # outline="" quita el borde negro de los cuadrados para que parezca un juego de verdad
                self.canvas.create_rectangle(x1, y1, x2, y2, fill=tile_color, outline="")

    # Controles de movimiento
    def move_left(self, event):
        if self.start_column > 0:
            self.start_column -= 1
            self.render_tilemap()

    def move_right(self, event):
        # Calculamos el límite derecho para que la cámara no se salga del mapa
        visible_tiles_x = int(self.screen_px_width / self.tile_width)
        max_col = len(self.tilemap[0]) - visible_tiles_x
        
        if self.start_column < max_col:
            self.start_column += 1
            self.render_tilemap()


def main():
    root = tk.Tk()
    root.title("Emulador de Tilemap")

    # Ajusté el tamaño del canvas a tus constantes para que funcione como un "viewport" exacto
    canvas = tk.Canvas(root, width=SCREEN_PX_WIDTH, height=SCREEN_PX_HEIGHT, bg="white")
    canvas.pack(padx=20, pady=20)

    tilemap = Tilemap(canvas, sample_tilemap, COLORES)
    tilemap.render_tilemap() # Render inicial

    # Bindeamos las teclas 'a' y 'd' a las funciones de movimiento
    root.bind('<a>', tilemap.move_left)
    root.bind('<d>', tilemap.move_right)

    root.mainloop()

if __name__ == "__main__":
    main()