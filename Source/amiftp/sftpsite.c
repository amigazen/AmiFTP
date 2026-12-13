/*
 * AmiFTP SFTP site session using amissh.library + vendored SFTP v3 client.
 */

#include "AmiFTP.h"
#include "gui.h"

#include <libraries/amissh.h>
#include <proto/amissh.h>

#include "sftp.h"
#include "sftp_amissh_io.h"
#include "sftpsite.h"

struct Library *AmiSshBase = NULL;
BOOL AmiSshAvailable = FALSE;
int CurrentProtocol = PROTO_FTP;

static struct SSHSession *sftp_sess;
static struct SSHChannel *sftp_ch;
static struct amissh_sftp_ctx sftp_xctx;
static struct sftp_transport sftp_xf;
static struct sftp *sftp_sf;
static LONG sftp_sock = -1;
static char sftp_cwd[SFTP_PATH_MAX];
static int sftp_trust_asked;
int sftp_user_abort;
static char sftp_userbuf[32];
static char sftp_pwbuf[32];

extern struct Library *SocketBase;
extern int errno;

BOOL OpenAmiSsh(void)
{
    if (AmiSshBase)
	return TRUE;
    AmiSshBase = OpenLibrary(AMISSHNAME, AMISSHVERSION);
    AmiSshAvailable = (AmiSshBase != NULL) ? TRUE : FALSE;
    return AmiSshAvailable;
}

void CloseAmiSsh(void)
{
    sftp_quit_session();
    if (AmiSshBase) {
	CloseLibrary(AmiSshBase);
	AmiSshBase = NULL;
    }
    AmiSshAvailable = FALSE;
}

static LONG
ssh_wait(struct SSHSession *s, int run_process)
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
    /* Timeout: do not SshProcess. A blocking socket would recv() forever
     * and the Abort gadget would never run. */
    if (n == 0)
	return SSHERR_OK;
    /* Channel open / SFTP I/O need SshProcess. Auth must not: it steals
     * USERAUTH packets. SshConnect / SshAuthA parse themselves. */
    if (run_process)
	return SshProcess(s);
    return SSHERR_OK;
}

struct step_arg {
    struct SSHSession *s;
    struct TagItem *tags;
};

static LONG
step_connect(void *arg)
{
    return SshConnect(((struct step_arg *)arg)->s);
}

static LONG
step_auth(void *arg)
{
    struct step_arg *a = (struct step_arg *)arg;
    return SshAuthA(a->s, a->tags);
}

static LONG
run_until_ok(struct SSHSession *s, LONG (*step)(void *), void *arg)
{
    LONG r;
    int waits;

    waits = 0;
    for (;;) {
	r = step(arg);
	if (DEBUG && (r != SSHERR_WOULDBLOCK || (waits % 10) == 0))
	    DebugLog("ssh step rc=%ld wait=%d\n", (long)r, waits);
	if (r != SSHERR_WOULDBLOCK)
	    return r;
	r = ssh_wait(s, 0);
	if (r != SSHERR_OK && r != SSHERR_WOULDBLOCK)
	    return r;
	waits++;
	if (waits > 90) {
	    PrintConnectStatus("SSH timed out");
	    return SSHERR_NET;
	}
    }
}

/* Heap/static: prompt runs deep in the SSH stack; keep off the process stack. */
static char sftp_trust_text[400];

/* Route AmiSSH progress/errors through DebugLog (shell vs log window rules). */
static void __stdargs
sftp_output_fn(void *ctx, int ext, const unsigned char *p, unsigned long n)
{
    char line[200];
    unsigned long i;

    (void)ctx;
    (void)ext;
    if (p == NULL || n == 0)
	return;
    if (n >= sizeof(line))
	n = sizeof(line) - 1;
    memcpy(line, p, n);
    line[n] = '\0';
    for (i = n; i > 0; i--) {
	if (line[i - 1] != '\n' && line[i - 1] != '\r')
	    break;
	line[i - 1] = '\0';
    }
    if (line[0]) {
	PrintConnectStatus(line);
	if (DEBUG)
	    DebugLog("%s", line);
    }
}

static void __stdargs
sftp_log_fn(void *ctx, const char *msg)
{
    char line[256];
    int n;

    (void)ctx;
    if (!DEBUG || !msg)
	return;
    strncpy(line, msg, sizeof(line) - 1);
    line[sizeof(line) - 1] = '\0';
    n = (int)strlen(line);
    while (n > 0 && (line[n - 1] == '\n' || line[n - 1] == '\r'))
	line[--n] = '\0';
    if (n > 0)
	DebugLog("%s", line);
}

