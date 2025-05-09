#include <iostream>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <chrono>
#include <atomic>
#include <queue>
#include <string>

using namespace std;

const int UMBRAL_SEGURIDAD = 50;   // Constante configurable para el umbral de distancia (en cm)

mutex mtx;                      // Mutex para proteger acceso a variables compartidas
condition_variable cv_sensor;      // Condition variable para notificar al sensor
condition_variable cv_actuador;    // Condition variable para notificar al actuador

queue<int> cola_distancias;      // Cola para comunicación entre sensor y actuador

int distancia_actual = 0;           
int distancia_ultimo_obstaculo = 0; 
string estado_motor = "AVANZANDO";  

atomic<bool> ejecutar(true);

// Función del hilo sensor que simula lecturas periódicas de distancia
void sensor() {
    while (ejecutar) {
        int nueva_distancia = rand() % 150 + 1;  // Número entre 10 y 150
        
        {
            lock_guard<mutex> lock(mtx);
            distancia_actual = nueva_distancia;
            cola_distancias.push(nueva_distancia);
            cout << "\n[Sensor] Distancia detectada: " << nueva_distancia << " cm\n";
        }
        
        // Notificar al actuador que hay nuevos datos disponibles
        cv_actuador.notify_one();
        
        this_thread::sleep_for(chrono::seconds(1));
    }
}

// Función del hilo actuador que controla el motor basado en las lecturas del sensor
void actuador() {
    while (ejecutar) {
        unique_lock<mutex> lock(mtx);
        cv_actuador.wait(lock, [] { return !cola_distancias.empty() || !ejecutar; });
        
        if (!ejecutar) break;
        
        // Obtener la distancia más reciente
        int distancia = cola_distancias.front();
        cola_distancias.pop();
        lock.unlock();
        
        string nuevo_estado;
        if (distancia < UMBRAL_SEGURIDAD) {
            nuevo_estado = "DETENIDO";
            cout << "[Actuador] Obstrucción detectada. Deteniendo motor.\n";
            
            // Actualizar estado protegido por mutex
            lock_guard<mutex> lock(mtx);
            distancia_ultimo_obstaculo = distancia;
            estado_motor = nuevo_estado;
        } else {
            nuevo_estado = "AVANZANDO";
            cout << "[Actuador] Distancia segura. Avanzando.\n";
            
            // Actualizar estado protegido por mutex
            lock_guard<mutex> lock(mtx);
            estado_motor = nuevo_estado;
        }
        
        this_thread::sleep_for(chrono::seconds(1));
    }
}

// Función del hilo logger que muestra el estado del sistema cada 2 segundos
void logger() {
    while (ejecutar) {
        this_thread::sleep_for(chrono::seconds(2));

        // Bloquear mutex para acceder a variables compartidas
        lock_guard<mutex> lock(mtx);
        cout << "\n--------------------------------------------------\n";
        if (estado_motor == "DETENIDO") {
            cout << "[Logger] Motor DETENIDO. Obstáculo a: " << distancia_ultimo_obstaculo << " cm\n";
        } else {
            cout << "[Logger] Motor AVANZANDO. Distancia actual: " << distancia_actual << " cm\n";
        }
        cout << "--------------------------------------------------\n";
    }
}

int main() {
    srand(time(nullptr)); // Semilla para rand()
    
    cout << "\nIniciando simulación con umbral de seguridad: " << UMBRAL_SEGURIDAD << " cm\n";
    cout << "Duración de la simulación: 10 segundos\n";
    
    // Crear e iniciar hilos
    thread sensor_thread(sensor);
    thread actuador_thread(actuador);
    thread logger_thread(logger);

    // Ejecutar simulación por 10 segundos
    this_thread::sleep_for(chrono::seconds(10));
    
    ejecutar = false;
    
    // Notificar a todos los hilos para que salgan de los waits
    cv_sensor.notify_all();
    cv_actuador.notify_all();

    sensor_thread.join();
    actuador_thread.join();
    logger_thread.join();

    cout << "\nSimulación finalizada.\n" << endl;
    return 0;
}