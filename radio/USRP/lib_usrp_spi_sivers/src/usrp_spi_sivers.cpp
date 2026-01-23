//
// Copyright 2022 Ettus Research, a National Instruments Brand
//
// SPDX-License-Identifier: GPL-3.0-or-later
//

// Example for SPI testing.
//
// This example shows how to work with SPI which is based on the GPIO
// interface of the X410.

#include <uhd/features/spi_getter_iface.hpp>
#include <uhd/features/gpio_power_iface.hpp>
#include <uhd/usrp/multi_usrp.hpp>
#include <uhd/utils/safe_main.hpp>
#include "common/utils/LOG/log.h"
#include <stdlib.h>
#include <iostream>

#include "usrp_spi_sivers.hpp"

static const size_t SPI_DEFAULT_CLK_PIN        = 0;
static const size_t SPI_DEFAULT_SDI_PIN        = 2;
static const size_t SPI_DEFAULT_SDO_PIN        = 1;
static const size_t SPI_DEFAULT_CS_PIN         = 3;
static const size_t SPI_DEFAULT_TXRXSW_PIN     = 5; // ATR_XX/TX register
static const size_t SPI_DEFAULT_CLK_DIVIDER    = 24;
static const bool spi_60_gig                   = false;

// Pin settings for TX/RX switch over GPIO:
uint32_t TXRX_GPIO_SWITCH_HIGH = 1 << SPI_DEFAULT_TXRXSW_PIN;
uint32_t TXRX_GPIO_SWITCH_LOW = 0;
uint32_t TXRX_GPIO_SWITCH_MASK = 1 << SPI_DEFAULT_TXRXSW_PIN;
static const size_t num_bits = 12;


static inline uint32_t GPIO_BIT(const size_t x)
{
    return (1 << x);
}

uhd::usrp::multi_usrp::sptr usrp = NULL;

std::string gpio_bank;

// variables for SPI and follows TMYTEK's defined pin mapping:
size_t clk = SPI_DEFAULT_CLK_PIN;
size_t sdi = SPI_DEFAULT_SDI_PIN;
size_t sdo = SPI_DEFAULT_SDO_PIN;
size_t cs = SPI_DEFAULT_CS_PIN;
//size_t payload_length = 13;
size_t clk_divider = SPI_DEFAULT_CLK_DIVIDER;
//std::string payload_str;
//uint32_t payload;

// SPI reference handler
uhd::spi_iface::sptr spi_ref;
// The spi_config_t holds items like the clock divider and the SDI and SDO edges
uhd::spi_config_t spi_config;
static const bool debug = false;

int SPI_RW_WRAPPER(uint32_t payload, uint8_t payload_length) {              
    LOG_D(HW, "SPI: writing payload: 0x%x with length %d bits\n", payload, payload_length);

    uint32_t read_data = spi_ref->transact_spi(0, spi_config, payload, payload_length, true);
    LOG_I(HW, "SPI: data read: 0x%x \n\n", read_data);
    
    return read_data;
}