/*
 * AmiSSH host-key trust prompt ("yes"/"no", echo=1). Must not use ReqTools on
 * the main listbrowser while ConnectSite holds the window busy.
 */
/* Intuition trust requester; never Shell/CLI. */
static int
sftp_trust_host_gui(struct SSHSession *sess)
{
    char fp[80];
    LONG gadget;

    fp[0] = '\0';
    if (sess)
	SshHostKeyFingerprint(sess, fp, sizeof(fp));

    if (fp[0]) {
	sprintf(sftp_trust_text,
		"The SSH host key for this server is not in\n"
		"ENVARC:ssh/known_hosts.\n\n"
		"Fingerprint:\n%s\n\n"
		"Trust this host and save the key?",
		fp);
    }
    else {
	strcpy(sftp_trust_text,
	       "The SSH host key for this server is not in\n"
	       "ENVARC:ssh/known_hosts.\n\n"
	       "Trust this host and save the key?");
    }

    sftp_trust_asked = 1;
    gadget = AmiReqButtons(GetAmiFTPString(Str_AmiFTPRequest),
			   sftp_trust_text, "_Yes|_No");
    if (DEBUG)
	DebugLog("SSH host trust requester: %s\n",
		 (gadget == 1) ? "yes" : "no");
    return (gadget == 1) ? 1 : 0;
}

/*
 * AmiSSH (AC) calls this with stack args. AmiFTP is SAS/C PARAMETERS=REGISTERS,
 * so without __stdargs the 5th arg (echo) is garbage and we return -1 with
 * no requester.
 */
static long __stdargs
sftp_prompt_fn(void *ctx, const char *prompt, char *buf, unsigned long len,
	       int echo)
{
    (void)ctx;

    if (DEBUG)
	DebugLog("SSH prompt echo=%ld len=%lu text='%s'\n", (long)echo,
		 (unsigned long)len, prompt ? prompt : "");

    if (buf == NULL || len < 4)
	return -1;
    buf[0] = '\0';

    /* Host-key trust only. Do not reuse that GUI for kbd-interactive. */
    if (prompt && strstr(prompt, "continue connecting") != NULL) {
	if (sftp_trust_host_gui(sftp_sess))
	    strcpy(buf, "yes");
	else
	    strcpy(buf, "no");
	return (long)strlen(buf);
    }

    /* Password / keyboard-interactive: string requester, then return. */
    if (!AmiReqString(GetAmiFTPString(Str_AmiFTPRequest),
		      prompt ? prompt : "Password:",
		      "_Ok|_Cancel", buf, len, echo ? FALSE : TRUE, FALSE))
	return -1;
    return (long)strlen(buf);
}

static LONG
tcp_connect_host(const char *host, unsigned short port)
{
    struct mysockaddr_in sa;
    struct hostent *he;
    LONG fd, nb, res;
    ULONG mask, winmask = 0;
    extern Object *ConnectWin_Object;

    memset(&sa, 0, sizeof(sa));
    sa.sin_addr.s_addr = tcp_inetaddr((UBYTE *)host);
    if (sa.sin_addr.s_addr != (ULONG)-1) {
	sa.sin_family = AF_INET;
    }
    else {
	he = tcp_gethostbyname((UBYTE *)host);
	if (he == NULL || !he->h_addr_list || !he->h_addr_list[0]) {
	    PrintConnectStatus(GetAmiFTPString(Str_UnknownHost));
	    return -1;
	}
	sa.sin_family = he->h_addrtype;
	memcpy(&sa.sin_addr, he->h_addr_list[0], he->h_length);
    }
    fd = tcp_socket(sa.sin_family, SOCK_STREAM, 0);
    if (fd < 0)
	return -1;
    nb = 1;
    tcp_ioctl(fd, TCPFIONBIO, (char *)&nb);
    sa.sin_port = htons(port);
    errno = EINPROGRESS;
    res = tcp_connect(fd, &sa);
    if (ConnectWin_Object)
	GetAttr(WINDOW_SigMask, ConnectWin_Object, &winmask);
    while (res == -1 && errno == EINPROGRESS) {
	fd_set rs, ws, es;
	struct timeval tv;

	mask = winmask | AG_Signal | SIGBREAKF_CTRL_C;
	FD_ZERO(&rs);
	FD_SET(fd, &rs);
	FD_ZERO(&ws);
	FD_SET(fd, &ws);
	FD_ZERO(&es);
	FD_SET(fd, &es);
	tv.tv_sec = 80L;
	tv.tv_usec = 0;
	res = tcp_waitselect(fd + 1, &rs, &ws, &es, &tv, &mask);
	if (mask & SIGBREAKF_CTRL_C) {
	    tcp_closesocket(fd);
	    return -1;
	}
	if (mask & AG_Signal)
	    HandleAmigaGuide();
	if (mask & winmask) {
	    if (HandleConnectIDCMP()) {
		tcp_closesocket(fd);
		return -1;
	    }
	}
	else if (res > 0) {
	    struct sockaddr_in in;
	    LONG len;
	    long on = 1;

	    /* AmiSSH is pull-model: the socket must stay non-blocking. */
	    tcp_ioctl(fd, TCPFIONBIO, (char *)&on);
	    len = sizeof(in);
	    if (tcp_getpeername(fd, (struct sockaddr *)&in, &len) == 0)
		return fd;
	    tcp_closesocket(fd);
	    return -1;
	}
	else if (res == 0) {
	    timedout = 1;
	    tcp_closesocket(fd);
	    return -1;
	}
	errno = EINPROGRESS;
	res = -1;
    }
    if (res == 0) {
	nb = 1;
	tcp_ioctl(fd, TCPFIONBIO, (char *)&nb);
	return fd;
    }
    tcp_closesocket(fd);
    return -1;
}

