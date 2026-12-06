#ifndef _TAPES_H
#define	_TAPES_H

#include "tu58.h"
#include "command.h"

struct tape_functions {
    bool (*mount)(const char *filename, struct port *port, int unit);
    bool (*dismount)(struct port *port, int unit);
};

extern void tapes_mount_all();
extern void tapes_dismount_all();
extern COMMAND(tapes_mount);

#endif
