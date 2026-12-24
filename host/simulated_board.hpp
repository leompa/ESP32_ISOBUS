// Los sensores y salidas simulados. Los pulsos llegan a las mismas interrupciones que en el ESP32.
#pragma once
#include <cstdint>

namespace board
{
	constexpr int SHAFTS = 5;

	void set_rpm(int shaft, float rpm); // 0..4, un pulso por vuelta
	float get_rpm(int shaft);
	void set_sensor(bool active); // el sensor del GPIO 34
	bool get_sensor();
	bool get_alarm_output(); // GPIO 19
	void update(); // genera los pulsos vencidos; llamar en el mismo hilo que el firmware
}
