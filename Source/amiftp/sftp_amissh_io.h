/*
 * Bind portable sftp_transport to amissh.library channel LVOs.
 * Adapted from AmiSSH Source/plat/amissh_sftp_io.h for AmiFTP.
 */
#ifndef AMIFTP_SFTP_AMISSH_IO_H
#define AMIFTP_SFTP_AMISSH_IO_H

#include <libraries/amissh.h>
#include "sftp.h"

struct amissh_sftp_ctx {
    struct SSHSession *s;
    struct SSHChannel *ch;
};

void amissh_sftp_bind(struct sftp_transport *t, struct amissh_sftp_ctx *ctx,
                      struct SSHSession *s, struct SSHChannel *ch);

#endif
