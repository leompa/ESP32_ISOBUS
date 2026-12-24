// Implemento virtual: el contador de RPM como programa de PC, en una terminal real y sin hardware.
// Usa los mismos fuentes que el ESP32 (src/), con los sensores simulados.
// Llega al bus por TCP (protocolo Proemion CANlink): por un hub, junto con otros programas como
// AgIsoVirtualTerminal, o por un CANlink real con una terminal real.
#include "simulated_board.hpp"
#include "vt_application.hpp"

#include "isobus/hardware_integration/can_hardware_interface.hpp"
#include "isobus/hardware_integration/proemion_canlink_interface.hpp"
#include "isobus/isobus/can_network_manager.hpp"
#include "isobus/isobus/can_stack_logger.hpp"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <csignal>
#include <cstdio>
#include <cstdlib>
#include <iostream>
#include <memory>
#include <mutex>
#include <sstream>
#include <string>
#include <thread>
#include <vector>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

namespace
{
	std::atomic<bool> running{ true };
	std::mutex lineMutex;
	std::vector<std::string> lines;

	class WarningLogger : public isobus::CANStackLogger
	{
	public:
		void sink_CAN_stack_log(LoggingLevel, const std::string &text) override
		{
			std::printf("[stack] %s\n", text.c_str());
		}
	};

	// En Windows un clic en la consola inicia una seleccion y detiene el programa en la siguiente escritura.
	// En el bus pareceria que el implemento desaparecio.
	void prepare_console()
	{
#ifdef _WIN32
		const HANDLE input = GetStdHandle(STD_INPUT_HANDLE);
		DWORD mode = 0;
		if (GetConsoleMode(input, &mode))
		{
			SetConsoleMode(input, (mode & ~static_cast<DWORD>(ENABLE_QUICK_EDIT_MODE)) | ENABLE_EXTENDED_FLAGS);
		}
#endif
		std::setvbuf(stdout, nullptr, _IONBF, 0);
	}

	void read_lines()
	{
		std::string line;
		while (std::getline(std::cin, line))
		{
			const std::lock_guard<std::mutex> lock(lineMutex);
			lines.push_back(line);
		}
	}

	void show_state()
	{
		std::printf("RPM:");
		for (int i = 0; i < board::SHAFTS; i++)
		{
			std::printf(" %.0f", static_cast<double>(board::get_rpm(i)));
		}
		std::printf("   sensor: %d   salida de alarma: %d\n", board::get_sensor() ? 1 : 0, board::get_alarm_output() ? 1 : 0);
	}

	void handle(const std::string &line)
	{
		std::istringstream in(line);
		std::string what;
		in >> what;
		int shaft = 0;
		float value = 0;
		if ("rpm" == what && in >> shaft >> value && shaft >= 1 && shaft <= board::SHAFTS)
		{
			board::set_rpm(shaft - 1, std::max(0.0f, std::min(value, 1000.0f)));
		}
		else if ("sensor" == what && in >> value)
		{
			board::set_sensor(0 != value);
		}
		else if (!what.empty())
		{
			std::printf("rpm <1-5> <valor>   un eje, por ejemplo: rpm 2 0\nsensor <0|1>        el sensor del GPIO 34\n");
			return;
		}
		show_state();
	}
}

int main(int argc, char **argv)
{
	std::string address = "127.0.0.1:30002";
	for (int i = 1; i < argc; i++)
	{
		if (std::string("--interface") == argv[i] && i + 1 < argc)
		{
			address = argv[++i];
		}
		else
		{
			std::printf("VirtualRpmCounter [--interface <IP del hub o CANlink>[:puerto]]\n");
			return 2;
		}
	}
	prepare_console();
	std::signal(SIGINT, [](int) { running = false; });

	static WarningLogger logger;
	isobus::CANStackLogger::set_can_stack_logger_sink(&logger);
	isobus::CANStackLogger::set_log_level(isobus::CANStackLogger::LoggingLevel::Warning);

	auto driver = std::make_shared<isobus::ProemionCANLinkInterface>(address);
	isobus::CANHardwareInterface::set_number_of_can_channels(1);
	isobus::CANHardwareInterface::assign_can_channel_frame_handler(0, driver);
	if (!isobus::CANHardwareInterface::start() || !driver->get_is_valid())
	{
		std::printf("Sin conexion con %s. Esta abierto el hub?\n", address.c_str());
		return 1;
	}

	// El mismo NAME que en src/seeder.cpp
	isobus::NAME name(0);
	name.set_arbitrary_address_capable(true);
	name.set_industry_group(1);
	name.set_function_code(static_cast<std::uint8_t>(isobus::NAME::Function::SteeringControl));
	name.set_identity_number(2);
	name.set_manufacturer_code(1407);
	const std::vector<isobus::NAMEFilter> vtFilter = { isobus::NAMEFilter(isobus::NAME::NAMEParameters::FunctionCode, static_cast<std::uint8_t>(isobus::NAME::Function::VirtualTerminal)) };
	auto ecu = isobus::CANNetworkManager::CANNetwork.create_internal_control_function(name, 0);
	auto vt = isobus::CANNetworkManager::CANNetwork.create_partnered_control_function(0, vtFilter);
	SeederVtApplication application(vt, ecu);
	application.initialize();

	const float startRpm[board::SHAFTS] = { 320, 280, 240, 200, 160 };
	for (int i = 0; i < board::SHAFTS; i++)
	{
		board::set_rpm(i, startRpm[i]);
	}
	std::printf("Contador de RPM virtual en %s (AgIsoStack++ %s)\nComandos: rpm <1-5> <valor>, sensor <0|1>. Ctrl+C: salir\n", address.c_str(), STACK_VERSION);
	show_state();
	std::thread(read_lines).detach();

	bool connected = false;
	while (running)
	{
		std::vector<std::string> received;
		{
			const std::lock_guard<std::mutex> lock(lineMutex);
			received.swap(lines);
		}
		for (const auto &line : received)
		{
			handle(line);
		}
		board::update();
		application.update();
		if (application.VTClientInterface->get_is_connected() != connected)
		{
			connected = !connected;
			std::printf(connected ? "Terminal conectada\n" : "Terminal perdida\n");
		}
		std::this_thread::sleep_for(std::chrono::milliseconds(10));
	}
	application.VTClientInterface->terminate();
	isobus::CANHardwareInterface::stop();
	std::_Exit(0); // no espera a los hilos del stack ni al que lee la consola
}
