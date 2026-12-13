/*
 * Vendored from AmiSSH Source/core/sftp.h for AmiFTP.
 * Standalone: error codes match ssh.h / amissh.library without linking the
 * full SSH protocol core (transport is amissh.library + sftp_amissh_io).
 */
#ifndef SSH_SFTP_H
#define SSH_SFTP_H

/* Same values as AmiSSH Source/core/ssh.h */
#ifndef SSH_OK
#define SSH_OK               0
#define SSH_ERR             -1
#define SSH_ERR_NET         -2
#define SSH_ERR_PROTO       -3
#define SSH_ERR_HOSTKEY     -4
#define SSH_ERR_AUTH        -5
#define SSH_ERR_CLOSED      -6
#define SSH_ERR_MEM         -7
#define SSH_ERR_WOULDBLOCK  -8
#endif

#define SSH_FXP_INIT            1
#define SSH_FXP_VERSION         2
#define SSH_FXP_OPEN            3
#define SSH_FXP_CLOSE           4
#define SSH_FXP_READ            5
#define SSH_FXP_WRITE           6
#define SSH_FXP_LSTAT           7
#define SSH_FXP_FSTAT           8
#define SSH_FXP_SETSTAT         9
#define SSH_FXP_FSETSTAT        10
#define SSH_FXP_OPENDIR         11
#define SSH_FXP_READDIR         12
#define SSH_FXP_REMOVE          13
#define SSH_FXP_MKDIR           14
#define SSH_FXP_RMDIR           15
#define SSH_FXP_REALPATH        16
#define SSH_FXP_STAT            17
#define SSH_FXP_RENAME          18
#define SSH_FXP_READLINK        19
#define SSH_FXP_SYMLINK         20
#define SSH_FXP_STATUS          101
#define SSH_FXP_HANDLE          102
#define SSH_FXP_DATA            103
#define SSH_FXP_NAME            104
#define SSH_FXP_ATTRS           105

#define SSH_FXF_READ            0x00000001UL
#define SSH_FXF_WRITE           0x00000002UL
#define SSH_FXF_APPEND          0x00000004UL
#define SSH_FXF_CREAT           0x00000008UL
#define SSH_FXF_TRUNC           0x00000010UL
#define SSH_FXF_EXCL            0x00000020UL

#define SSH_FILEXFER_ATTR_SIZE        0x00000001UL
#define SSH_FILEXFER_ATTR_UIDGID      0x00000002UL
#define SSH_FILEXFER_ATTR_PERMISSIONS 0x00000004UL
#define SSH_FILEXFER_ATTR_ACMODTIME   0x00000008UL

#define SSH_FX_OK                    0
#define SSH_FX_EOF                   1
#define SSH_FX_NO_SUCH_FILE          2
#define SSH_FX_PERMISSION_DENIED     3
#define SSH_FX_FAILURE               4
#define SSH_FX_BAD_MESSAGE           5
#define SSH_FX_NO_CONNECTION         6
#define SSH_FX_CONNECTION_LOST       7
#define SSH_FX_OP_UNSUPPORTED        8

#define SFTP_HANDLE_MAX   256
#define SFTP_PATH_MAX     1024
#define SFTP_NAME_MAX     256
#define SFTP_IO_MAX       16384UL

struct sftp_u64 {
    unsigned long hi;
    unsigned long lo;
};

struct sftp_attrs {
    unsigned long flags;
    struct sftp_u64 size;
    unsigned long uid, gid;
    unsigned long permissions;
    unsigned long atime, mtime;
};

struct sftp_name {
    char filename[SFTP_NAME_MAX];
    char longname[SFTP_PATH_MAX];
    struct sftp_attrs attrs;
};

struct sftp_transport {
    void *ctx;
    int (*write)(void *ctx, const unsigned char *p, unsigned long n);
    long (*read)(void *ctx, unsigned char *p, unsigned long n);
    int (*pump)(void *ctx);
};

struct sftp;

struct sftp *sftp_new(struct sftp_transport *t);
void sftp_free(struct sftp *sf);

int sftp_init(struct sftp *sf);

int sftp_realpath(struct sftp *sf, const char *path,
                  char *out, unsigned long out_len);
int sftp_stat(struct sftp *sf, const char *path, struct sftp_attrs *a);
int sftp_lstat(struct sftp *sf, const char *path, struct sftp_attrs *a);
int sftp_setstat(struct sftp *sf, const char *path,
                 const struct sftp_attrs *a);

int sftp_mkdir(struct sftp *sf, const char *path, unsigned long mode);
int sftp_rmdir(struct sftp *sf, const char *path);
int sftp_remove(struct sftp *sf, const char *path);
int sftp_rename(struct sftp *sf, const char *oldp, const char *newp);

int sftp_opendir(struct sftp *sf, const char *path, char *handle,
                 unsigned long *hlen);
int sftp_readdir(struct sftp *sf, const char *handle, unsigned long hlen,
                 struct sftp_name *names, int maxn, int *got);
int sftp_closedir(struct sftp *sf, const char *handle, unsigned long hlen);

int sftp_open(struct sftp *sf, const char *path, unsigned long pflags,
              const struct sftp_attrs *a, char *handle, unsigned long *hlen);
int sftp_close(struct sftp *sf, const char *handle, unsigned long hlen);
int sftp_read(struct sftp *sf, const char *handle, unsigned long hlen,
              const struct sftp_u64 *off, unsigned long len,
              unsigned char *out, unsigned long *got);
int sftp_write(struct sftp *sf, const char *handle, unsigned long hlen,
               const struct sftp_u64 *off, const unsigned char *data,
               unsigned long len);

int sftp_get(struct sftp *sf, const char *remote,
             int (*sink)(void *ctx, const unsigned char *p, unsigned long n),
             void *ctx, struct sftp_attrs *out_attrs);
int sftp_put(struct sftp *sf, const char *remote,
             int (*source)(void *ctx, unsigned char *p, unsigned long n,
                           unsigned long *got),
             void *ctx, const struct sftp_attrs *attrs);

void sftp_u64_from_ulong(struct sftp_u64 *u, unsigned long v);
void sftp_u64_add(struct sftp_u64 *u, unsigned long n);
int sftp_u64_is_zero(const struct sftp_u64 *u);

const char *sftp_status_string(unsigned long code);

#endif
