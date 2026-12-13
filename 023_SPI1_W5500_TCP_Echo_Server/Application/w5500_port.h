#ifndef W5500_PORT_H
#define W5500_PORT_H

#include <stdint.h>

/* Load private build settings, initialize W5500 and return the chosen port. */
int W5500_ChipInit(uint16_t *listen_port);

#endif
