#pragma once

#include <stdlib.h>
#include <uhd/usrp/multi_usrp.hpp>

int usrp_spi_sivers_setup();
int usrp_spi_sivers_setup(std::string addr);
int usrp_spi_sivers_setup(uhd::usrp::multi_usrp::sptr available_usrp);
int usrp_spi_sivers_select_beam_id(int id, int tx_rx);
int usrp_spi_sivers_select_beam_id_tx_rx(int id);

void usrp_spi_sivers_free(void);