static void
join_remote(char *out, unsigned long olen, const char *path)
{
    if (path == NULL || path[0] == '\0')
	path = ".";
    if (path[0] == '/') {
	strncpy(out, path, olen - 1);
	out[olen - 1] = '\0';
	return;
    }
    if (sftp_cwd[0] == '\0' || (sftp_cwd[0] == '/' && sftp_cwd[1] == '\0')) {
	out[0] = '/';
	strncpy(out + 1, path, olen - 2);
	out[olen - 1] = '\0';
    }
    else {
	strncpy(out, sftp_cwd, olen - 1);
	out[olen - 1] = '\0';
	if (strlen(out) + 1 + strlen(path) < olen) {
	    strcat(out, "/");
	    strcat(out, path);
	}
    }
}

static int
sftp_fail(const char *msg)
{
    if (!sftp_user_abort && msg)
	PrintConnectStatus(msg);
    sftp_quit_session();
    return sftp_user_abort ? CONN_ABORTED : CONN_ERROR;
}

void sftp_quit_session(void)
{
    if (sftp_sf) {
	sftp_free(sftp_sf);
	sftp_sf = NULL;
    }
    if (sftp_ch) {
	SshChannelClose(sftp_ch);
	sftp_ch = NULL;
    }
    if (sftp_sess) {
	SshClose(sftp_sess);
	sftp_sess = NULL;
    }
    if (sftp_sock >= 0) {
	tcp_closesocket(sftp_sock);
	sftp_sock = -1;
    }
    sftp_cwd[0] = '\0';
    if (CurrentProtocol == PROTO_SFTP)
	CurrentProtocol = PROTO_FTP;
}

