/*
 * sftp_transport over amissh.library — uses AmiFTP's tcp_waitselect so the
 * connect window / Ctrl-C mask can be merged by the caller later if needed.
 * Adapted from AmiSSH Source/plat/amissh_sftp_io.c.
 */

#include "AmiFTP.h"
#include "gui.h"

#include <libraries/amissh.h>
#include <proto/amissh.h>

#include "sftp.h"
#include "sftp_amissh_io.h"

extern struct Library *SocketBase;

static LONG
wait_process(struct SSHSession *s)
{
    fd_set rfds, wfds;
    LONG sock, n;
    ULONG sigs;
    ULONG winmask = 0;
    struct timeval tv;
    extern Object *ConnectWin_Object;

    sock = SshGetSocket(s);
    FD_ZERO(&rfds);
    FD_SET(sock, &rfds);
    sigs = SIGBREAKF_CTRL_C | AG_Signal;
    if (ConnectWin_Object)
	GetAttr(WINDOW_SigMask, ConnectWin_Object, &winmask);
    sigs |= winmask;
    tv.tv_sec = 1;
    tv.tv_usec = 0;
    if (SshWantWrite(s)) {
	FD_ZERO(&wfds);
	FD_SET(sock, &wfds);
	n = tcp_waitselect(sock + 1, &rfds, &wfds, NULL, &tv, &sigs);
    }
    else {
	n = tcp_waitselect(sock + 1, &rfds, NULL, NULL, &tv, &sigs);
    }
    if (sigs & SIGBREAKF_CTRL_C)
	return SSHERR_NET;
    if (sigs & AG_Signal)
	HandleAmigaGuide();
    if (winmask && (sigs & winmask)) {
	if (HandleConnectIDCMP()) {
	    sftp_user_abort = 1;
	    return SSHERR_NET;
	}
    }
    if (n < 0)
	return SSHERR_NET;
    /* Do not recv() unless WaitSelect saw the socket; blocking sockets hang. */
    if (n == 0)
	return SSHERR_OK;
    return SshProcess(s);
}

static int
lib_write(void *v, const unsigned char *p, unsigned long n)
{
    struct amissh_sftp_ctx *c = (struct amissh_sftp_ctx *)v;
    LONG r;

    for (;;) {
	r = SshChannelWrite(c->ch, (APTR)p, (LONG)n);
	if (r == (LONG)n)
	    return SSH_OK;
	if (r != SSHERR_WOULDBLOCK)
	    return (int)r;
	r = wait_process(c->s);
	if (r != SSHERR_OK && r != SSHERR_WOULDBLOCK)
	    return (int)r;
    }
}

static long
lib_read(void *v, unsigned char *p, unsigned long n)
{
    struct amissh_sftp_ctx *c = (struct amissh_sftp_ctx *)v;
    LONG got;

    got = SshChannelRead(c->ch, (APTR)p, (LONG)n);
    if (got > 0)
	return (long)got;
    if (got < 0 && got != SSHERR_WOULDBLOCK)
	return (long)got;
    return 0;
}

static int
lib_pump(void *v)
{
    struct amissh_sftp_ctx *c = (struct amissh_sftp_ctx *)v;
    LONG r;

    r = wait_process(c->s);
    if (r == SSHERR_WOULDBLOCK)
	return SSH_OK;
    if (r == SSHERR_OK)
	return SSH_OK;
    return (int)r;
}

void
amissh_sftp_bind(struct sftp_transport *t, struct amissh_sftp_ctx *ctx,
                 struct SSHSession *s, struct SSHChannel *ch)
{
    ctx->s = s;
    ctx->ch = ch;
    t->ctx = ctx;
    t->write = lib_write;
    t->read = lib_read;
    t->pump = lib_pump;
}
