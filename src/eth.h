/*
   Ethernet, on the board that has it (ESP32-P4): always on, address by DHCP. net.cpp starts it.
*/

#pragma once

#include <esp_err.h>
#include <sdkconfig.h>

#include <cstdint>
#include <string>

namespace eth {

#if CONFIG_IDF_TARGET_ESP32P4
constexpr bool PRESENT = true;
#else
constexpr bool PRESENT = false;
#endif

/* Needs esp_netif and the default event loop. name: the DHCP host name. */
esp_err_t start(const std::string &name);

struct Info {
  bool        link = false;
  std::string ip; // "" without an address
  uint8_t     prefix = 0;
  std::string gateway;
  std::string mac;
};

Info info();

} // namespace eth
