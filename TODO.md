# AmiFTP – possible future ideas

---

## Possible future ideas

### Preferences / config
- Prefs: configurable number of directories in cache (from NextRelease).
- Prefs: "Delete viewed files on exit" option (from NextRelease).
- Prefs: UpdateGaugeRate (transfer gauge update rate).
- Prefs: Buffer size (transfer buffer).
- Prefs: Font preferences (proportional and fixed fonts for listview / rest of UI).
- Prefs: User-defined maximum number of dirs in cache.
- Longer pattern string for "hide Aminet dirs" (ADT pattern).
- Change location of preferences to ENV:AmiFTP directory

### UI / behaviour
- Clear "Current ftp-site" gadget after disconnect.
- ".." (parent directory) in the listview.
- Different sort algorithms (e.g. by size, by type).
- List directories first (or last) in file list.
- Highlight directories in the listview.
- Update "number of files" (and bytes selected, free space) while reading dir.
- Transfer window: show "x MB/KB left" or similar during transfer.
- More / clearer status messages (e.g. "Logging in...", connection steps).
- Center all windows above the main window (or consistent window positioning).
- ListBrowser layout: nest one level deeper with single child, REACTION_BackFill, LAYERS_BACKFILL (from original todo; Reaction/ClassAct GUI).

### Transfer
- Ask before overwriting existing files when transferring (if not already default).
- Skip instead of abort when transferring multiple files (skip one file, continue rest).
- Overwrite / Skip this file / Cancel transfer when file exists.
- Batch-get improvements (e.g. queue or batch behaviour).
- Ask server for size of links (SIZE command) for better progress.

### Menu / actions
- Select by pattern (from NextRelease; confirm if already in Menus).
- Tag/Untag all (if not already present).
- Sort sites (in sitelist / hotlist).
- Comments or notes for each site (in sitelist).

### Connection / site
- Set both host and directory before connecting (e.g. from URL or site string).
- Support `site:path` and `ftp://[user@]site[:port]/path` style input where missing.
- Reconnect (if not already present).

### ARexx
- GETATTR returning full filelist / dirlist (or extended FILELIST).
- STEM.aminetpath, STEM.aminetdescr (Aminet-related ARexx attributes).
- Tag/select files via ARexx.

### Other
- Log window improvements (if still CON:-only).
- Workbench path inheritance when launched from Workbench (if still an issue).

---

## Not going to do

Items that are obsolete, already implemented, or no longer relevant.

### Obsolete or removed
- Use AsyncIO (or "asyncio") routines for file transfer – AsyncIO dependency removed; AmigaDOS I/O used directly.
- TRSF_* enums as return codes from sendrequest() – internal implementation detail.
- Try NONBINDINGSOCKET / select() after connect – legacy socket approach; current code uses bsdsocket.library as standard.

### Already implemented (no longer TODO)
- Localize; on-line help; default viewer; Tooltype/CLI support; PORTNAME argument.
- OK/Cancel gadgets in Preferences; Delete function; RENAME; Makedir; Raw FTP command in menu; FTPCOMMAND in ARexx; DELETE via ARexx; ARexx VIEW; GETATTR FILELIST (or equivalent).
- Tag/Untag all; Select by pattern; Add current site to sitelist; Submenus in Hotlist (groups); Hide/show dot-files in Settings; Reconnect.
- Log window; SIZE for links (if already used for progress); Draw an icon.

### One-off / historical bug fixes (not future work)
- Fix double-click for ftp.aston.ac.uk; server.biologie.uni-erlangen.de empty dirs; rexxportname AmiFTP.0.1.2; HotList gadgets messed up; Transfer window appears twice when Get'ing links; Abort closing connect window; Activate subwindows only if main active; Parent->dir tagged Get disabled; Busy pointer when CD-ing or when deleting; "" when viewing files; timeout still thinking connected.
- "Permission denied" weird character; Update number of files while reading dir (if already done).

### 1990s-specific or low priority
- Bullets in password gadget; 'Reload' (if already present as Reload gadget); user/password requester when connecting via site-string gadget – keep only if still missing and desired.
- Specific server or site workarounds documented in old todo (e.g. cd to link behaviour) – document in FAQ or known issues instead of TODO.




	Copy TO version.c FROM temp_smk.tmp
	echo AmiFTP.cd AmiFTP_Cat.c=C_c_V21.sd
AmiFTP.cd AmiFTP_Cat.c C_c_V21.sd
	echo AmiFTP.cd AmiFTP_Cat.h=C_h.sd
AmiFTP.cd AmiFTP_Cat.h C_h.sd
	/bumprev/brev -n
Old rev: 2.0
	sc NODEBUG DEF=VERSION="`Type VERSION`" OBJNAME=obj/ version.c
SAS/C Amiga Compiler 6.58
Copyright (c) 1988-1995 SAS Institute Inc.
	echo AmiFTP.cd AmiFTP_Cat.h=C_h.sd
AmiFTP.cd AmiFTP_Cat.h C_h.sd
	GST `Cd`/obj/AmiFTP.gst UNLOAD
	Delete quiet  obj/AmiFTP.gst >NIL:
	SC NOOBJNAME NOGST MAKEGST=obj/AmiFTP.gst gst.c DEF SOCKIO
SAS/C Amiga Compiler 6.58
Copyright (c) 1988-1995 SAS Institute Inc.

