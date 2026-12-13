/*
 * AmiFTP SFTP session — optional when amissh.library is available.
 */
#ifndef AMIFTP_SFTPSITE_H
#define AMIFTP_SFTPSITE_H

enum {
    PROTO_FTP = 0,
    PROTO_SFTP = 1
};

/* Non-zero when OpenLibrary("amissh.library") succeeded. */
extern BOOL AmiSshAvailable;

BOOL OpenAmiSsh(void);
void CloseAmiSsh(void);

/* Active connection protocol (PROTO_FTP or PROTO_SFTP). */
extern int CurrentProtocol;

int sftp_openhost(char *host, char *login, char *password, short port);
void sftp_quit_session(void);
/* Set when the connect Abort gadget is hit during SSH/SFTP I/O. */
extern int sftp_user_abort;

int sftp_change_remote_dir(char *s, int force);
struct List *sftp_read_remote_dir(void);
int sftp_get_file(char *name, char *localname, int size);
int sftp_put_file(char *localpath, char *remotepath);
int sftp_make_dir(char *name);
int sftp_delete_path(char *name, int isdir);
int sftp_rename_path(char *oldname, char *newname);

#endif