int sftp_openhost(char *host, char *login, char *password, short port)
{
    struct TagItem otags[14], atags[6], ctags[3];
    struct step_arg sa;
    unsigned short useport;
    LONG rc;
    int i;
    char kh_file[256];

    if (!AmiSshAvailable || !SocketBase || !host || !login)
	return CONN_ERROR;

    /* SFTP has no anonymous convention; ask if the site bar omitted user. */
    if (stricmp(login, "anonymous") == 0) {
	sftp_userbuf[0] = '\0';
	sftp_pwbuf[0] = '\0';
	if (!AmiReqString(GetAmiFTPString(Str_AmiFTPRequest),
			  "SFTP user name:", "_Ok|_Cancel",
			  sftp_userbuf, sizeof(sftp_userbuf), FALSE, FALSE))
	    return CONN_ERROR;
	if (!AmiReqString(GetAmiFTPString(Str_PasswordRequest),
			  "SFTP password:", "_Ok|_Cancel",
			  sftp_pwbuf, sizeof(sftp_pwbuf), TRUE, FALSE))
	    return CONN_ERROR;
	login = sftp_userbuf;
	password = sftp_pwbuf;
    }

    sftp_quit_session();
    sftp_trust_asked = 0;
    sftp_user_abort = 0;

    useport = (port == 0) ? 22 : (unsigned short)port;
    sftp_sock = tcp_connect_host(host, useport);
    if (sftp_sock < 0)
	return timedout ? CONN_ERROR : CONN_ABORTED;

    strncpy(kh_file, "ENVARC:ssh/known_hosts", sizeof(kh_file) - 1);
    kh_file[sizeof(kh_file) - 1] = '\0';

    i = 0;
    otags[i].ti_Tag = SSHA_Host;
    otags[i++].ti_Data = (ULONG)host;
    otags[i].ti_Tag = SSHA_Port;
    otags[i++].ti_Data = (ULONG)useport;
    otags[i].ti_Tag = SSHA_User;
    otags[i++].ti_Data = (ULONG)login;
    otags[i].ti_Tag = SSHA_Socket;
    otags[i++].ti_Data = (ULONG)sftp_sock;
    otags[i].ti_Tag = SSHA_SocketBase;
    otags[i++].ti_Data = (ULONG)SocketBase;
    otags[i].ti_Tag = SSHA_ErrnoPtr;
    otags[i++].ti_Data = (ULONG)&errno;
    otags[i].ti_Tag = SSHA_KnownHosts;
    otags[i++].ti_Data = (ULONG)kh_file;
    otags[i].ti_Tag = SSHA_PromptFn;
    otags[i++].ti_Data = (ULONG)sftp_prompt_fn;
    otags[i].ti_Tag = SSHA_OutputFn;
    otags[i++].ti_Data = (ULONG)sftp_output_fn;
    if (DEBUG) {
	otags[i].ti_Tag = SSHA_LogFn;
	otags[i++].ti_Data = (ULONG)sftp_log_fn;
    }
    otags[i].ti_Tag = TAG_DONE;
    otags[i].ti_Data = 0;

    sftp_sess = SshOpenA(otags);
    if (!sftp_sess)
	return sftp_fail("SSH session open failed");

    sa.s = sftp_sess;
    sa.tags = NULL;
    rc = run_until_ok(sftp_sess, step_connect, &sa);
    if (rc == SSHERR_HOSTKEY) {
	int accept;

	/* Prompt hook often never runs (AC stack vs SAS/C registers).
	 * Ask here in AmiFTP, then store and reconnect cleanly. */
	if (sftp_trust_asked)
	    accept = 0;
	else
	    accept = sftp_trust_host_gui(sftp_sess);
	if (accept && SshKnownHostsAdd(sftp_sess) == SSHERR_OK) {
	    sftp_quit_session();
	    return sftp_openhost(host, login, password, port);
	}
	return sftp_fail(SshGetErrorString(rc));
    }
    if (rc != SSHERR_OK)
	return sftp_fail(SshGetErrorString(rc));

    i = 0;
    if (password && password[0]) {
	atags[i].ti_Tag = SSHA_Password;
	atags[i++].ti_Data = (ULONG)password;
    }
    /* Do not try ENVARC identity files on the first SFTP login; Rebex
     * (and similar) advertise publickey then stall if we probe it. */
    atags[i].ti_Tag = TAG_DONE;
    atags[i].ti_Data = 0;
    sa.tags = atags;
    rc = run_until_ok(sftp_sess, step_auth, &sa);
    if (rc != SSHERR_OK)
	return sftp_fail(SshGetErrorString(rc));

    i = 0;
    ctags[i].ti_Tag = SSHA_Subsystem;
    ctags[i++].ti_Data = (ULONG)"sftp";
    ctags[i].ti_Tag = TAG_DONE;
    ctags[i].ti_Data = 0;
    sftp_ch = SshChannelOpenA(sftp_sess, ctags);
    if (DEBUG)
	DebugLog("sftp channel open %s ready=%ld\n",
		 sftp_ch ? "ok" : "fail",
		 sftp_ch ? (long)SshChannelReady(sftp_ch) : 0L);
    if (!sftp_ch)
	return sftp_fail("SFTP channel open failed");
    i = 0;
    while (!SshChannelReady(sftp_ch)) {
	if (DEBUG)
	    DebugLog("sftp channel wait %d\n", i);
	rc = ssh_wait(sftp_sess, 1);
	if (rc != SSHERR_OK && rc != SSHERR_WOULDBLOCK)
	    return sftp_fail(SshGetErrorString(rc));
	i++;
	if (i > 90)
	    return sftp_fail("SFTP channel timed out");
    }

    amissh_sftp_bind(&sftp_xf, &sftp_xctx, sftp_sess, sftp_ch);
    sftp_sf = sftp_new(&sftp_xf);
    if (DEBUG)
	DebugLog("sftp_init begin\n");
    if (!sftp_sf || sftp_init(sftp_sf) != SSH_OK)
	return sftp_fail("SFTP protocol init failed");
    if (DEBUG)
	DebugLog("sftp_init ok\n");
    if (sftp_realpath(sftp_sf, ".", sftp_cwd, sizeof(sftp_cwd)) != SSH_OK)
	strcpy(sftp_cwd, ".");

    strncpy(CurrentState.CurrentSite, host, sizeof(CurrentState.CurrentSite) - 1);
    CurrentState.CurrentSite[sizeof(CurrentState.CurrentSite) - 1] = '\0';
    CurrentState.Port = useport;
    UpdateSiteName(CurrentState.CurrentSite);
    UpdateRemoteDir(sftp_cwd);
    strncpy(CurrentState.CurrentRemoteDir, sftp_cwd,
	    sizeof(CurrentState.CurrentRemoteDir) - 1);
    CurrentState.CurrentRemoteDir[sizeof(CurrentState.CurrentRemoteDir) - 1] = '\0';

    connected = 1;
    CurrentProtocol = PROTO_SFTP;
    remote_os_type = REMOTE_OS_UNIX;
    return CONN_OK;
}