int usrp_spi_sivers_setup(uhd::usrp::multi_usrp::sptr available_usrp)
{
    usrp = available_usrp;
    if (usrp == NULL) {
        std::cout << "[USRP] Got the NULL usrp device" << std::endl;
    }

    // Get the SPI getter interface from where we'll get the SPI interface itself
    if (!usrp->get_radio_control().has_feature<uhd::features::spi_getter_iface>()) {
        std::cout << "[USRP] Error: Could not find SPI_Getter_Iface. Please check if your FPGA "
                     "image is up to date.\n";
        return EXIT_FAILURE;
    }
    auto& spi_getter_iface =
        usrp->get_radio_control().get_feature<uhd::features::spi_getter_iface>();

    //Only for GPIO0 here
    std::string port = usrp->get_gpio_src_banks(0).front();
    std::cout << "[USRP] Using GPIO connector: " << port << std::endl;
    gpio_bank = usrp->get_gpio_banks(0).front();
    std::cout << "[USRP] Using GPIO bank: " << gpio_bank << std::endl;

    // Set some available pins to SPI for GPIO0
    // TODO: GPIO1
    std::vector<std::string> sources(num_bits, "DB0_RF0");
    // Set SPI gpios
    sources[clk] = "DB0_SPI";
    sources[sdi] = "DB0_SPI";
    sources[sdo] = "DB0_SPI";
    sources[cs] = "DB0_SPI";
    usrp->set_gpio_src(port, sources);
    // usrp->set_gpio_src("GPIO1", sources);
    
    // Set port GPIO voltage to 3.3V
    auto & gpio_handle = usrp->get_mb_controller().get_feature<uhd::features::gpio_power_iface>();
    gpio_handle.set_port_voltage("GPIO0", "3V3");

    uhd::features::spi_periph_config_t periph_cfg;
    periph_cfg.periph_clk = SPI_DEFAULT_CLK_PIN;
    periph_cfg.periph_sdi = SPI_DEFAULT_SDI_PIN;
    periph_cfg.periph_sdo = SPI_DEFAULT_SDO_PIN;
    periph_cfg.periph_cs  = SPI_DEFAULT_CS_PIN;

    // The vector holds the peripheral configs with index=peripheral number
    std::vector<uhd::features::spi_periph_config_t> periph_cfgs;
    periph_cfgs.push_back(periph_cfg);

    // Set the data direction register
    uint32_t outputs = 0x0;
    uint32_t trigger = 0x0;
    outputs |= 1 << periph_cfg.periph_clk;
    outputs |= 1 << periph_cfg.periph_sdo;
    outputs |= 1 << periph_cfg.periph_cs;
    trigger |= 1 << SPI_DEFAULT_TXRXSW_PIN;
    usrp->set_gpio_attr(gpio_bank, "DDR", (outputs|trigger) & 0xFFFFFF);
    
    // set control register
    usrp->set_gpio_attr(gpio_bank, "CTRL", trigger & 0xFFFFFF, trigger & 0xFFFFFF);
    
    // Using ATR_XX (full-duplex mode) as the USRP is always in receive mode (?)
    // further info on ATR registers: https://files.ettus.com/manual/page_gpio_api.html#xgpio_fpanel_atr
    usrp->set_gpio_attr(gpio_bank, "ATR_XX", GPIO_BIT(SPI_DEFAULT_TXRXSW_PIN), GPIO_BIT(SPI_DEFAULT_TXRXSW_PIN));
    
    
    spi_ref = spi_getter_iface.get_spi_ref(periph_cfgs);

    std::cout << "[USRP] Using pins: " << std::endl
              << "  CS    = " << (int)(periph_cfg.periph_cs) << std::endl
              << "  Clock = " << (int)(periph_cfg.periph_clk) << std::endl
              << "  SDO   = " << (int)(periph_cfg.periph_sdo) << std::endl
              << "  SDI   = " << (int)(periph_cfg.periph_sdi) << std::endl
              << std::endl;

    // The spi_config_t holds items like the clock divider and the SDI and SDO edges
    
    spi_config.divider            = SPI_DEFAULT_CLK_DIVIDER;
    spi_config.use_custom_divider = true;
    spi_config.mosi_edge          = spi_config.EDGE_RISE;
    spi_config.miso_edge          = spi_config.EDGE_RISE;

    // initial read commands
    //uint32_t read_data = spi_ref->transact_spi(0, spi_config, 0x003400, 24, true);
    //std::cout << "read gpio_tx_rx_sw_ctrl: 0x" << std::hex << read_data << std::endl;
    
    //read_data = spi_ref->transact_spi(0, spi_config, 0x0f0400, 24, true);
    //std::cout << "read trx_ctrl: 0x" << std::hex << read_data << std::dec << std::endl;

    return EXIT_SUCCESS;
}
int usrp_spi_sivers_setup()
{
    // Create a usrp device
    std::cout << "[USRP] Creating the usrp device" << std::endl;
    usrp = uhd::usrp::multi_usrp::make("");
    return usrp_spi_sivers_setup(usrp);
}
int usrp_spi_sivers_setup(std::string addr)
{
    // const uhd::device_addr_t& dev_addr
    // It will be the format likes: addr=192.168.100.10
    if (usrp == NULL) {
        std::cout << "[USRP] Creating the usrp device with: " << addr << "..." << std::endl;
        usrp = uhd::usrp::multi_usrp::make(addr);
        return usrp_spi_sivers_setup(usrp);
    }
}

int usrp_spi_sivers_select_beam_id(int id, int tx_rx)
{
    // Check id is in range
    if (id < 0 || id > 63) {
        std::cout << "[USRP] Invalid Beam ID: " << id << std::endl;
        return EXIT_FAILURE;
    }

    // initialize payload object
    uint32_t payload = 0;
    //uint32_t readback;

    // check if device is tx or rx
    // tx_rx == 0: tx, beam switching
    // tx_rx == 1: rx, beam switching
    // change payload according to SIVERS type - EVK02001 (28GHz) or EVK06002 (60 GHz)
    if (tx_rx == 0) {
        if (spi_60_gig) {
            payload = 0x0a108000;
        }
        else {
            payload = 0x0b108000;
        }
    }
    
    else if (tx_rx == 1) {
        if (spi_60_gig) {
          payload = 0x0d108000;
        }
        else {
          payload = 0x0e108000;
        }
    }
    
    // mask beam id into SPI payload
    payload |= ((id << 8) & 0x3f00);
    // SPI write transaction
    SPI_RW_WRAPPER(payload, 32);

    LOG_D(HW, "BeamID: %d selected\n", id);
    if (debug) {        
        // read beam ID
        if (tx_rx == 0) {
            if (spi_60_gig) {
              payload = 0x0a1400;
            }
            else {
              payload = 0x0b1400;
            }
        }
        
        else if (tx_rx == 1) {
            if (spi_60_gig) {
                payload = 0x0d1400;
            }
            else {
                payload = 0x0e1400;
            }
        }
        
        LOG_D(HW, "Reading beam ID over SPI\n");
        // SPI write transaction
        SPI_RW_WRAPPER(payload, 24);
    }
    return EXIT_SUCCESS;
}

int usrp_spi_sivers_select_beam_id_tx_rx(int id)
{
    // More or less same with usrp_spi_sivers_select_beam_id, but written to decrease number of function calls
    // Check id is in range
    if (id < 0 || id > 63) {
        //std::cout << "[USRP] Invalid Beam ID: " << id << std::endl;
        return EXIT_FAILURE;
    }

    // initialize payload object


    uint32_t id_long = id << 8;
    uint32_t payload = 0x0b108000 | id_long;
    //printf("[DeeBug] sending ID %d over SPI \n", id);
    spi_ref->write_spi(0, spi_config, payload, 32);


    return EXIT_SUCCESS;
}

/*
 * Free usrp instance to avoid 'Segmentation fault'
 */
void usrp_spi_sivers_free(void)
{
    usrp = NULL;
}

