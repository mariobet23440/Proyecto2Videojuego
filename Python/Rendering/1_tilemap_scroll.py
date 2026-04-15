import tkinter as tk

sample_tilemap = [
    [00, 00, 00, 00, 00, 00, 00, 00, 00, 00, 00, 00, 00, 00, 00, 00, 00, 00, 00, 00, 00, 00, 00, 00, 00, 00],
    [00, 00, 00, 00, 00, 00, 00, 00, 00, 00, 00, 00, 00, 00, 00, 00, 00, 00, 00, 00, 00, 00, 00, 00, 00, 00],
    [00, 00, 00, 00, 00, 00, 00, 00, 00, 00, 00, 00, 00, 00, 00, 00, 00, 00, 00, 00, 00, 00, 00, 00, 00, 00],
    [00, 00, 00, 00, 00, 00, 00, 00, 00, 00, 00, 00, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0],
    [0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0],
    [0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0],
    [0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0],
    [0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0],
    [0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0],
    [0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 75, 0, 0, 75, 0, 0, 0, 0, 0, 0, 0, 0, 0],
    [0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 75, 75, 0, 0, 75, 75, 0, 0, 0, 0, 3, 4, 3, 0],
    [0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 75, 75, 75, 0, 0, 75, 75, 75, 0, 0, 0, 0, 0, 0, 0],
    [0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 75, 75, 75, 75, 0, 0, 75, 75, 75, 75, 00, 00, 00, 00, 00, 00],
    [1, 1, 1, 1, 1, 1, 1, 00, 00, 1, 1, 1, 1, 1, 00, 00, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1],
    [1, 1, 1, 1, 1, 1, 1, 00, 00, 1, 1, 1, 1, 1, 00, 00, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1]
]

SCREEN_PX_WIDTH     = 320
SCREEN_PX_HEIGHT    = 240
TILE_SIZE           = 16
COLORES = {
    0: "#FFFFFF", # Azul cielo (lo cambié para que el borde extra se note mejor si hay error)
    1: "#C5E1A5",
    2: "#9CCC65",
    3: "#4CAF50",
    4: "#2E7D32" 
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
        
        # --- NUEVO ESTADO DE CÁMARA Y CONTROLES ---
        self.camera_x = 0 
        self.scroll_speed = 3 # Píxeles que se mueve por fotograma
        
        # Diccionario para saber qué teclas están presionadas actualmente
        self.keys_pressed = {'a': False, 'd': False}
        
        # Límite máximo de la cámara en píxeles (ancho total del mapa menos el ancho de la pantalla)
        map_pixel_width = len(self.tilemap[0]) * self.tile_width
        self.max_camera_x = map_pixel_width - self.screen_px_width

    def render_tilemap(self):
        self.canvas.delete("all")

        # ¿En qué columna de la matriz estamos? (Ej: cámara en px 18 -> columna 1)
        start_col = int(self.camera_x // self.tile_width)
        
        # ¿Cuántos píxeles de desfase hay dentro de ese tile? (Ej: cámara en px 18 -> desfase de 2 px)
        offset_x = self.camera_x % self.tile_width

        # Sumamos +1 a N para dibujar una columna extra que se asomará por la derecha
        N = int(self.screen_px_width / self.tile_width) + 1
        M = int(self.screen_px_height / self.tile_height)

        for idy in range(M):
            for idx in range(N):
                # Restamos el offset_x para que toda la pantalla se deslice suavemente a la izquierda
                x1 = (idx * self.tile_width) - offset_x
                x2 = x1 + self.tile_width
                y1 = idy * self.tile_height
                y2 = y1 + self.tile_height
                
                map_x = start_col + idx

                if map_x < len(self.tilemap[idy]):
                    tile_color = self.colors[self.tilemap[idy][map_x]]
                else:
                    tile_color = self.colors[0]
                
                self.canvas.create_rectangle(x1, y1, x2, y2, fill=tile_color, outline="")

    # --- FUNCIONES PARA REGISTRAR LAS TECLAS ---
    def key_press(self, event):
        if event.keysym in self.keys_pressed:
            self.keys_pressed[event.keysym] = True

    def key_release(self, event):
        if event.keysym in self.keys_pressed:
            self.keys_pressed[event.keysym] = False

    # --- GAME LOOP (BUCLE PRINCIPAL) ---
    def update(self):
        moved = False
        
        # Si la tecla 'a' está mantenida y no hemos chocado con el lado izquierdo
        if self.keys_pressed['a']:
            self.camera_x -= self.scroll_speed
            if self.camera_x < 0:
                self.camera_x = 0
            moved = True
            
        # Si la tecla 'd' está mantenida y no hemos chocado con el lado derecho
        if self.keys_pressed['d']:
            self.camera_x += self.scroll_speed
            if self.camera_x > self.max_camera_x:
                self.camera_x = self.max_camera_x
            moved = True

        # Solo redibujamos si hubo movimiento para ahorrar recursos
        if moved:
            self.render_tilemap()

        # Tkinter ejecuta esta función de nuevo en 16 milisegundos (aprox 60 Fotogramas Por Segundo)
        self.canvas.after(16, self.update)


def main():
    root = tk.Tk()
    root.title("Emulador con Smooth Scrolling")

    canvas = tk.Canvas(root, width=SCREEN_PX_WIDTH, height=SCREEN_PX_HEIGHT, bg="black")
    canvas.pack(padx=20, pady=20)

    tilemap = Tilemap(canvas, sample_tilemap, COLORES)
    tilemap.render_tilemap()

    # Bindeamos KeyPress (presionar) y KeyRelease (soltar)
    root.bind('<KeyPress>', tilemap.key_press)
    root.bind('<KeyRelease>', tilemap.key_release)

    # Iniciamos el motor del juego
    tilemap.update()

    root.mainloop()

if __name__ == "__main__":
    main()