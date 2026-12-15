#ifndef HC05_DEMO_CONFIG_H
#define HC05_DEMO_CONFIG_H

#define HC05_DEMO_ROLE_MASTER (1U)
#define HC05_DEMO_ROLE_SLAVE  (2U)

/*
 * Select the firmware role before building:
 *   HC05_DEMO_ROLE_MASTER: send 1, 2, 3... once per second.
 *   HC05_DEMO_ROLE_SLAVE: receive each number and show it on the OLED.
 */
#ifndef HC05_DEMO_ROLE
#define HC05_DEMO_ROLE HC05_DEMO_ROLE_SLAVE
#endif

#if (HC05_DEMO_ROLE != HC05_DEMO_ROLE_MASTER) && \
    (HC05_DEMO_ROLE != HC05_DEMO_ROLE_SLAVE)
#error "HC05_DEMO_ROLE must be MASTER or SLAVE"
#endif

#endif
