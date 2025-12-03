# GeoScan V5: Rover de Inspección Topográfica 🚜📡

![Version](https://img.shields.io/badge/version-5.0-blue) ![Status](https://img.shields.io/badge/status-funcional-green) ![Tech](https://img.shields.io/badge/stack-Arduino%20|%20Python%20|%20Flask-orange)

## 📋 Descripción del Proyecto
GeoScan V5 es un sistema robótico móvil diseñado para la inspección de terrenos en tiempo real. Utiliza una arquitectura distribuida Master-Slave para separar la lógica de locomoción del control de mando, enviando telemetría a una estación base para visualización de datos mediante algoritmos SLAM básicos (Simultaneous Localization and Mapping).

## 🚀 Características Principales
* **Arquitectura Distribuida:** Comunicación inalámbrica Bluetooth entre Mando (Maestro) y Rover (Esclavo).
* **Filtrado de Señal:** Implementación de filtro de mediana (`NewPing`) para eliminación de ruido ultrasónico.
* **Odometría (Dead Reckoning):** Cálculo de posición (X, Y) basado en vectores de velocidad y tiempo.
* **Visualización Web Sci-Fi:** Interfaz en modo oscuro con gráficos en tiempo real (Chart.js) y comunicación vía WebSockets.

## 🛠️ Arquitectura del Sistema

### Hardware
* **Nodo A (Rover):** Arduino UNO + Driver L298N + HC-SR04 (Sensor de Profundidad) + HC-05 (Slave

### Autores 
* **JHON ERICK RAMIREZ**
*  **SEBASTIAN CEPEDA** 