int sftp_change_remote_dir(char *s, int force)
{
    char full[SFTP_PATH_MAX], real[SFTP_PATH_MAX];

    (void)force;
    if (!sftp_sf || !s)
	return 1;
    if (!strcmp(s, "."))
	return 0;
    join_remote(full, sizeof(full), s);
    if (sftp_realpath(sftp_sf, full, real, sizeof(real)) != SSH_OK) {
	ShowErrorReq(GetAmiFTPString(Str_NoSuchDir), s);
	return 1;
    }
    strncpy(sftp_cwd, real, sizeof(sftp_cwd) - 1);
    sftp_cwd[sizeof(sftp_cwd) - 1] = '\0';
    strncpy(CurrentState.CurrentRemoteDir, sftp_cwd,
	    sizeof(CurrentState.CurrentRemoteDir) - 1);
    CurrentState.CurrentRemoteDir[sizeof(CurrentState.CurrentRemoteDir) - 1] = '\0';
    UpdateRemoteDir(sftp_cwd);
    return 0;
}

static void
fmt_mtime(unsigned long mtime, char *buf, unsigned long buflen)
{
    /* Compact numeric date; listbrowser only needs a short string. */
    if (buflen < 12) {
	buf[0] = '\0';
	return;
    }
    sprintf(buf, "%lu", (unsigned long)mtime);
}

struct List *sftp_read_remote_dir(void)
{
    struct List *filelist;
    char handle[SFTP_HANDLE_MAX];
    unsigned long hlen;
    struct sftp_name *names;
    int got, i, rc;
    char owner[16], group[16], date[32];
    mode_t mode;
    size_t size;

    filelist = NULL;
    names = NULL;
    if (!sftp_sf)
	return NULL;

    filelist = (struct List *)malloc(sizeof(struct List));
    if (!filelist) {
	ShowErrorReq(GetAmiFTPString(Str_Outofmem));
	return NULL;
    }
    NewList(filelist);

    names = (struct sftp_name *)AllocVec(sizeof(struct sftp_name) * 16,
					MEMF_PUBLIC | MEMF_CLEAR);
    if (!names) {
	free(filelist);
	ShowErrorReq(GetAmiFTPString(Str_Outofmem));
	return NULL;
    }

    rc = sftp_opendir(sftp_sf, sftp_cwd, handle, &hlen);
    if (rc != SSH_OK) {
	FreeVec(names);
	return filelist;
    }

