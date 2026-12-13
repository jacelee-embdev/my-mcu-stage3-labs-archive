/* STM32H757 CM7 port for WIZnet ioLibrary. SPI1 is owned by the main loop. */
#include "w5500_port.h"
#include "spi.h"
#include "wizchip_conf.h"
#include <stdio.h>
#include <string.h>

#if _WIZCHIP_ != W5500
#error "This port requires the W5500"
#endif

enum { SPI_TIMEOUT_MS = 20 };
static HAL_StatusTypeDef spi_status;

static void select_chip(void)
{
    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_4, GPIO_PIN_RESET);
}

static void deselect_chip(void)
{
    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_4, GPIO_PIN_SET);
}

static void check_spi(HAL_StatusTypeDef status)
{
    if (status != HAL_OK && spi_status == HAL_OK)
    {
        spi_status = status;
        printf("[W5500 SPI] FAIL: HAL status=%d error=0x%08lX\r\n",
               (int)status, (unsigned long)HAL_SPI_GetError(&hspi1));
    }
}

static uint8_t exchange_byte(uint8_t tx)
{
    uint8_t rx = 0xFFU;
    check_spi(HAL_SPI_TransmitReceive(&hspi1, &tx, &rx, 1U, SPI_TIMEOUT_MS));
    return rx;
}

static uint8_t read_byte(void)
{
    return exchange_byte(0xFFU);
}

static void write_byte(uint8_t value)
{
    (void)exchange_byte(value);
}

static void read_burst(uint8_t *data, uint16_t size)
{
    check_spi(HAL_SPI_Receive(&hspi1, data, size, SPI_TIMEOUT_MS));
}

static void write_burst(uint8_t *data, uint16_t size)
{
    check_spi(HAL_SPI_Transmit(&hspi1, data, size, SPI_TIMEOUT_MS));
}

/* No network defaults are shipped. The local header is excluded from Git. */
#if __has_include("w5500_config.h")
#include "w5500_config.h"
#define HAS_LOCAL_CONFIG 1
#else
#define HAS_LOCAL_CONFIG 0
#endif

static int load_settings(wiz_NetInfo *net, uint16_t *port)
{
#if HAS_LOCAL_CONFIG
    static const uint8_t ip[] = { W5500_BOARD_IP };
    static const uint8_t mask[] = { W5500_NETMASK };
    static const uint8_t gateway[] = { W5500_GATEWAY };
    static const uint8_t mac[] = { W5500_MAC };
    _Static_assert(sizeof ip == sizeof net->ip, "Check W5500_BOARD_IP");
    _Static_assert(sizeof mask == sizeof net->sn, "Check W5500_NETMASK");
    _Static_assert(sizeof gateway == sizeof net->gw, "Check W5500_GATEWAY");
    _Static_assert(sizeof mac == sizeof net->mac, "Check W5500_MAC");
    _Static_assert(W5500_TCP_PORT > 0 && W5500_TCP_PORT <= UINT16_MAX,
                   "Check W5500_TCP_PORT");

    memcpy(net->ip, ip, sizeof ip);
    memcpy(net->sn, mask, sizeof mask);
    memcpy(net->gw, gateway, sizeof gateway);
    memcpy(net->mac, mac, sizeof mac);
    *port = W5500_TCP_PORT;
    return 1;
#else
    (void)net;
    (void)port;
    return 0;
#endif
}

int W5500_ChipInit(uint16_t *listen_port)
{
    uint8_t sizes[2][8] = {{2,2,2,2,2,2,2,2}, {2,2,2,2,2,2,2,2}};
    wiz_NetInfo config = { .dhcp = NETINFO_STATIC };
    wiz_NetInfo actual = {0};
    uint8_t link = PHY_LINK_OFF;

    if (!load_settings(&config, listen_port))
    {
        printf("[W5500 INIT] Missing Application/w5500_config.h; rebuild CM7\r\n");
        return -5;
    }

    spi_status = HAL_OK;
    /* No ISR uses this SPI bus. Keep SysTick enabled for HAL timeouts. */
    reg_wizchip_cris_cbfunc(NULL, NULL);
    reg_wizchip_cs_cbfunc(select_chip, deselect_chip);
    reg_wizchip_spi_cbfunc(read_byte, write_byte);
    reg_wizchip_spiburst_cbfunc(read_burst, write_burst);
    printf("[W5500 INIT] ioLibrary v3.2.0 / SPI1 burst / KeepIO=%s\r\n",
           (SPI1->CFG2 & SPI_CFG2_AFCNTR) ? "ON" : "OFF");

    deselect_chip();
    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_7, GPIO_PIN_RESET);
    HAL_Delay(50);
    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_7, GPIO_PIN_SET);
    HAL_Delay(200);
    const uint8_t version = getVERSIONR();
    printf("[W5500 INIT] VERSIONR after reset=0x%02X\r\n", (unsigned)version);
    if (version != 0x04U || spi_status != HAL_OK)
    {
        printf("[W5500 INIT] FAIL: reset/SPI, expected VERSIONR=0x04\r\n");
        return -1;
    }

    if (ctlwizchip(CW_INIT_WIZCHIP, sizes) != 0 || spi_status != HAL_OK)
    {
        printf("[W5500 INIT] FAIL: socket buffer initialization\r\n");
        return -2;
    }
    const uint8_t rx = getSn_RXBUF_SIZE(0);
    const uint8_t tx = getSn_TXBUF_SIZE(0);
    const int buffers_ok = rx == 2 && tx == 2 && spi_status == HAL_OK;
    printf("[W5500 INIT] %s: socket 0 buffers RX=%u KB TX=%u KB\r\n",
           buffers_ok ? "PASS" : "FAIL", (unsigned)rx, (unsigned)tx);
    if (!buffers_ok)
    {
        return -3;
    }

    const uint32_t start = HAL_GetTick();
    do
    {
        if (ctlwizchip(CW_GET_PHYLINK, &link) != 0 || spi_status != HAL_OK)
        {
            printf("[W5500 INIT] FAIL: PHY status read\r\n");
            return -4;
        }
        if (link == PHY_LINK_ON)
        {
            break;
        }
        HAL_Delay(10);
    } while (HAL_GetTick() - start < 5000U);

    if (ctlnetwork(CN_SET_NETINFO, &config) != 0 ||
        ctlnetwork(CN_GET_NETINFO, &actual) != 0 || spi_status != HAL_OK ||
        memcmp(config.mac, actual.mac, sizeof config.mac) ||
        memcmp(config.ip, actual.ip, sizeof config.ip) ||
        memcmp(config.sn, actual.sn, sizeof config.sn) ||
        memcmp(config.gw, actual.gw, sizeof config.gw))
    {
        printf("[W5500 INIT] FAIL: network register readback\r\n");
        return -6;
    }
    printf("[W5500 INIT] PASS: MAC, IP, subnet and gateway readback\r\n");
    return 0;
}
