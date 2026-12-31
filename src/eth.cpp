#include "eth.h"

#if CONFIG_IDF_TARGET_ESP32P4

  #include "board.h"

  #include <esp_eth.h>
  #include <esp_eth_mac_esp.h>
  #include <esp_event.h>
  #include <esp_log.h>
  #include <esp_netif.h>

  #include <atomic>
  #include <cstdio>

namespace eth {

static const char *const TAG = "eth";

static std::string       s_name;
static esp_netif_t      *s_netif;
static esp_eth_handle_t  s_driver;
static std::atomic<bool> s_link{false};

static void on_event(void *, esp_event_base_t base, int32_t id, void *data) {
  if (base == ETH_EVENT && id == ETHERNET_EVENT_CONNECTED) {
    s_link = true;
    ESP_LOGI(TAG, "link up");
  } else if (base == ETH_EVENT && (id == ETHERNET_EVENT_DISCONNECTED || id == ETHERNET_EVENT_STOP)) {
    s_link = false;
    ESP_LOGI(TAG, "link down");
  } else if (base == IP_EVENT && id == IP_EVENT_ETH_GOT_IP) {
    const auto *ev = static_cast<ip_event_got_ip_t *>(data);
    ESP_LOGI(TAG, "http://" IPSTR "/ and http://%s.local/", IP2STR(&ev->ip_info.ip), s_name.c_str());
  }
}

esp_err_t start(const std::string &name) {
  esp_netif_inherent_config_t base = ESP_NETIF_INHERENT_DEFAULT_ETH();
  base.route_prio                  = 110; // over the WiFi station's 100: the cable is preferred
  esp_netif_config_t netif         = ESP_NETIF_DEFAULT_ETH();
  netif.base                       = &base;
  s_netif                          = esp_netif_new(&netif);
  if (!s_netif)
    return ESP_ERR_NO_MEM;
  s_name = name;
  esp_netif_set_hostname(s_netif, name.c_str());

  // Field by field: ETH_ESP32_EMAC_DEFAULT_CONFIG() is not valid C++ for the ESP32-P4.
  eth_esp32_emac_config_t emac             = {};
  emac.smi_gpio.mdc_num                    = board::ETH_MDC;
  emac.smi_gpio.mdio_num                   = board::ETH_MDIO;
  emac.interface                           = EMAC_DATA_INTERFACE_RMII;
  emac.clock_config.rmii.clock_mode        = EMAC_CLK_EXT_IN;
  emac.clock_config.rmii.clock_gpio        = static_cast<emac_rmii_clock_gpio_t>(board::ETH_REF_CLK);
  emac.clock_config_out_in.rmii.clock_mode = EMAC_CLK_EXT_IN;
  emac.clock_config_out_in.rmii.clock_gpio = static_cast<emac_rmii_clock_gpio_t>(-1);
  emac.dma_burst_len                       = ETH_DMA_BURST_LEN_32;
  emac.emac_dataif_gpio.rmii.tx_en_num     = board::ETH_TX_EN;
  emac.emac_dataif_gpio.rmii.txd0_num      = board::ETH_TXD0;
  emac.emac_dataif_gpio.rmii.txd1_num      = board::ETH_TXD1;
  emac.emac_dataif_gpio.rmii.crs_dv_num    = board::ETH_CRS_DV;
  emac.emac_dataif_gpio.rmii.rxd0_num      = board::ETH_RXD0;
  emac.emac_dataif_gpio.rmii.rxd1_num      = board::ETH_RXD1;

  const eth_mac_config_t mac_config = ETH_MAC_DEFAULT_CONFIG();
  eth_phy_config_t       phy_config = ETH_PHY_DEFAULT_CONFIG();
  phy_config.phy_addr               = board::ETH_PHY_ADDR;
  phy_config.reset_gpio_num         = board::ETH_PHY_RST;
  esp_eth_mac_t *mac                = esp_eth_mac_new_esp32(&emac, &mac_config);
  esp_eth_phy_t *phy                = esp_eth_phy_new_ip101(&phy_config);
  if (!mac || !phy)
    return ESP_FAIL;

  esp_eth_config_t config = ETH_DEFAULT_CONFIG(mac, phy);
  esp_err_t        err    = esp_eth_driver_install(&config, &s_driver);
  if (err != ESP_OK)
    return err;
  if ((err = esp_netif_attach(s_netif, esp_eth_new_netif_glue(s_driver))) != ESP_OK)
    return err;
  esp_event_handler_instance_register(ETH_EVENT, ESP_EVENT_ANY_ID, on_event, nullptr, nullptr);
  esp_event_handler_instance_register(IP_EVENT, IP_EVENT_ETH_GOT_IP, on_event, nullptr, nullptr);
  return esp_eth_start(s_driver);
}

static std::string ip_str(esp_ip4_addr_t a) {
  char s[16];
  esp_ip4addr_ntoa(&a, s, sizeof(s));
  return s;
}

Info info() {
  Info i;
  i.link = s_link;
  esp_netif_ip_info_t ip;
  if (s_netif && s_link && esp_netif_get_ip_info(s_netif, &ip) == ESP_OK && ip.ip.addr) {
    i.ip      = ip_str(ip.ip);
    i.prefix  = static_cast<uint8_t>(__builtin_popcount(ip.netmask.addr));
    i.gateway = ip.gw.addr ? ip_str(ip.gw) : "";
  }
  uint8_t m[6];
  if (s_driver && esp_eth_ioctl(s_driver, ETH_CMD_G_MAC_ADDR, m) == ESP_OK) {
    char s[18];
    std::snprintf(s, sizeof(s), "%02x:%02x:%02x:%02x:%02x:%02x", m[0], m[1], m[2], m[3], m[4], m[5]);
    i.mac = s;
  }
  return i;
}

} // namespace eth

#else

namespace eth {
esp_err_t start(const std::string &) {
  return ESP_ERR_NOT_SUPPORTED;
}
Info info() {
  return {};
}
} // namespace eth

#endif
