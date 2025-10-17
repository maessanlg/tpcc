#ifndef EXIT_STATUS_H
#define EXIT_STATUS_H

typedef enum {
    EXIT_GOOD,
    EXIT_LEX_SYN_ERR,
    EXIT_SEM_ERR,
    EXIT_NO_MEM,
    EXIT_CMD_LINE_ERR,
} Exit_status;

#endif