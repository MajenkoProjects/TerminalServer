#include <string.h>
#include <ctype.h>
#include "tapes.h"
#include "util.h"
#include "system/fs/sys_fs.h"

const struct tape_functions tapes[] = {
    { .mount = &tu58_mount, .dismount = &tu58_dismount },
};

#define NUM_TAPES (sizeof(tapes) / sizeof(struct tape_functions))


// MOUNT <file> [ON] PORT n DEVICE|UNIT m
COMMAND(tapes_mount) {
    int ano = 0;
    uint32_t portno = 0;
    uint32_t unit = 0;
    SYS_FS_FSTAT fstat;

    if (argc < 5) {
        return ERR_INCOMPLETE;
    }
    
    const char *filename = argv[ano++];
    if (strcasecmp(argv[ano], "on") == 0) {
        ano++;
    }
    
    if (strncasecmp(argv[ano], "PORT", safe_strlen(argv[ano], __FILE__, __LINE__)) != 0) {
        return ERR_UNKNOWN;
    }
    
    ano++;
    
    if (!isdigit(argv[ano][0])) {
        return ERR_UNKNOWN;
    }
    
    portno = strtoul(argv[ano], NULL, 10);
    ano++;
    
    if (strncasecmp(argv[ano], "DEVICE", safe_strlen(argv[ano], __FILE__, __LINE__)) != 0) {
        if (strncasecmp(argv[ano], "UNIT", safe_strlen(argv[ano], __FILE__, __LINE__)) != 0) {
            return ERR_UNKNOWN;
        }
    }
    
    ano++;
    
    if (!isdigit(argv[ano][0])) {
        return ERR_UNKNOWN;
    }
    
    unit = strtoul(argv[ano], NULL, 10);
    
    
    struct port *tp = get_port_by_number(portno);
    
    if (!tp) return ERR_BADPORT;
    if (tp->access < ACCESS_TU58) return ERR_BADPORT;
    
    
    fstat.lfname = NULL;
    fstat.lfsize = 0;
    
    if (SYS_FS_FileStat(filename, &fstat) == SYS_FS_RES_FAILURE) {
        return ERR_FILENOTFOUND;
    }
    
    port_printf(port, "Mounting %s on %s unit %d\r\n", filename, tp->name, unit);
    
    if (port_access_functions[tp->access].mount) {
        if (port_access_functions[tp->access].mount(filename, tp, unit) == false) {
            return ERR_MOUNTFAIL;
        }
    }
    return ERR_OK;

}

void tapes_dismount_all() {
    for (struct port *port = ports; port; port = port->next) {
        if (port_access_functions[port->access].dismount) {
            for (int unit = 0; unit < port_access_functions[port->access].units; unit++) {
                port_access_functions[port->access].dismount(port, unit);
            }
        }
    }
}

void tapes_mount_all() {
    char tmp[128];
    char *ptr = NULL;
    SYS_FS_HANDLE automount = SYS_FS_FileOpen("automount.txt", SYS_FS_FILE_OPEN_READ);
    if (automount == SYS_FS_HANDLE_INVALID) {
        return;
    }
    while (SYS_FS_FileStringGet(automount, tmp, 128) == SYS_FS_RES_SUCCESS) {
        char *key = strtok_r(tmp, "=\n", &ptr);
        char *val = strtok_r(NULL, "\n", &ptr);
        if (val != NULL) {
            char *portno = strtok_r(key, ".", &ptr);
            char *unitno = strtok_r(NULL, ".", &ptr);
            struct port *port = get_port_by_number(strtoul(portno, NULL, 10));
            uint32_t unit = strtoul(unitno, NULL, 10);
            if (port) {
                if (port_access_functions[port->access].mount) {
                    port_access_functions[port->access].mount(val, port, unit);
                }
            }
        }
    }
    SYS_FS_FileClose(automount);
}