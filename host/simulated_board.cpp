#include "simulated_board.hpp"

#include "driver/gpio.h"
#include "esp_timer.h"

#include <chrono>

namespace
{
	constexpr gpio_num_t SHAFT_PINS[board::SHAFTS] = { GPIO_NUM_27, GPIO_NUM_26, GPIO_NUM_25, GPIO_NUM_33, GPIO_NUM_32 };

	struct Shaft
	{
		float rpm = 0;
		std::int64_t nextPulse = 0;
	};
	Shaft shafts[board::SHAFTS];
	gpio_isr_t handlers[GPIO_NUM_MAX] = {};
	void *arguments[GPIO_NUM_MAX] = {};
	int levels[GPIO_NUM_MAX] = {};
	bool sensorActive = false;
	std::int64_t pulseTime = -1; // durante una interrupcion: el momento exacto del pulso

	std::int64_t clock_us()
	{
		using namespace std::chrono;
		static const auto start = steady_clock::now();
		return duration_cast<microseconds>(steady_clock::now() - start).count() + 1000000;
	}

	std::int64_t period_us(float rpm)
	{
		return static_cast<std::int64_t>(60000000.0f / rpm);
	}
}

std::int64_t esp_timer_get_time()
{
	return pulseTime >= 0 ? pulseTime : clock_us();
}

esp_err_t gpio_config(const gpio_config_t *)
{
	return 0;
}

esp_err_t gpio_install_isr_service(int)
{
	return 0;
}

esp_err_t gpio_isr_handler_add(gpio_num_t pin, gpio_isr_t handler, void *argument)
{
	handlers[pin] = handler;
	arguments[pin] = argument;
	return 0;
}

int gpio_get_level(gpio_num_t pin)
{
	return GPIO_NUM_34 == pin ? (sensorActive ? 0 : 1) : levels[pin]; // el sensor es activo en bajo
}

esp_err_t gpio_set_level(gpio_num_t pin, std::uint32_t level)
{
	levels[pin] = static_cast<int>(level);
	return 0;
}

void board::set_rpm(int shaft, float rpm)
{
	shafts[shaft].rpm = rpm;
	shafts[shaft].nextPulse = rpm > 0 ? clock_us() + period_us(rpm) : 0;
}

float board::get_rpm(int shaft)
{
	return shafts[shaft].rpm;
}

void board::set_sensor(bool active)
{
	sensorActive = active;
}

bool board::get_sensor()
{
	return sensorActive;
}

bool board::get_alarm_output()
{
	return 0 != levels[GPIO_NUM_19];
}

void board::update()
{
	const std::int64_t now = clock_us();
	while (true)
	{
		int next = -1; // los pulsos van en orden cronologico, como en la placa
		for (int i = 0; i < SHAFTS; i++)
		{
			if (shafts[i].rpm > 0 && shafts[i].nextPulse <= now && (next < 0 || shafts[i].nextPulse < shafts[next].nextPulse))
			{
				next = i;
			}
		}
		if (next < 0)
		{
			break;
		}
		const gpio_num_t pin = SHAFT_PINS[next];
		pulseTime = shafts[next].nextPulse;
		if (nullptr != handlers[pin])
		{
			handlers[pin](arguments[pin]);
		}
		shafts[next].nextPulse += period_us(shafts[next].rpm);
	}
	pulseTime = -1;
}
