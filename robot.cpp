#include <iostream>
#include <mutex>
#include <chrono>
#include <atomic>
#include <thread>
#include <cstdlib> // rand, srand
#include <ctime> // time

using namespace std;

mutex mtx;
atomic<bool> running(true);
int distancia = 100;  // Valor simulado de distancia al obstáculo

void sensor() {
  srand(time(nullptr));  // Semilla para rand()

  while (running) {
    int nueva_distancia = rand() % 141 + 10; // Número entre 10 y 150

    lock_guard<mutex> lock(mtx);
    distancia = nueva_distancia;
    cout << "[Sensor] Distancia detectada: " << distancia << " cm" << endl;

    this_thread::sleep_for(chrono::seconds(1));
  }
}

void actuador() {
  while (running) {
    lock_guard<mutex> lock(mtx);
    // [...]
    this_thread::sleep_for(chrono::seconds(1));
  }
}

int main() {
  thread sensor_thread(sensor);
  thread actuador_thread(actuador);

  this_thread::sleep_for(chrono::seconds(10));
  running = false;

  sensor_thread.join();
  actuador_thread.join();

  cout << "Simulación finalizada." << endl;
  return 0;
}

