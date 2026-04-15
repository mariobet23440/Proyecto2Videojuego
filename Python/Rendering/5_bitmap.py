import tkinter as tk
from PIL import Image, ImageTk

# --- CONFIGURACIÓN ---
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
SKY_COLOR           = "#87CEEB" # Celeste cielo

class Tilemap():
    def __init__(self, canvas: tk.Canvas, tilemap, tileset_path):
        self.canvas = canvas
        self.tilemap = tilemap
        self.tile_size = TILE_SIZE
        self.camera_x = 0
        self.scroll_speed = 4
        self.keys_pressed = {'a': False, 'd': False}
        
        # Cargar y recortar el Tileset
        self.tiles = self.load_tileset(tileset_path)
        
        map_pixel_width = len(self.tilemap[0]) * self.tile_size
        self.max_camera_x = map_pixel_width - SCREEN_PX_WIDTH

    def load_tileset(self, path):
        """Corta la imagen en piezas de 16x16"""
        full_img = Image.open(path)
        img_w, img_h = full_img.size
        tiles = []
        
        # Recorremos el bitmap de izquierda a derecha y arriba a abajo
        for y in range(0, img_h, self.tile_size):
            for x in range(0, img_w, self.tile_size):
                # Cortar el cuadrado
                box = (x, y, x + self.tile_size, y + self.tile_size)
                tile_img = full_img.crop(box)
                # Convertir a formato que Tkinter entienda
                tiles.append(ImageTk.PhotoImage(tile_img))
        return tiles

    def render_tilemap(self):
        self.canvas.delete("all")
        
        # Dibujar fondo celeste (el cielo)
        self.canvas.create_rectangle(0, 0, SCREEN_PX_WIDTH, SCREEN_PX_HEIGHT, fill=SKY_COLOR, outline="")

        start_col = int(self.camera_x // self.tile_size)
        offset_x = self.camera_x % self.tile_size

        N = int(SCREEN_PX_WIDTH / self.tile_size) + 1
        M = len(self.tilemap)

        for idy in range(M):
            for idx in range(N):
                map_x = start_col + idx
                
                # Validar que estemos dentro del mapa
                if map_x < len(self.tilemap[0]):
                    tile_index = self.tilemap[idy][map_x]
                    
                    # Si el índice es 0 (cielo), no dibujamos nada porque ya está el fondo celeste
                    if tile_index != 0:
                        x_pos = (idx * self.tile_size) - offset_x
                        y_pos = idy * self.tile_size
                        
                        # Dibujamos la imagen del tileset. 
                        # Nota: anchor="nw" hace que la coord sea la esquina superior izquierda
                        self.canvas.create_image(x_pos, y_pos, image=self.tiles[tile_index], anchor="nw")

    def key_press(self, event):
        if event.keysym.lower() in self.keys_pressed:
            self.keys_pressed[event.keysym.lower()] = True

    def key_release(self, event):
        if event.keysym.lower() in self.keys_pressed:
            self.keys_pressed[event.keysym.lower()] = False

    def update(self):
        moved = False
        if self.keys_pressed['a'] and self.camera_x > 0:
            self.camera_x -= self.scroll_speed
            moved = True
        if self.keys_pressed['d'] and self.camera_x < self.max_camera_x:
            self.camera_x += self.scroll_speed
            moved = True

        # Redibuja siempre para mantener fluidez o solo al mover
        if moved:
            self.render_tilemap()

        self.canvas.after(16, self.update)

def main():
    root = tk.Tk()
    root.title("Tileset Renderer")

    # Canvas con fondo negro por defecto, pero el render pondrá el celeste
    canvas = tk.Canvas(root, width=SCREEN_PX_WIDTH, height=SCREEN_PX_HEIGHT, bg="black", highlightthickness=0)
    canvas.pack(padx=20, pady=20)

    # Asegúrate de que el archivo de imagen esté en la misma carpeta
    # o cambia "tileset.png" por el nombre de tu archivo
    try:
        app = Tilemap(canvas, sample_tilemap, "C:\Electronica Digital 2\Proyecto2Videojuego\Python\Smbtiles.png")
        app.render_tilemap()
        
        root.bind('<KeyPress>', app.key_press)
        root.bind('<KeyRelease>', app.key_release)
        app.update()
        
    except Exception as e:
        print(f"Error: Asegúrate de tener la imagen 'tileset.png' y la librería Pillow instalada.\n{e}")

    root.mainloop()

if __name__ == "__main__":
    main()