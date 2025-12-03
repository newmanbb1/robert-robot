from flask import Flask, render_template
from flask_socketio import SocketIO, emit
import serial
import threading
import time
import csv
from datetime import datetime
import math # <--- NECESARIO PARA EL MAPA

# --- CONFIGURACIÓN ---
SERIAL_PORT = 'COM6'  # <--- ¡REVISA QUE SEA TU PUERTO!
BAUD_RATE = 9600

app = Flask(__name__)
app.config['SECRET_KEY'] = 'secret!'
socketio = SocketIO(app, cors_allowed_origins="*")

# --- VARIABLES DE NAVEGACIÓN (ODOMETRÍA) ---
robot_x = 0.0
robot_y = 0.0
robot_theta = 0.0 # Ángulo hacia donde mira el robot
last_time = 0

# CALIBRACIÓN VIRTUAL (Ajusta esto si el mapa se dibuja raro)
# Factor para convertir la velocidad PWM (0-110) a "distancia en el mapa"
VIRTUAL_SPEED_FACTOR = 0.5 
# Ancho virtual entre ruedas (afecta qué tan rápido gira en el mapa)
ROBOT_WIDTH_VIRTUAL = 25.0 

thread = None
thread_lock = threading.Lock()

# Nombre del archivo CSV
filename = f"Mision_MAPA_{datetime.now().strftime('%Y-%m-%d_%H-%M-%S')}.csv"

# Crear encabezados del Excel
try:
    with open(filename, mode='w', newline='') as file:
        writer = csv.writer(file)
        writer.writerow(["Tiempo", "Distancia", "Pos_X", "Pos_Y", "Nota"])
    print(f"--- GRABANDO MISIÓN EN: {filename} ---")
except: pass

def background_thread():
    global robot_x, robot_y, robot_theta, last_time
    print("--- BUSCANDO ARDUINO... ---")
    
    arduino_conectado = False
    try:
        arduino = serial.Serial(SERIAL_PORT, BAUD_RATE, timeout=1)
        time.sleep(2) # Esperar reinicio
        arduino_conectado = True
        last_time = time.time()
        print("--- CONECTADO Y RECIBIENDO DATOS ---")
    except:
        print(f"ERROR: No se encuentra Arduino en {SERIAL_PORT}")

    while arduino_conectado:
        if arduino.in_waiting > 0:
            try:
                line = arduino.readline().decode('utf-8', errors='ignore').strip()
                # Buscamos paquete de 4 datos: <T, Dist, VI, VD>
                if line.startswith('<') and line.endswith('>'):
                    parts = line[1:-1].split(',')
                    
                    if len(parts) == 4:
                        t_arduino = parts[0]
                        dist_sensor = float(parts[1])
                        vel_L = int(parts[2])
                        vel_R = int(parts[3])
                        
                        # --- CÁLCULO DE POSICIÓN (ODOMETRÍA) ---
                        current_time = time.time()
                        dt = current_time - last_time
                        last_time = current_time

                        # 1. Velocidad Lineal (Promedio)
                        v_linear = ((vel_L + vel_R) / 2) * VIRTUAL_SPEED_FACTOR
                        
                        # 2. Velocidad Angular (Giro)
                        # Si R > L, gira izquierda. Si L > R, gira derecha.
                        v_angular = ((vel_R - vel_L) / ROBOT_WIDTH_VIRTUAL) 

                        # 3. Trigonometría (Nueva Posición)
                        robot_theta += v_angular * dt
                        robot_x += v_linear * math.cos(robot_theta) * dt
                        robot_y += v_linear * math.sin(robot_theta) * dt

                        # --- ENVIAR A LA WEB (JSON) ---
                        socketio.emit('update_sensor', {
                            'time': t_arduino, 
                            'distance': dist_sensor,
                            'x': robot_x,   # <--- ESTO FALTABA ANTES
                            'y': robot_y    # <--- ESTO FALTABA ANTES
                        })
                        
                        # Guardar en Excel
                        try:
                            with open(filename, mode='a', newline='') as file:
                                writer = csv.writer(file)
                                nota = "Normal"
                                if dist_sensor > 20: nota = "Hueco"
                                elif dist_sensor < 5: nota = "Obstaculo"
                                writer.writerow([t_arduino, dist_sensor, "{:.2f}".format(robot_x), "{:.2f}".format(robot_y), nota])
                        except: pass
                        
            except Exception as e:
                print(f"Error procesando datos: {e}")
        
        socketio.sleep(0.01)

@app.route('/')
def index():
    return render_template('index.html')

@socketio.on('connect')
def test_connect():
    global thread
    with thread_lock:
        if thread is None:
            thread = socketio.start_background_task(background_thread)

if __name__ == '__main__':
    print("INICIANDO SERVIDOR DE MAPEO...")
    socketio.run(app, debug=True)