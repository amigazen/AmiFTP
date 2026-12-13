/*
 * SPDX-License-Identifier: Apache-2.0
 * Copyright 2026 amigazen project
 *
 * amissh.h - Public API for amissh.library (Sesshin SSH-2 client core).
 *
 * Pull model: SshConnect / SshAuthA / SshChannelOpenA / SshProcess may
 * return SSHERR_WOULDBLOCK.  The library never WaitSelects; the caller
 * waits on SshGetSocket() (and writability when SshWantWrite() is true).
 */
#ifndef LIBRARIES_AMISSH_H
#define LIBRARIES_AMISSH_H

#ifndef EXEC_TYPES_H
#include <exec/types.h>
#endif
#ifndef UTILITY_TAGITEM_H
#include <utility/tagitem.h>
#endif
#ifndef UTILITY_HOOKS_H
#include <utility/hooks.h>
#endif

#define AMISSHNAME      "amissh.library"
#define AMISSHVERSION   1

struct SSHSession;
struct SSHChannel;

/* Same numeric values as the portable core (SSH_ERR_*). */
#define SSHERR_OK            0
#define SSHERR_FAIL         -1
#define SSHERR_NET          -2
#define SSHERR_PROTO        -3
#define SSHERR_HOSTKEY      -4
#define SSHERR_AUTH         -5
#define SSHERR_CLOSED       -6
#define SSHERR_MEM          -7
#define SSHERR_WOULDBLOCK   -8

/****************************************************************************/
/* SshOpenA tags                                                            */
/****************************************************************************/

#define SSHA_Host               (TAG_USER + 0x2001)  /* STRPTR */
#define SSHA_Port               (TAG_USER + 0x2002)  /* ULONG, default 22 */
#define SSHA_User               (TAG_USER + 0x2003)  /* STRPTR */
#define SSHA_Socket             (TAG_USER + 0x2004)  /* LONG connected fd */
#define SSHA_SocketBase         (TAG_USER + 0x2005)  /* struct Library * */
#define SSHA_ErrnoPtr           (TAG_USER + 0x2006)  /* APTR */
#define SSHA_KnownHosts         (TAG_USER + 0x2007)  /* STRPTR path */
#define SSHA_Verbose            (TAG_USER + 0x2008)  /* BOOL */
#define SSHA_LogHook            (TAG_USER + 0x2009)  /* struct Hook * (unused) */
#define SSHA_PromptHook         (TAG_USER + 0x200A)  /* struct Hook * (unused) */
#define SSHA_OutputHook         (TAG_USER + 0x200B)  /* struct Hook * (unused) */
#define SSHA_HostKeyHook        (TAG_USER + 0x200C)  /* struct Hook * (unused) */
/* C callbacks (preferred for CLI tools); ctx is SSHA_HookCtx */
#define SSHA_LogFn              (TAG_USER + 0x200D)  /* void (*)(void *, const char *) */
#define SSHA_PromptFn           (TAG_USER + 0x200E)  /* long (*)(void *, const char *, char *, unsigned long, int) */
#define SSHA_OutputFn           (TAG_USER + 0x200F)  /* void (*)(void *, int, const unsigned char *, unsigned long) */
#define SSHA_HookCtx            (TAG_USER + 0x2010)  /* APTR */

/****************************************************************************/
/* SshAuthA tags                                                            */
/****************************************************************************/

#define SSHA_Password           (TAG_USER + 0x2101)  /* STRPTR or NULL */
#define SSHA_IdentityFile       (TAG_USER + 0x2102)  /* STRPTR; repeatable */
#define SSHA_KeyData            (TAG_USER + 0x2103)  /* APTR openssh-key-v1 */
#define SSHA_KeyDataLen         (TAG_USER + 0x2104)  /* ULONG */

/****************************************************************************/
/* SshChannelOpenA tags                                                     */
/****************************************************************************/

#define SSHA_Term               (TAG_USER + 0x2201)  /* STRPTR; pty */
#define SSHA_Cols               (TAG_USER + 0x2202)  /* ULONG */
#define SSHA_Rows               (TAG_USER + 0x2203)  /* ULONG */
#define SSHA_Command            (TAG_USER + 0x2204)  /* STRPTR exec */
#define SSHA_Subsystem          (TAG_USER + 0x2205)  /* STRPTR e.g. "sftp" */

#endif /* LIBRARIES_AMISSH_H */