====================
typedef unsigned char u_char[33;7m;[0m
/tcphook/tcphooks.h 9 Warning 224: item "u_char" already defined
                                   See line 11 file "include:sys/types.h"

====================
typedef unsigned short u_short[33;7m;[0m
/tcphook/tcphooks.h 13 Warning 224: item "u_short" already defined
                                    See line 12 file "include:sys/types.h"
	sc misc.c OBJNAME=obj/ DEF NOVERSION OPTIMIZE OPTTIME DEF SOCKIO
SAS/C Amiga Compiler 6.58
Copyright (c) 1988-1995 SAS Institute Inc.
misc.c 403 Warning 161: no prototype declared at definition for function "makeremotedir"

====================
[33;7m}[0m
misc.c 406 Warning 85: return value mismatch for function "makeremotedir"
                       Expecting "int", found "void"
	echo AmiFTP.cd AmiFTP_Cat.h=C_h.sd
AmiFTP.cd AmiFTP_Cat.h C_h.sd
	GST `Cd`/obj/AmiFTP.gst UNLOAD
	Delete quiet  obj/AmiFTP.gst >NIL:
	SC NOOBJNAME NOGST MAKEGST=obj/AmiFTP.gst gst.c DEF SOCKIO
SAS/C Amiga Compiler 6.58
Copyright (c) 1988-1995 SAS Institute Inc.

====================
typedef unsigned char u_char[33;7m;[0m
/tcphook/tcphooks.h 9 Warning 224: item "u_char" already defined
                                   See line 11 file "include:sys/types.h"

====================
typedef unsigned short u_short[33;7m;[0m
/tcphook/tcphooks.h 13 Warning 224: item "u_short" already defined
                                    See line 12 file "include:sys/types.h"
	sc data.c OBJNAME=obj/ DEF NOVERSION OPTIMIZE OPTTIME DEF SOCKIO
SAS/C Amiga Compiler 6.58
Copyright (c) 1988-1995 SAS Institute Inc.
	echo AmiFTP.cd AmiFTP_Cat.h=C_h.sd
AmiFTP.cd AmiFTP_Cat.h C_h.sd
	GST `Cd`/obj/AmiFTP.gst UNLOAD
	Delete quiet  obj/AmiFTP.gst >NIL:
	SC NOOBJNAME NOGST MAKEGST=obj/AmiFTP.gst gst.c DEF SOCKIO
SAS/C Amiga Compiler 6.58
Copyright (c) 1988-1995 SAS Institute Inc.

====================
typedef unsigned char u_char[33;7m;[0m
/tcphook/tcphooks.h 9 Warning 224: item "u_char" already defined
                                   See line 11 file "include:sys/types.h"

====================
typedef unsigned short u_short[33;7m;[0m
/tcphook/tcphooks.h 13 Warning 224: item "u_short" already defined
                                    See line 12 file "include:sys/types.h"
	sc dofuncs.c OBJNAME=obj/ DEF NOVERSION OPTIMIZE OPTTIME DEF SOCKIO
SAS/C Amiga Compiler 6.58
Copyright (c) 1988-1995 SAS Institute Inc.
dofuncs.c 13 Warning 93: no reference to identifier "rval"
dofuncs.c 9 Warning 304: dead assignment eliminated "password"
dofuncs.c 53 Warning 304: dead assignment eliminated "rval"
	echo AmiFTP.cd AmiFTP_Cat.h=C_h.sd
AmiFTP.cd AmiFTP_Cat.h C_h.sd
	GST `Cd`/obj/AmiFTP.gst UNLOAD
	Delete quiet  obj/AmiFTP.gst >NIL:
	SC NOOBJNAME NOGST MAKEGST=obj/AmiFTP.gst gst.c DEF SOCKIO
SAS/C Amiga Compiler 6.58
Copyright (c) 1988-1995 SAS Institute Inc.

====================
typedef unsigned char u_char[33;7m;[0m
/tcphook/tcphooks.h 9 Warning 224: item "u_char" already defined
                                   See line 11 file "include:sys/types.h"

====================
typedef unsigned short u_short[33;7m;[0m
/tcphook/tcphooks.h 13 Warning 224: item "u_short" already defined
                                    See line 12 file "include:sys/types.h"
	sc change_dir.c OBJNAME=obj/ DEF NOVERSION OPTIMIZE OPTTIME DEF SOCKIO
SAS/C Amiga Compiler 6.58
Copyright (c) 1988-1995 SAS Institute Inc.
change_dir.c 61 Warning 304: dead assignment eliminated "ftperr"
change_dir.c 85 Warning 304: dead assignment eliminated "force"
change_dir.c 96 Warning 304: dead assignment eliminated "force"
change_dir.c 131 Warning 304: dead assignment eliminated "which_up_cmd"
	echo AmiFTP.cd AmiFTP_Cat.h=C_h.sd
AmiFTP.cd AmiFTP_Cat.h C_h.sd
	GST `Cd`/obj/AmiFTP.gst UNLOAD
	Delete quiet  obj/AmiFTP.gst >NIL:
	SC NOOBJNAME NOGST MAKEGST=obj/AmiFTP.gst gst.c DEF SOCKIO
SAS/C Amiga Compiler 6.58
Copyright (c) 1988-1995 SAS Institute Inc.

====================
typedef unsigned char u_char[33;7m;[0m
/tcphook/tcphooks.h 9 Warning 224: item "u_char" already defined
                                   See line 11 file "include:sys/types.h"

====================
typedef unsigned short u_short[33;7m;[0m
/tcphook/tcphooks.h 13 Warning 224: item "u_short" already defined
                                    See line 12 file "include:sys/types.h"
	sc readdir.c OBJNAME=obj/ DEF NOVERSION OPTIMIZE OPTTIME DEF SOCKIO
SAS/C Amiga Compiler 6.58
Copyright (c) 1988-1995 SAS Institute Inc.
readdir.c 53 Warning 304: dead assignment eliminated "din"
readdir.c 107 Warning 304: dead assignment eliminated "filelist"
readdir.c 111 Warning 304: dead assignment eliminated "din"
readdir.c 186 Warning 304: dead assignment eliminated "curr"
readdir.c 405 Warning 304: dead assignment eliminated "mode"
readdir.c 622 Warning 304: dead assignment eliminated "mode"
	echo AmiFTP.cd AmiFTP_Cat.h=C_h.sd
AmiFTP.cd AmiFTP_Cat.h C_h.sd
	GST `Cd`/obj/AmiFTP.gst UNLOAD
	Delete quiet  obj/AmiFTP.gst >NIL:
	SC NOOBJNAME NOGST MAKEGST=obj/AmiFTP.gst gst.c DEF SOCKIO
SAS/C Amiga Compiler 6.58
Copyright (c) 1988-1995 SAS Institute Inc.

====================
typedef unsigned char u_char[33;7m;[0m
/tcphook/tcphooks.h 9 Warning 224: item "u_char" already defined
                                   See line 11 file "include:sys/types.h"

====================
typedef unsigned short u_short[33;7m;[0m
/tcphook/tcphooks.h 13 Warning 224: item "u_short" already defined
                                    See line 12 file "include:sys/types.h"
	sc dirlist.c OBJNAME=obj/ DEF NOVERSION OPTIMIZE OPTTIME DEF SOCKIO
SAS/C Amiga Compiler 6.58
Copyright (c) 1988-1995 SAS Institute Inc.
dirlist.c 77 Warning 304: dead assignment eliminated "oldprev"
	echo AmiFTP.cd AmiFTP_Cat.h=C_h.sd
AmiFTP.cd AmiFTP_Cat.h C_h.sd
	GST `Cd`/obj/AmiFTP.gst UNLOAD
	Delete quiet  obj/AmiFTP.gst >NIL:
	SC NOOBJNAME NOGST MAKEGST=obj/AmiFTP.gst gst.c DEF SOCKIO
SAS/C Amiga Compiler 6.58
Copyright (c) 1988-1995 SAS Institute Inc.

====================
typedef unsigned char u_char[33;7m;[0m
/tcphook/tcphooks.h 9 Warning 224: item "u_char" already defined
                                   See line 11 file "include:sys/types.h"

====================
typedef unsigned short u_short[33;7m;[0m
/tcphook/tcphooks.h 13 Warning 224: item "u_short" already defined
                                    See line 12 file "include:sys/types.h"
	sc MainWindow.c OBJNAME=obj/ DEF NOVERSION NOSTACKCHECK NOSTACKEXTEND OPTIMIZE OPTTIME
SAS/C Amiga Compiler 6.58
Copyright (c) 1988-1995 SAS Institute Inc.
MainWindow.c 316 Warning 93: no reference to identifier "node"
MainWindow.c 435 Warning 93: no reference to identifier "pubname"

====================
+ 0x5000000) +0x0003000) +8) , (ULONG)FileList?&columninfo:&dummycolumninfo[33;7m,[0m
MainWindow.c 552 Warning 169: incompatible operands of conditional operator (?:)
                              "struct ColumnInfo (* )[2]" conflicts with "struct ColumnInfo (* )[7]"
MainWindow.c 430 Warning 93: no reference to identifier "buttonlayout"
MainWindow.c 1000 Warning 304: dead assignment eliminated "menuitem"
MainWindow.c 1001 Warning 304: dead assignment eliminated "menuitem"
MainWindow.c 1002 Warning 304: dead assignment eliminated "menuitem"
	echo AmiFTP.cd AmiFTP_Cat.h=C_h.sd
AmiFTP.cd AmiFTP_Cat.h C_h.sd
	GST `Cd`/obj/AmiFTP.gst UNLOAD
	Delete quiet  obj/AmiFTP.gst >NIL:
	SC NOOBJNAME NOGST MAKEGST=obj/AmiFTP.gst gst.c DEF SOCKIO
SAS/C Amiga Compiler 6.58
Copyright (c) 1988-1995 SAS Institute Inc.

====================
typedef unsigned char u_char[33;7m;[0m
/tcphook/tcphooks.h 9 Warning 224: item "u_char" already defined
                                   See line 11 file "include:sys/types.h"

====================
typedef unsigned short u_short[33;7m;[0m
/tcphook/tcphooks.h 13 Warning 224: item "u_short" already defined
                                    See line 12 file "include:sys/types.h"
	sc AmiFTP.c OBJNAME=obj/ DEF NOVERSION OPTIMIZE OPTTIME DEF SOCKIO
SAS/C Amiga Compiler 6.58
Copyright (c) 1988-1995 SAS Institute Inc.

====================
(( struct StringInfo * ) MG_List[MG_SiteName] ->SpecialInfo)->Buffer)  : ""[33;7m)[0m
AmiFTP.c 679 Warning 169: incompatible operands of conditional operator (?:)
                          "char *" conflicts with "unsigned char *"
AmiFTP.c 1032 Warning 93: no reference to identifier "fh"
AmiFTP.c 158 Warning 304: dead assignment eliminated "res"
AmiFTP.c 341 Warning 317: possibly uninitialized variable "fib"
	echo AmiFTP.cd AmiFTP_Cat.h=C_h.sd
AmiFTP.cd AmiFTP_Cat.h C_h.sd
	GST `Cd`/obj/AmiFTP.gst UNLOAD
	Delete quiet  obj/AmiFTP.gst >NIL:
	SC NOOBJNAME NOGST MAKEGST=obj/AmiFTP.gst gst.c DEF SOCKIO
SAS/C Amiga Compiler 6.58
Copyright (c) 1988-1995 SAS Institute Inc.

====================
typedef unsigned char u_char[33;7m;[0m
/tcphook/tcphooks.h 9 Warning 224: item "u_char" already defined
                                   See line 11 file "include:sys/types.h"

====================
typedef unsigned short u_short[33;7m;[0m
/tcphook/tcphooks.h 13 Warning 224: item "u_short" already defined
                                    See line 12 file "include:sys/types.h"
	sc TransferWindow.c OBJNAME=obj/ DEF NOVERSION OPTIMIZE OPTTIME DEF SOCKIO
SAS/C Amiga Compiler 6.58
Copyright (c) 1988-1995 SAS Institute Inc.
TransferWindow.c 36 Warning 304: dead assignment eliminated "aborted"
TransferWindow.c 57 Warning 304: dead assignment eliminated "aborted"
TransferWindow.c 447 Warning 304: dead assignment eliminated "rem"
TransferWindow.c 454 Warning 317: possibly uninitialized variable "res"
TransferWindow.c 457 Warning 317: possibly uninitialized variable "res"
TransferWindow.c 458 Warning 317: possibly uninitialized variable "res"
TransferWindow.c 462 Warning 317: possibly uninitialized variable "res"
TransferWindow.c 892 Warning 304: dead assignment eliminated "rval"
TransferWindow.c 969 Warning 317: possibly uninitialized variable "rval"
	echo AmiFTP.cd AmiFTP_Cat.h=C_h.sd
AmiFTP.cd AmiFTP_Cat.h C_h.sd
	GST `Cd`/obj/AmiFTP.gst UNLOAD
	Delete quiet  obj/AmiFTP.gst >NIL:
	SC NOOBJNAME NOGST MAKEGST=obj/AmiFTP.gst gst.c DEF SOCKIO
SAS/C Amiga Compiler 6.58
Copyright (c) 1988-1995 SAS Institute Inc.

====================
typedef unsigned char u_char[33;7m;[0m
/tcphook/tcphooks.h 9 Warning 224: item "u_char" already defined
                                   See line 11 file "include:sys/types.h"

====================
typedef unsigned short u_short[33;7m;[0m
/tcphook/tcphooks.h 13 Warning 224: item "u_short" already defined
                                    See line 12 file "include:sys/types.h"
	sc SiteWindow.c OBJNAME=obj/ DEF NOVERSION NOSTACKCHECK NOSTACKEXTEND OPTIMIZE OPTTIME
SAS/C Amiga Compiler 6.58
Copyright (c) 1988-1995 SAS Institute Inc.

====================
0) +9) , (char *)(Connect ? GetAmiFTPString( ((APTR) &_SLW_Cancel) ) : "OK"[33;7m)[0m
SiteWindow.c 1050 Warning 169: incompatible operands of conditional operator (?:)
                               "char *" conflicts with "unsigned char *"
SiteWindow.c 693 Warning 316: Static function is unreachable "SortSiteNodes"
SiteWindow.c 1914 Warning 315: Static variable is unreachable "lsecs"
SiteWindow.c 1914 Warning 315: Static variable is unreachable "lmics"
SiteWindow.c 1914 Warning 315: Static variable is unreachable "lastnode"
SiteWindow.c 1804 Warning 304: dead assignment eliminated "attr"
	echo AmiFTP.cd AmiFTP_Cat.h=C_h.sd
AmiFTP.cd AmiFTP_Cat.h C_h.sd
	GST `Cd`/obj/AmiFTP.gst UNLOAD
	Delete quiet  obj/AmiFTP.gst >NIL:
	SC NOOBJNAME NOGST MAKEGST=obj/AmiFTP.gst gst.c DEF SOCKIO
SAS/C Amiga Compiler 6.58
Copyright (c) 1988-1995 SAS Institute Inc.

====================
typedef unsigned char u_char[33;7m;[0m
/tcphook/tcphooks.h 9 Warning 224: item "u_char" already defined
                                   See line 11 file "include:sys/types.h"

====================
typedef unsigned short u_short[33;7m;[0m
/tcphook/tcphooks.h 13 Warning 224: item "u_short" already defined
                                    See line 12 file "include:sys/types.h"
	sc config.c OBJNAME=obj/ DEF NOVERSION OPTIMIZE OPTTIME DEF SOCKIO
SAS/C Amiga Compiler 6.58
Copyright (c) 1988-1995 SAS Institute Inc.
	echo AmiFTP.cd AmiFTP_Cat.h=C_h.sd
AmiFTP.cd AmiFTP_Cat.h C_h.sd
	GST `Cd`/obj/AmiFTP.gst UNLOAD
	Delete quiet  obj/AmiFTP.gst >NIL:
	SC NOOBJNAME NOGST MAKEGST=obj/AmiFTP.gst gst.c DEF SOCKIO
SAS/C Amiga Compiler 6.58
Copyright (c) 1988-1995 SAS Institute Inc.

====================
typedef unsigned char u_char[33;7m;[0m
/tcphook/tcphooks.h 9 Warning 224: item "u_char" already defined
                                   See line 11 file "include:sys/types.h"

====================
typedef unsigned short u_short[33;7m;[0m
/tcphook/tcphooks.h 13 Warning 224: item "u_short" already defined
                                    See line 12 file "include:sys/types.h"
	sc PrefsWindow.c OBJNAME=obj/ DEF NOVERSION OPTIMIZE OPTTIME DEF SOCKIO
SAS/C Amiga Compiler 6.58
Copyright (c) 1988-1995 SAS Institute Inc.
PrefsWindow.c 916 Warning 315: Static variable is unreachable "buf5"
PrefsWindow.c 916 Warning 315: Static variable is unreachable "drinfo"
	echo AmiFTP.cd AmiFTP_Cat.h=C_h.sd
AmiFTP.cd AmiFTP_Cat.h C_h.sd
	GST `Cd`/obj/AmiFTP.gst UNLOAD
	Delete quiet  obj/AmiFTP.gst >NIL:
	SC NOOBJNAME NOGST MAKEGST=obj/AmiFTP.gst gst.c DEF SOCKIO
SAS/C Amiga Compiler 6.58
Copyright (c) 1988-1995 SAS Institute Inc.

====================
typedef unsigned char u_char[33;7m;[0m
/tcphook/tcphooks.h 9 Warning 224: item "u_char" already defined
                                   See line 11 file "include:sys/types.h"

====================
typedef unsigned short u_short[33;7m;[0m
/tcphook/tcphooks.h 13 Warning 224: item "u_short" already defined
                                    See line 12 file "include:sys/types.h"
	sc ConnectWindow.c OBJNAME=obj/ DEF NOVERSION OPTIMIZE OPTTIME DEF SOCKIO
SAS/C Amiga Compiler 6.58
Copyright (c) 1988-1995 SAS Institute Inc.
ConnectWindow.c 24 Warning 304: dead assignment eliminated "done"
	echo AmiFTP.cd AmiFTP_Cat.h=C_h.sd
AmiFTP.cd AmiFTP_Cat.h C_h.sd
	GST `Cd`/obj/AmiFTP.gst UNLOAD
	Delete quiet  obj/AmiFTP.gst >NIL:
	SC NOOBJNAME NOGST MAKEGST=obj/AmiFTP.gst gst.c DEF SOCKIO
SAS/C Amiga Compiler 6.58
Copyright (c) 1988-1995 SAS Institute Inc.

====================
typedef unsigned char u_char[33;7m;[0m
/tcphook/tcphooks.h 9 Warning 224: item "u_char" already defined
                                   See line 11 file "include:sys/types.h"

====================
typedef unsigned short u_short[33;7m;[0m
/tcphook/tcphooks.h 13 Warning 224: item "u_short" already defined
                                    See line 12 file "include:sys/types.h"
	sc ftp.c OBJNAME=obj/ DEF NOVERSION OPTIMIZE OPTTIME DEF SOCKIO
SAS/C Amiga Compiler 6.58
Copyright (c) 1988-1995 SAS Institute Inc.
ftp.c 1476 Warning 315: Static variable is unreachable "tbufs"
ftp.c 246 Warning 317: possibly uninitialized variable "rval"
ftp.c 392 Warning 304: dead assignment eliminated "sout"
ftp.c 395 Warning 304: dead assignment eliminated "bytes_transferred"
ftp.c 455 Warning 304: dead assignment eliminated "error"
ftp.c 534 Warning 304: dead assignment eliminated "c"
ftp.c 579 Warning 304: dead assignment eliminated "sout"
ftp.c 621 Warning 304: dead assignment eliminated "bytes_transferred"
ftp.c 622 Warning 304: dead assignment eliminated "errormsg"
ftp.c 727 Warning 304: dead assignment eliminated "errormsg"
ftp.c 739 Warning 304: dead assignment eliminated "errormsg"
ftp.c 747 Warning 304: dead assignment eliminated "error"
ftp.c 775 Warning 304: dead assignment eliminated "ret"
ftp.c 853 Warning 304: dead assignment eliminated "bare_lfs"
ftp.c 907 Warning 304: dead assignment eliminated "sin"
ftp.c 931 Warning 317: possibly uninitialized variable "fh"
ftp.c 932 Warning 317: possibly uninitialized variable "fh"
ftp.c 1368 Warning 304: dead assignment eliminated "tmp"
ftp.c 1394 Warning 304: dead assignment eliminated "sin"
ftp.c 1412 Warning 304: dead assignment eliminated "ftperr"
ftp.c 1415 Warning 304: dead assignment eliminated "ftperr"
	echo AmiFTP.cd AmiFTP_Cat.h=C_h.sd
AmiFTP.cd AmiFTP_Cat.h C_h.sd
	GST `Cd`/obj/AmiFTP.gst UNLOAD
	Delete quiet  obj/AmiFTP.gst >NIL:
	SC NOOBJNAME NOGST MAKEGST=obj/AmiFTP.gst gst.c DEF SOCKIO
SAS/C Amiga Compiler 6.58
Copyright (c) 1988-1995 SAS Institute Inc.

====================
typedef unsigned char u_char[33;7m;[0m
/tcphook/tcphooks.h 9 Warning 224: item "u_char" already defined
                                   See line 11 file "include:sys/types.h"

====================
typedef unsigned short u_short[33;7m;[0m
/tcphook/tcphooks.h 13 Warning 224: item "u_short" already defined
                                    See line 12 file "include:sys/types.h"
	sc rexx.c OBJNAME=obj/ DEF NOVERSION OPTIMIZE OPTTIME DEF SOCKIO
SAS/C Amiga Compiler 6.58
Copyright (c) 1988-1995 SAS Institute Inc.

====================
    err|=SetStemVar(rexxmsg, Version[33;7m,[0m "%s.VERSION", args->stem);
rexx.c 573 Warning 104: conversion from pointer to const/volatile to pointer to non-const/volatile
rexx.c 434 Warning 317: possibly uninitialized variable "UploadList"
rexx.c 641 Warning 317: possibly uninitialized variable "i"
	echo AmiFTP.cd AmiFTP_Cat.h=C_h.sd
AmiFTP.cd AmiFTP_Cat.h C_h.sd
	GST `Cd`/obj/AmiFTP.gst UNLOAD
	Delete quiet  obj/AmiFTP.gst >NIL:
	SC NOOBJNAME NOGST MAKEGST=obj/AmiFTP.gst gst.c DEF SOCKIO
SAS/C Amiga Compiler 6.58
Copyright (c) 1988-1995 SAS Institute Inc.

====================
typedef unsigned char u_char[33;7m;[0m
/tcphook/tcphooks.h 9 Warning 224: item "u_char" already defined
                                   See line 11 file "include:sys/types.h"

====================
typedef unsigned short u_short[33;7m;[0m
/tcphook/tcphooks.h 13 Warning 224: item "u_short" already defined
                                    See line 12 file "include:sys/types.h"
	sc cache.c OBJNAME=obj/ DEF NOVERSION OPTIMIZE OPTTIME DEF SOCKIO
SAS/C Amiga Compiler 6.58
Copyright (c) 1988-1995 SAS Institute Inc.
	echo AmiFTP.cd AmiFTP_Cat.h=C_h.sd
AmiFTP.cd AmiFTP_Cat.h C_h.sd
	GST `Cd`/obj/AmiFTP.gst UNLOAD
	Delete quiet  obj/AmiFTP.gst >NIL:
	SC NOOBJNAME NOGST MAKEGST=obj/AmiFTP.gst gst.c DEF SOCKIO
SAS/C Amiga Compiler 6.58
Copyright (c) 1988-1995 SAS Institute Inc.

====================
typedef unsigned char u_char[33;7m;[0m
/tcphook/tcphooks.h 9 Warning 224: item "u_char" already defined
                                   See line 11 file "include:sys/types.h"

====================
typedef unsigned short u_short[33;7m;[0m
/tcphook/tcphooks.h 13 Warning 224: item "u_short" already defined
                                    See line 12 file "include:sys/types.h"
	sc main.c OBJNAME=obj/ DEF NOVERSION OPTIMIZE OPTTIME DEF SOCKIO
SAS/C Amiga Compiler 6.58
Copyright (c) 1988-1995 SAS Institute Inc.
main.c 35 Warning 161: no prototype declared at definition for function "CXBRK"

====================
			sprintf(dirname, "%s@%s", (char *)(pw->pw_name ? pw->pw_name : "user"[33;7m)[0m
main.c 236 Warning 169: incompatible operands of conditional operator (?:)
                        "char *" conflicts with "unsigned char *"
	echo AmiFTP.cd AmiFTP_Cat.h=C_h.sd
AmiFTP.cd AmiFTP_Cat.h C_h.sd
	GST `Cd`/obj/AmiFTP.gst UNLOAD
	Delete quiet  obj/AmiFTP.gst >NIL:
	SC NOOBJNAME NOGST MAKEGST=obj/AmiFTP.gst gst.c DEF SOCKIO
SAS/C Amiga Compiler 6.58
Copyright (c) 1988-1995 SAS Institute Inc.

====================
typedef unsigned char u_char[33;7m;[0m
/tcphook/tcphooks.h 9 Warning 224: item "u_char" already defined
                                   See line 11 file "include:sys/types.h"

====================
typedef unsigned short u_short[33;7m;[0m
/tcphook/tcphooks.h 13 Warning 224: item "u_short" already defined
                                    See line 12 file "include:sys/types.h"
	sc locale.c OBJNAME=obj/ DEF NOVERSION OPTIMIZE OPTTIME DEF SOCKIO
SAS/C Amiga Compiler 6.58
Copyright (c) 1988-1995 SAS Institute Inc.
	echo AmiFTP.cd AmiFTP_Cat.c=C_c_V21.sd
AmiFTP.cd AmiFTP_Cat.c C_c_V21.sd
	sc AmiFTP_Cat.c OBJNAME=obj/ DEF NOVERSION OPTIMIZE OPTTIME DEF SOCKIO
SAS/C Amiga Compiler 6.58
Copyright (c) 1988-1995 SAS Institute Inc.
AmiFTP_Cat.c 218 Warning 317: possibly uninitialized variable "tagarg"
	echo AmiFTP.cd AmiFTP_Cat.h=C_h.sd
AmiFTP.cd AmiFTP_Cat.h C_h.sd
	GST `Cd`/obj/AmiFTP.gst UNLOAD
	Delete quiet  obj/AmiFTP.gst >NIL:
	SC NOOBJNAME NOGST MAKEGST=obj/AmiFTP.gst gst.c DEF SOCKIO
SAS/C Amiga Compiler 6.58
Copyright (c) 1988-1995 SAS Institute Inc.

====================
typedef unsigned char u_char[33;7m;[0m
/tcphook/tcphooks.h 9 Warning 224: item "u_char" already defined
                                   See line 11 file "include:sys/types.h"

====================
typedef unsigned short u_short[33;7m;[0m
/tcphook/tcphooks.h 13 Warning 224: item "u_short" already defined
                                    See line 12 file "include:sys/types.h"
	sc AGuide.c OBJNAME=obj/ DEF NOVERSION OPTIMIZE OPTTIME DEF SOCKIO
SAS/C Amiga Compiler 6.58
Copyright (c) 1988-1995 SAS Institute Inc.

====================
		  ReplyAmigaGuideMsg(msg[33;7m)[0m;
aguide.c 93 Warning 88: argument type incorrect
                        Expecting "struct AmigaGuideMsg *", found "struct Msg *"
	echo AmiFTP.cd AmiFTP_Cat.h=C_h.sd
AmiFTP.cd AmiFTP_Cat.h C_h.sd
	GST `Cd`/obj/AmiFTP.gst UNLOAD
	Delete quiet  obj/AmiFTP.gst >NIL:
	SC NOOBJNAME NOGST MAKEGST=obj/AmiFTP.gst gst.c DEF SOCKIO
SAS/C Amiga Compiler 6.58
Copyright (c) 1988-1995 SAS Institute Inc.

====================
typedef unsigned char u_char[33;7m;[0m
/tcphook/tcphooks.h 9 Warning 224: item "u_char" already defined
                                   See line 11 file "include:sys/types.h"

====================
typedef unsigned short u_short[33;7m;[0m
/tcphook/tcphooks.h 13 Warning 224: item "u_short" already defined
                                    See line 12 file "include:sys/types.h"
	sc ADT.c OBJNAME=obj/ DEF NOVERSION OPTIMIZE OPTTIME DEF SOCKIO
SAS/C Amiga Compiler 6.58
Copyright (c) 1988-1995 SAS Institute Inc.
ADT.c 24 Warning 304: dead assignment eliminated "din"
ADT.c 70 Warning 304: dead assignment eliminated "din"
ADT.c 127 Warning 304: dead assignment eliminated "sin"
	echo AmiFTP.cd AmiFTP_Cat.h=C_h.sd
AmiFTP.cd AmiFTP_Cat.h C_h.sd
	GST `Cd`/obj/AmiFTP.gst UNLOAD
	Delete quiet  obj/AmiFTP.gst >NIL:
	SC NOOBJNAME NOGST MAKEGST=obj/AmiFTP.gst gst.c DEF SOCKIO
SAS/C Amiga Compiler 6.58
Copyright (c) 1988-1995 SAS Institute Inc.

====================
typedef unsigned char u_char[33;7m;[0m
/tcphook/tcphooks.h 9 Warning 224: item "u_char" already defined
                                   See line 11 file "include:sys/types.h"

====================
typedef unsigned short u_short[33;7m;[0m
/tcphook/tcphooks.h 13 Warning 224: item "u_short" already defined
                                    See line 12 file "include:sys/types.h"
	sc Menu.c OBJNAME=obj/ DEF NOVERSION OPTIMIZE OPTTIME DEF SOCKIO
SAS/C Amiga Compiler 6.58
Copyright (c) 1988-1995 SAS Institute Inc.
Menu.c 622 Warning 316: Static function is unreachable "menu_Move"
	echo AmiFTP.cd AmiFTP_Cat.h=C_h.sd
AmiFTP.cd AmiFTP_Cat.h C_h.sd
	GST `Cd`/obj/AmiFTP.gst UNLOAD
	Delete quiet  obj/AmiFTP.gst >NIL:
	SC NOOBJNAME NOGST MAKEGST=obj/AmiFTP.gst gst.c DEF SOCKIO
SAS/C Amiga Compiler 6.58
Copyright (c) 1988-1995 SAS Institute Inc.

====================
typedef unsigned char u_char[33;7m;[0m
/tcphook/tcphooks.h 9 Warning 224: item "u_char" already defined
                                   See line 11 file "include:sys/types.h"

====================
typedef unsigned short u_short[33;7m;[0m
/tcphook/tcphooks.h 13 Warning 224: item "u_short" already defined
                                    See line 12 file "include:sys/types.h"
	sc SpeedBar.c OBJNAME=obj/ DEF NOVERSION OPTIMIZE OPTTIME DEF SOCKIO
SAS/C Amiga Compiler 6.58
Copyright (c) 1988-1995 SAS Institute Inc.
SpeedBar.c 108 Warning 93: no reference to identifier "i"
SpeedBar.c 128 Warning 93: no reference to identifier "i"
SpeedBar.c 19 Warning 304: dead assignment eliminated "i"
	sc LINK obj/version.o obj/misc.o obj/data.o obj/dofuncs.o   	obj/change_dir.o obj/readdir.o obj/dirlist.o obj/MainWindow.o  	obj/AmiFTP.o obj/TransferWindow.o obj/SiteWindow.o obj/config.o  	obj/PrefsWindow.o obj/ConnectWindow.o obj/ftp.o obj/rexx.o  	obj/cache.o obj/main.o obj/locale.o obj/AmiFTP_Cat.o  	obj/AGuide.o obj/ADT.o obj/Menu.o obj/SpeedBar.o /wb2cli/wb2cli.o /sprintf/sprintf.o TO AmiFTP_d BATCH lib:reaction.lib  	SDK:lib/rtasl.lib /tcphook/tcp.lib
SAS/C Amiga Compiler 6.58
Copyright (c) 1988-1995 SAS Institute Inc.
Slink - Version 6.58
Copyright (c) 1988-1995 SAS Institute, Inc.  All Rights Reserved.


SLINK Complete - Maximum code size = 162196 ($00027994) bytes

Final output file size = 239208 ($0003a668) bytes
	slink AmiFTP_d TO AmiFTP STRIPDEBUG NODEBUG
Slink - Version 6.58
Copyright (c) 1988-1995 SAS Institute, Inc.  All Rights Reserved.


SLINK Complete - Maximum code size = 143404 ($0002302c) bytes

Final output file size = 147532 ($0002404c) bytes



The file transfer window must also support files larger than 4 GB.

Activity
cpm1
cpm1 commented on Nov 5, 2024
cpm1
on Nov 5, 2024
Actually, it runs already over at 2GiB (see image below where a 2.2GiB file was transferred), which means the size must be held internally in a signed long (or int32 in OS4 terms). It should get changed to an uint64.

You can't delete files deeper then 1 folder. If there is another folder in the main folder it fails.


Add "delete requester" for server list entries #5
Automatically connect to a server at program start #6
The splash text displayed in the main window on startup is not localized.

The .cd file contains CRLF (x0D0A) line endings. This makes Catcomp fail. Please distribute with only LF (x0A) line endings ("UNIX style").

The Str_AboutInfoText is limited in the .cd file to 200 chars. Could it be increased to e.g. 220 or even 255? I need around 215 for the Danish translation. Note: Catcomp only gives a warning if I exceed the limit, and it looks like the catalog is compiled okay, but it would be better to avoid the warning.

# Changelog

#fmenzel 12.01.2020
rewritten old SAS/C helper functions to make the code compileable with gcc.
replaced AmiTCP code by AmigaOS4 Roadshow code
replaced the old Reqtools requesters with native AmigaOS4
ClassAct Gui replaced by AmigaOS4 Reaction
outdated DOS code has been replaced by newer AmigaOS4 versions and is therefore ready for larger files >4GB
#

#fmenzel 18.01.2020
new Amiga OS4 about window 
added credits infos in the main start window and replaced the planar image with a 32bit png image.
File and full directory download now works correctly 
#
#fmenzel 19.01.2020
Window size and position set to better values at first start
Fixed crash when adding a new entry in the hotlist menu
Window position reset if only hotlist has changed fixed
Prefs header struct has now amiga alignment
Added support for recursive upload of directories
#
#fmenzel 21.01.2020 bumprev
remotepath should now be correct if uploading a dirtree
#
#fmenzel 26.01.2020 bumprev
all remaining getfile and getfont gadgets now replaced by new reaction gadgets
bottom Buttons removed
topbar reworked with new buttons with AISS images
updates now the remote content if user has changed it
Log window can now activated/deactivated in the settings
The content of Listview now uses DRI pens and not directly the indexes
#
#fmenzel 02.02.2020
Fixed aminet mode 
Transferwindow in aminet mode fixed
Localized thousands separator in listview added
Fixed prefs window (font selection and public screen string)
Default prefsfile location is now PROGDIR:
#
#fmenzel 15.02.2020
password string gadget now uses the standard reaction password hook
and maximal string size set to 99 chars
#
#fmenzel 17.02.2020 bumprev V1.951
rewrite active FTP mode to passive mode
more savety checks of NULL pointer
The default config values have been changed so that the buttons are displayed by default 
and wbrun is used instead of Multiview to display a file.
zero byte files with a name length of 255 characters are no longer displayed in listbrowser
#
#fmenzel 18.02.2020
maxchars increased to 99 for password requesters
#
#fmenzel 23.08.2022 bumbrev 1.952
Code cleanup - because of "lauto" some libraries don't need to be opened.
Replacement of deprecated functions and type conversion warnings
#javierdlr 30.08.2022
Speedbar can be changed to TEXT/IMAGES/BOTH
#
#javierdlr 18.09.2022 bumprev 1.953
"Cleaned" some of the GUI's ReAction code.
Added missing speedbar buttons localized strings.
Changed to use menuclass.
Fixed disconnect button image when changing speedbar type (IMAGE|TEXT|BOTH).
SelectFont() not needed (commented).
Added 'UpdatedSpeedBar' to "fix" refresh speedbar when changing from prefs
or from start (just "hide" it, not removed/freed).
Localized rename requester.
Fixed makefile to use "modified" FlexCat templates (C_c_amiftp.sd & C_h_amiftp.sd).
Reworked some requesters and localization strings.
UploadFile() was using fullpath+filename, thus creating (unwanted) dirs.
Added notification support after upload/download.