    for (;;) {
	rc = sftp_readdir(sftp_sf, handle, hlen, names, 16, &got);
	if (rc == SSH_FX_EOF)
	    break;
	if (rc != SSH_OK) {
	    sftp_closedir(sftp_sf, handle, hlen);
	    FreeVec(names);
	    return filelist;
	}
	for (i = 0; i < got; i++) {
	    if (!strcmp(names[i].filename, ".") ||
		!strcmp(names[i].filename, ".."))
		continue;
	    mode = (mode_t)names[i].attrs.permissions;
	    if (!(names[i].attrs.flags & SSH_FILEXFER_ATTR_PERMISSIONS)) {
		/* Guess directory from trailing slash in longname if any. */
		mode = S_IFREG | 0644;
		if (names[i].longname[0] == 'd')
		    mode = S_IFDIR | 0755;
	    }
	    size = 0;
	    if (names[i].attrs.flags & SSH_FILEXFER_ATTR_SIZE)
		size = (size_t)names[i].attrs.size.lo;
	    sprintf(owner, "%lu", (unsigned long)names[i].attrs.uid);
	    sprintf(group, "%lu", (unsigned long)names[i].attrs.gid);
	    if (names[i].attrs.flags & SSH_FILEXFER_ATTR_ACMODTIME)
		fmt_mtime(names[i].attrs.mtime, date, sizeof(date));
	    else
		strcpy(date, "-");
	    add_direntry(filelist, names[i].filename, date, owner, group,
			 mode, size, SortMode, remote_sort_direction);
	}
    }
    sftp_closedir(sftp_sf, handle, hlen);
    FreeVec(names);
    return filelist;
}

struct dos_sink {
    BPTR fh;
};

static int
sink_dos(void *ctx, const unsigned char *p, unsigned long n)
{
    struct dos_sink *d = (struct dos_sink *)ctx;
    LONG w;

    w = Write(d->fh, (APTR)p, (LONG)n);
    return w == (LONG)n ? 0 : -1;
}

struct dos_src {
    BPTR fh;
};

static int
source_dos(void *ctx, unsigned char *p, unsigned long n, unsigned long *got)
{
    struct dos_src *d = (struct dos_src *)ctx;
    LONG r;

    r = Read(d->fh, (APTR)p, (LONG)n);
    if (r < 0)
	return -1;
    *got = (unsigned long)r;
    return 0;
}

int sftp_get_file(char *name, char *localname, int size)
{
    char full[SFTP_PATH_MAX];
    struct dos_sink sink;
    int rc;
    ULONG restartpoint = 0;

    (void)size;
    if (!sftp_sf || !name || !localname)
	return TRSF_FAILED;
    if (CheckExists(localname, size, &restartpoint))
	return TRSF_OK;
    /* Restart not supported on this SFTP path yet. */
    join_remote(full, sizeof(full), name);
    sink.fh = Open((STRPTR)localname, MODE_NEWFILE);
    if (!sink.fh)
	return TRSF_BADFILE;
    rc = sftp_get(sftp_sf, full, sink_dos, &sink, NULL);
    Close(sink.fh);
    if (rc != SSH_OK) {
	DeleteFile((STRPTR)localname);
	return TRSF_FAILED;
    }
    return TRSF_OK;
}

int sftp_put_file(char *localpath, char *remotepath)
{
    char full[SFTP_PATH_MAX];
    struct dos_src src;
    int rc;

    if (!sftp_sf || !localpath || !remotepath)
	return TRSF_FAILED;
    join_remote(full, sizeof(full), remotepath);
    src.fh = Open((STRPTR)localpath, MODE_OLDFILE);
    if (!src.fh)
	return TRSF_BADFILE;
    rc = sftp_put(sftp_sf, full, source_dos, &src, NULL);
    Close(src.fh);
    return (rc == SSH_OK) ? TRSF_OK : TRSF_FAILED;
}

int sftp_make_dir(char *name)
{
    char full[SFTP_PATH_MAX];

    if (!sftp_sf || !name)
	return 0;
    join_remote(full, sizeof(full), name);
    return (sftp_mkdir(sftp_sf, full, 0755) == SSH_OK) ? 1 : 0;
}

int sftp_delete_path(char *name, int isdir)
{
    char full[SFTP_PATH_MAX];
    int rc;

    if (!sftp_sf || !name)
	return 0;
    join_remote(full, sizeof(full), name);
    if (isdir)
	rc = sftp_rmdir(sftp_sf, full);
    else
	rc = sftp_remove(sftp_sf, full);
    return (rc == SSH_OK) ? 1 : 0;
}

int sftp_rename_path(char *oldname, char *newname)
{
    char fold[SFTP_PATH_MAX], fnew[SFTP_PATH_MAX];

    if (!sftp_sf || !oldname || !newname)
	return 0;
    join_remote(fold, sizeof(fold), oldname);
    join_remote(fnew, sizeof(fnew), newname);
    return (sftp_rename(sftp_sf, fold, fnew) == SSH_OK) ? 1 : 0;
}
