#Prueba Interfaz en Pyhton
import customtkinter as ctk
from PIL import Image, ImageTk

class MotorControlApp(ctk.CTk):
    def __init__(self):
        super().__init__()

        self.configure(fg_color="#1f3d28")  # Color de fondo oscuro verde

        self.title("Control de Motor")
        self.geometry("500x600")

        # Crear el panel superior que contendrá el logo
        self.create_top_panel()

        # Layout y demás elementos
        self.create_motor_selection()
        self.create_input_fields()
        self.create_led_display()
        self.create_status_section()

    def create_top_panel(self):
        # Crear un marco (panel) superior que ocupe todo el ancho de la ventana
        self.top_panel = ctk.CTkFrame(self, fg_color="#1f3d28")  # Establecer color de fondo del panel superior
        self.top_panel.grid(row=0, column=0, columnspan=2, pady=0, padx=0, sticky="ew")

        # Cargar el logo
        self.load_logo()

    def load_logo(self):
        # Cargar el logo
        logo_path = "D:\Python_Proyectos\INTERFAZ_LEDs\logocinves_bco.png"  # Ruta de tu logo
        self.logo_image = Image.open(logo_path).convert("RGBA")

        # Ajustar el tamaño del logo para que ocupe todo el ancho de la ventana (ancho dinámico)
        self.logo_image = self.logo_image.resize((self.winfo_width(), 100), Image.ADAPTIVE)  # 100 es la altura fija
        self.logo_tk = ImageTk.PhotoImage(self.logo_image)

        # Crear una etiqueta para mostrar el logo dentro del panel superior
        self.logo_label = ctk.CTkLabel(self.top_panel, image=self.logo_tk, text="", font=("Arial", 14, "bold"), text_color="#ffffff")
        self.logo_label.grid(row=0, column=0, columnspan=55, pady=10, padx=10, sticky="ew")

        # Variables
        self.motor_var = ctk.StringVar(value="1")
        self.direction_var = ctk.StringVar(value="N")
        self.repetitions_var = ctk.StringVar(value="0")
        self.open_time_var = ctk.StringVar(value="0")
        self.close_time_var = ctk.StringVar(value="0")
        self.status_var = ctk.StringVar(value="Esperando...")
        self.command_var = ctk.StringVar(value="")

        # LED states
        self.led_states = [ctk.BooleanVar(value=False) for _ in range(9)]

        # Layout
        self.create_led_display()
        self.create_motor_selection()
        self.create_input_fields()
        self.create_status_section()

    def create_motor_selection(self):
        # Número de motor
        ctk.CTkLabel(self, text="Número de Motor (M#):", text_color="#ffffff", fg_color="#1f3d28").grid(row=1, column=0, pady=5, padx=10, sticky="w")
        self.motor_menu = ctk.CTkOptionMenu(self, values=[str(i) for i in range(1, 10)], variable=self.motor_var, command=self.update_leds)
        self.motor_menu.grid(row=1, column=1, pady=5, padx=10, sticky="w")

    def create_input_fields(self):
        # Dirección con botones
        ctk.CTkLabel(self, text="Dirección (D/I/N):", text_color="#ffffff", fg_color="#1f3d28").grid(row=2, column=0, pady=5, padx=10, sticky="w")
        
        direction_frame = ctk.CTkFrame(self, fg_color="#1f3d28")
        direction_frame.grid(row=2, column=1, pady=5, padx=10, sticky="w")

        self.direction_d_button = ctk.CTkButton(direction_frame, text="Derecha (D)", command=lambda: self.set_direction("D"), fg_color="#18a9b1", text_color="#ffffff")
        self.direction_d_button.grid(row=0, column=0, padx=5)

        self.direction_i_button = ctk.CTkButton(direction_frame, text="Izquierda (I)", command=lambda: self.set_direction("I"), fg_color="#18a9b1", text_color="#ffffff")
        self.direction_i_button.grid(row=0, column=1, padx=5)

        self.direction_n_button = ctk.CTkButton(direction_frame, text="Neutral (N)", command=lambda: self.set_direction("N"), fg_color="#18a9b1", text_color="#ffffff")
        self.direction_n_button.grid(row=0, column=2, padx=5)

        # Repeticiones
        ctk.CTkLabel(self, text="Número de repeticiones (máx. 3 cifras):", text_color="#ffffff", fg_color="#1f3d28").grid(row=3, column=0, pady=5, padx=10, sticky="w")
        self.repetitions_entry = ctk.CTkEntry(self, textvariable=self.repetitions_var)
        self.repetitions_entry.grid(row=3, column=1, pady=5, padx=10, sticky="w")
        self.repetitions_entry.bind("<KeyRelease>", lambda e: self.limit_input(self.repetitions_var, 3))

        # Tiempo abierto
        ctk.CTkLabel(self, text="Tiempo abierto (máx. 4 cifras, s):", text_color="#ffffff", fg_color="#1f3d28").grid(row=4, column=0, pady=5, padx=10, sticky="w")
        self.open_time_entry = ctk.CTkEntry(self, textvariable=self.open_time_var)
        self.open_time_entry.grid(row=4, column=1, pady=5, padx=10, sticky="w")
        self.open_time_entry.bind("<KeyRelease>", lambda e: self.limit_input(self.open_time_var, 4))

        # Tiempo cerrado
        ctk.CTkLabel(self, text="Tiempo cerrado (máx. 4 cifras, s):", text_color="#ffffff", fg_color="#1f3d28").grid(row=5, column=0, pady=5, padx=10, sticky="w")
        self.close_time_entry = ctk.CTkEntry(self, textvariable=self.close_time_var)
        self.close_time_entry.grid(row=5, column=1, pady=5, padx=10, sticky="w")
        self.close_time_entry.bind("<KeyRelease>", lambda e: self.limit_input(self.close_time_var, 4))

        # Botón para enviar datos
        self.send_button = ctk.CTkButton(self, text="Enviar a ESP32", command=self.process_data, fg_color="#18a9b1", text_color="#ffffff")
        self.send_button.grid(row=6, column=0, columnspan=2, pady=20, padx=10, sticky="w")

    def create_led_display(self):
        # LED Display con scroll
        ctk.CTkLabel(self, text="Estado de los motores:", text_color="#ffffff", fg_color="#1f3d28").grid(row=7, column=0, pady=5, padx=10, sticky="w")
        
        led_frame = ctk.CTkScrollableFrame(self, height=200, fg_color="#18a9b1")
        led_frame.grid(row=8, column=0, columnspan=2, pady=10, padx=10, sticky="w")

        for i in range(9):
            ctk.CTkLabel(led_frame, text=f"Motor {i + 1}", text_color="#ffffff", fg_color="#18a9b1").grid(row=i, column=0, padx=10, pady=5, sticky="w")
            led = ctk.CTkSwitch(led_frame, text="", variable=self.led_states[i], state="disabled")
            led.grid(row=i, column=1, padx=10, pady=5, sticky="w")

    def create_status_section(self):
        # Estado del motor
        ctk.CTkLabel(self, text="Estado del Motor:", text_color="#ffffff", fg_color="#1f3d28").grid(row=9, column=0, pady=5, padx=10, sticky="w")
        self.status_label = ctk.CTkLabel(self, textvariable=self.status_var, text_color="#ffffff", fg_color="#1f3d28")
        self.status_label.grid(row=9, column=1, pady=5, padx=10, sticky="w")

        # Comando enviado
        ctk.CTkLabel(self, text="Cadena enviada a ESP32:", text_color="#ffffff", fg_color="#1f3d28").grid(row=10, column=0, pady=5, padx=10, sticky="w")
        self.command_display = ctk.CTkEntry(self, textvariable=self.command_var, state="readonly", width=400, fg_color="#ffffff")
        self.command_display.grid(row=10, column=1, pady=5, padx=10, sticky="w")

    def set_direction(self, direction):
        """Actualizar la dirección cuando se presiona un botón."""
        self.direction_var.set(direction)

    def limit_input(self, var, max_length):
        value = var.get()
        if len(value) > max_length:
            var.set(value[:max_length])

    def update_leds(self, selected_motor):
        # Actualizar estado de los LEDs
        for i in range(9):
            self.led_states[i].set(str(i + 1) == selected_motor)

    def process_data(self):
        motor = self.motor_var.get()
        direction = self.direction_var.get()
        repetitions = self.repetitions_var.get()
        open_time = self.open_time_var.get()
        close_time = self.close_time_var.get()

        try:
            repetitions = int(repetitions)
            open_time = int(open_time)
            close_time = int(close_time)

            if open_time > 0 and close_time > 0 and repetitions > 0:
                task = "B"
            elif open_time > 0 and close_time == 0 and repetitions == 0:
                task = "C"
            elif open_time == 0 and close_time == 0 and repetitions == 0:
                task = "E"
            else:
                task = "A"

            command = f"M{motor}T{task}{direction}{repetitions:03d}{open_time:04d}{close_time:04d}"
            self.status_var.set(f"Comando enviado: {command}")
            self.command_var.set(command)
        except ValueError as e:
            self.status_var.set(f"Error: {e}")
