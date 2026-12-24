🚜 ESP32 ISOBUS RPM Counter

Proyecto basado en ESP32 (ESP-IDF) para la lectura y cálculo de RPM a partir de sensores digitales, pensado para integrarse con sistemas ISOBUS

<img width="687" height="511" alt="image" src="https://github.com/user-attachments/assets/fe628898-d474-4b90-9f44-2182e7758ef5" />

<img width="591" height="493" alt="image" src="https://github.com/user-attachments/assets/32e37fb6-7f2b-43fb-876b-2eac5e6b5aac" />


📌 Descripción

Este proyecto permite:

Leer señales digitales (pulsos) desde sensores (ej: inductivos, hall, etc.)
Detectar cambios de estado (flancos)
Calcular RPM en tiempo real
Enviar los datos por red (UDP)
Integrarse con sistemas externos como AgOpenGPS

Está diseñado para trabajar con múltiples sensores en paralelo.

⚙️ Características principales
Soporte para múltiples entradas (ej: 4 sensores)
Detección por cambio de estado (ANYEDGE)
Cálculo de tiempo entre pulsos usando esp_timer

🧰 Hardware requerido
ESP32 (ej: esp32dev)
Sensores de pulso (Hall, inductivo, encoder, etc.)
Fuente de alimentación estable

🔌 Conexiones

Ejemplo de pines utilizados:

 #define rele1     GPIO_NUM_14
 #define rele2     GPIO_NUM_12
 #define rele3     GPIO_NUM_13
 #define rele4     GPIO_NUM_15

 #define led_rojo   GPIO_NUM_22
 #define led_verde  GPIO_NUM_23
 #define led_azul   GPIO_NUM_21

Sensor de pulsacion para indicar si no
 #define SENSOR34 GPIO_NUM_34

Cada pin recibe una señal digital (HIGH/LOW) del sensor.

🧠 Funcionamiento
Se detecta un cambio de estado en el GPIO
Se registra el timestamp con esp_timer_get_time()
Se calcula el tiempo entre pulsos
Se convierte a RPM:
RPM = 60 / (tiempo_entre_pulsos_en_segundos)
Se envía el valor por UDP
📡 Comunicación UDP
Puerto configurable
Puede trabajar en:
Broadcast (255.255.255.255)
IP específica (detectada automáticamente)

Ejemplo de flujo:

Usando PlatformIO:

pio run

Subir al dispositivo:

pio run --target upload

Monitor serie:

pio device monitor

## Implemento virtual

El mismo programa en la PC, sin hardware: usa los fuentes del firmware con sensores simulados y aparece en una terminal ISOBUS.

1. Abrir un hub, por ejemplo [can-tcp-hub](https://github.com/gunicsba/can-tcp-hub/releases)
2. Abrir [AgIsoVirtualTerminal](https://github.com/Open-Agriculture/AgIsoVirtualTerminal/releases) y elegir Proemion CANlink, dirección 127.0.0.1
3. Abrir `VirtualRpmCounter.exe`, está en los releases

En su ventana se escriben comandos: `rpm 2 0` detiene el eje 2, `rpm 2 280` lo pone en marcha, `sensor 1` activa el sensor del GPIO 34.

Compilar: `cmake -S host -B build-host` y `cmake --build build-host --config Release`

## Releases

Un tag `v*` compila todo en GitHub y publica un release con el firmware y el implemento virtual. El texto del release dice con qué commit de AgIsoStack++ se compiló.

```
git tag v0.1.0
git push origin v0.1.0
```

🔄 Mejoras futuras
 Filtro de ruido en señales (debounce)
 Promedio de RPM
 Soporte para más sensores
 Integración directa ISOBUS (VT)
 Reconexión automática UDP
 Watchdog de comunicación
🧑‍💻 Autor

Leandro Abel Marchiori Piccato
Analista en Sistemas - Especialista en redes y sistemas embebidos
