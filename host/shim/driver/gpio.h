// La parte de la API GPIO de ESP-IDF que usa el firmware, para compilarlo en la PC. Ver simulated_board.cpp
#pragma once
#include <cstdint>

using esp_err_t = int;

enum gpio_num_t : int
{
	GPIO_NUM_2 = 2,
	GPIO_NUM_4 = 4,
	GPIO_NUM_5 = 5,
	GPIO_NUM_18 = 18,
	GPIO_NUM_19 = 19,
	GPIO_NUM_25 = 25,
	GPIO_NUM_26 = 26,
	GPIO_NUM_27 = 27,
	GPIO_NUM_32 = 32,
	GPIO_NUM_33 = 33,
	GPIO_NUM_34 = 34,
	GPIO_NUM_MAX = 40
};
enum gpio_mode_t
{
	GPIO_MODE_INPUT,
	GPIO_MODE_OUTPUT
};
enum gpio_pullup_t
{
	GPIO_PULLUP_DISABLE,
	GPIO_PULLUP_ENABLE
};
enum gpio_pulldown_t
{
	GPIO_PULLDOWN_DISABLE,
	GPIO_PULLDOWN_ENABLE
};
enum gpio_int_type_t
{
	GPIO_INTR_DISABLE,
	GPIO_INTR_NEGEDGE
};
struct gpio_config_t
{
	std::uint64_t pin_bit_mask;
	gpio_mode_t mode;
	gpio_pullup_t pull_up_en;
	gpio_pulldown_t pull_down_en;
	gpio_int_type_t intr_type;
};
using gpio_isr_t = void (*)(void *);

esp_err_t gpio_config(const gpio_config_t *config);
esp_err_t gpio_install_isr_service(int flags);
esp_err_t gpio_isr_handler_add(gpio_num_t pin, gpio_isr_t handler, void *argument);
int gpio_get_level(gpio_num_t pin);
esp_err_t gpio_set_level(gpio_num_t pin, std::uint32_t level);
