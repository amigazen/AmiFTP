/* RCS Id:  $Id: main.c 1.802 1996/11/30 13:15:06 lilja Exp lilja $
   Locked version: $Revision: 1.802 $
*/

#include "AmiFTP.h"
#include "gui.h"

extern struct TextAttr AmiFTPAttr,ListViewAttr;
extern Object *ARexx_Object;

BOOL InitRexx(void);
void PrintSiteList(void);
void GetToolTypes(struct WBStartup *msg);
void SetupLocaleStrings(void);
void ConvertFontName(char *dest, int *size, char *source);

extern struct Screen *myScn;

long __stack = 20480;
extern struct WBStartup *_WBenchMsg;
extern STRPTR _ProgramName;

char *ConfigName;
char *AMIFTPPREFS="AmiFTP.prefs";
char *PROGDIRPREFS="PROGDIR:AmiFTP.prefs";
char *ENVPREFS="ENVARC:AmiFTP.prefs";

BOOL DEBUG=FALSE;
BOOL LaunchFromShell=FALSE;
BOOL TCPStack=FALSE;

struct MsgPort *AppPort;

struct CLIArguments *cliargs=NULL;
static struct CLIArguments wb_cliargs;
static char wb_site[256];
extern STRPTR context[];
int CXBRK(void);
void chkabort(void){return;}

int CXBRK(void){return 0;}

char *ErrorOpenLib="Couldn't open version %ld of %s.";
char *ErrorNoPort="Couldn't open messageport.";

void PrintError(const STRPTR errmsg, ...)
{
    ULONG *args=((ULONG *)&errmsg)+1;
    struct EasyStruct req= {
	sizeof(struct EasyStruct), 0, NULL, NULL, NULL};

    if (_WBenchMsg && IntuitionBase) {
	req.es_Title="AmiFTP Error";
	req.es_TextFormat=errmsg;
	req.es_GadgetFormat="Ok";
	if (DEBUG)
	    DebugLog("requester: PrintError EasyRequestArgs opening\n");
	EasyRequestArgs(NULL, &req, NULL, args);
	if (DEBUG)
	    DebugLog("requester: PrintError EasyRequestArgs returned\n");
    }
    else {
	VPrintf(errmsg, args);
	Printf("\n");
    }
}

/* uid_t/gid_t when not in pwd.h (netinclude). */
#ifndef _UID_T_DEFINED
typedef unsigned long uid_t;
#define _UID_T_DEFINED
#endif
#ifndef _GID_T_DEFINED
typedef unsigned long gid_t;
#define _GID_T_DEFINED
#endif

/* AS225 struct kept for type cast when using tcp_getpwnam (usergroup returns struct passwd). */
struct as225passwd {
	char	*pw_name;
	char	*pw_dir;
	char	*pw_passwd;
	char	*pw_gecos;
	uid_t	pw_uid;
	gid_t	pw_gid;
	char	*pw_shell;		/* unused */
	char	*pw_comment;
};

/* AS225 support commented out; only bsdsocket.library is used. UseAS225 is never set. */
BOOL UseAS225=FALSE;
static struct Process *ME;

int main(int argc, char **argv)
{
    struct servent *servent;
    APTR oldwptr;

    if (!ButtonBase)
      return 10;

    if (!PenMapBase)
      return 10;

    if (!DOSBase)
      return 10;

    ME=(struct Process *)FindTask(NULL);
    oldwptr=ME->pr_WindowPtr;

    /* Before any CleanUp() path: RemHead/EmptyList on BSS-zeroed lists corrupt. */
    NewList(&SiteList);
    NewList(&TempList);
    NewList(&DropUploadList);
    InitCache();

    MyOpenLibs();

    ag.ag_NAG.nag_BaseName="AmiFTP";
    ag.ag_NAG.nag_Name="AmiFTP.guide";
    ag.ag_NAG.nag_ClientPort="AMIFTP_HELP";
    ag.ag_NAG.nag_Context=context;

    MainPrefs.mp_ViewCommand=strdup("MultiView %F");
    MainPrefs.mp_CacheSize=5;
    MainPrefs.mp_BufferSize=8192;
    MainPrefs.mp_DeleteFiles=TRUE;
    /* Buttons and toolbar visible by default */
    MainPrefs.mp_ShowButtons=TRUE;
    MainPrefs.mp_ShowToolBar=TRUE;
    /* No prefs yet: use default public screen; mp_PubScreen stays NULL */
    MainPrefs.mp_OpenOnDefaultScreen=TRUE;
    MainPrefs.mp_UseDefaultFonts=TRUE;

    LaunchFromShell = (argc != 0) ? TRUE : FALSE;

    if (!argc) {
	WB2CLI(_WBenchMsg, __stack, DOSBase);
	GetToolTypes(_WBenchMsg);
    }
    else {
	argsptr=ReadArgs(TEMPLATE, opts, NULL);
	if (argsptr==NULL) {
	    PrintFault(IoErr(), NULL);
	    CleanUp();
	    exit(1);
	}
	cliargs=(void *)&opts[0];

	if (cliargs->pubscreen)
	  strncpy(CurrentState.ScreenName, (char *)cliargs->pubscreen, 256);
	if (cliargs->iconified)
	  CurrentState.Iconified=1;
	if (cliargs->portname)
	  strncpy(CurrentState.RexxPort, cliargs->portname, 50);
	if (cliargs->settings)
	  ConfigName=strdup((char *)cliargs->settings);

	if (cliargs->debug)
	  DEBUG=TRUE;
	/* AS225 option removed from CLI; if (cliargs->as225) UseAS225=TRUE; */
    }
    if (!strlen(CurrentState.RexxPort)) {
	strcpy(CurrentState.RexxPort, "AMIFTP");
    }

    if (!InitRexx()) {
	CleanUp();
	exit(10);
    }

    /* This has to be here, can't put this in MyOpenLibs() */
    /* AS225/MLINK fallback removed; only bsdsocket.library is used. */
    ME->pr_WindowPtr=-1;
    TCPStack=OpenTCP(UseAS225);
    if (DEBUG) DebugLog("OpenTCP: %s%s%s\n", TCPStack ? "ok" : "failed", TCPStack ? "" : " ", TCPStack ? "" : OpenTCPFailureReason());
    /* Optional SFTP via amissh.library; site Protocol chooser enables when present. */
    if (TCPStack && OpenAmiSsh()) {
	if (DEBUG) DebugLog("OpenAmiSsh: amissh.library ok\n");
    }
    else if (DEBUG) {
	DebugLog("OpenAmiSsh: amissh.library not available (FTP only)\n");
    }
/*    if (!(TCPStack=OpenTCP(UseAS225))) {
	ME->pr_WindowPtr=oldwptr;
	PrintError("Can't open any TCP/IP-stack\n");
	CleanUp();
	exit(10);
    }*/
    ME->pr_WindowPtr=oldwptr;

    /* FTP inits */
    data = -1;
    verbose = 0;
    code = -1;
    cpend = 0;
    curtype = 0;
    crflag = 1;
    sendport = -1;

    /*
     * Determine port numbers to use
     */
    if (TCPStack) {
	servent = tcp_getservbyname("ftp", "tcp");
	if (servent != NULL) {
	    ftp_port = servent->s_port;
	} else {
	    ftp_port = htons(FTP_PORT);
	}
    }

    /* Set current_month + current_year so date-sorting works */
    {
	time_t	t;
	struct tm *tm;
	
	t = time((time_t *)NULL);
	tm = localtime(&t);
	current_year = tm->tm_year;
	current_month = tm->tm_mon;
    }

    /* Copy the fontnames if the user specified any */

    if (CurrentState.PropFontSize) {
	AmiFTPAttr.ta_Name=CurrentState.PropFontName;
	AmiFTPAttr.ta_YSize=CurrentState.PropFontSize;
    }
    if (CurrentState.FixedFontSize) {
	ListViewAttr.ta_Name=CurrentState.FixedFontName;
	ListViewAttr.ta_YSize=CurrentState.FixedFontSize;
    }

    if (SetSignal(0L, SIGBREAKF_CTRL_C)&SIGBREAKF_CTRL_C) {
	CleanUp();
	exit(1);
    }
    InitCache();
    {
	struct passwd *pw;
	char dirname[MAXPATHLEN+1];
	char dname[MAXHOSTNAMELEN];
	char *cp;
	char *uname;
	BPTR lock;

	defaultanonymouspw=NULL;
	memset(dirname, 0, sizeof(dirname));
	if (TCPStack) {
	    /* Only bsdsocket.library path (SocketBase + usergroup); AS225 branch removed. */
	    if (cp=tcp_getlogin()) {
		if (pw=(struct passwd *)tcp_getpwnam(cp)) {
		    if (!tcp_gethostname(dname, sizeof(dname))) {
			uname = "user";
			if (pw->pw_name)
			    uname = (char *)pw->pw_name;
			sprintf(dirname, "%s@%s", uname, dname);
			defaultanonymouspw=strdup(dirname);
		    }
		    memset(dirname, 0, sizeof(dirname));
		    if (pw->pw_dir)
			strmfp(dirname, pw->pw_dir, AMIFTPPREFS);
		    tcp_endpwent();
		}
	    }
	}
	/*
	  Search order for configfile:
	  SETTINGS-tooltype/cli argument
	  CurrentDir
	  PROGDIR:
	  ENVARC:
	  ~user/AmiFTP.prefs (dirname)
	  and perhaps AmiTCP:db/AmiFTP.prefs
	  */
	if (ConfigName) { /* If ConfigName is set the user told us via tooltypes */
	    if (lock=Lock(ConfigName, ACCESS_READ)) {
		UnLock(lock);
		ReadConfigFile(ConfigName);
	    }
	}
	else {
	    if (lock=Lock(AMIFTPPREFS, ACCESS_READ)) {
		UnLock(lock);
		ConfigName=strdup(AMIFTPPREFS);
		ReadConfigFile(ConfigName);
	    }
	    else if (lock=Lock(PROGDIRPREFS, ACCESS_READ)) {
		UnLock(lock);
		ConfigName=strdup(PROGDIRPREFS);
		ReadConfigFile(ConfigName);
	    }
	    else if (lock=Lock(ENVPREFS, ACCESS_READ)) {
		UnLock(lock);
		ConfigName=strdup(ENVPREFS);
		ReadConfigFile(ConfigName);
	    }
	    else if (dirname[0]) {
		ConfigName=strdup(dirname);
		if (lock=Lock(dirname, ACCESS_READ)) {
		    UnLock(lock);
		    ReadConfigFile(ConfigName);
		}
	    }
	    else ConfigName=strdup(PROGDIRPREFS);
	}
    }

    if (!MainPrefs.mp_AnonymousPW) /* Check for lilja@tomcat.rydnet.lysator.liu.se */
      MainPrefs.mp_AnonymousPW=defaultanonymouspw;
    else if (!strcmp(MainPrefs.mp_AnonymousPW, "lilja@tomcat.rydnet.lysator.liu.se")) {
	free(MainPrefs.mp_AnonymousPW);
	MainPrefs.mp_AnonymousPW=defaultanonymouspw;
	ConfigChanged=TRUE;
    }

    if (!MainPrefs.mp_LocalDir)
      MainPrefs.mp_LocalDir=strdup("RAM:");
    else if (!stricmp(MainPrefs.mp_LocalDir, "RAM:") &&
	     strcmp(MainPrefs.mp_LocalDir, "RAM:")) {
	/* Prefer canonical device name spelling. */
	free(MainPrefs.mp_LocalDir);
	MainPrefs.mp_LocalDir=strdup("RAM:");
	ConfigChanged=TRUE;
    }

    if (cliargs->pubscreen) {
	char *a=strdup(cliargs->pubscreen);
	MainPrefs.mp_PubScreen=a;
    }

    ag.ag_NAG.nag_PubScreen=MainPrefs.mp_PubScreen;

    ConfigChanged=FALSE;
    if (DEBUG)
      PrintSiteList();

    if (!CurrentState.ScreenName[0])
      ag.ag_NAG.nag_PubScreen=NULL;

    ftpWindow();

    CloseLogWindow();

    if (ConfigChanged)
      WriteConfigFile(ConfigName);

    {
	struct Node *node;
	while (node=RemHead(&TempList)) {
	    if (MainPrefs.mp_DeleteFiles)
	      DeleteFile(node->ln_Name);
	    free(node->ln_Name);
	    free(node);
	}
    }

    CleanUp();
}

void MyOpenLibs()
{
    char *lib;

    lib="intuition.library";
    IntuitionBase=(struct IntuitionBase *)OpenLibrary(lib, 36);
    if(!IntuitionBase) {
	PrintError(ErrorOpenLib,36, lib);
	CleanUp();
	exit(10);
    }
    OpenReqClass();

    LocaleBase=OpenLibrary("locale.library", 38L);

    lib="graphics.library";
    GfxBase=(struct GfxBase *)OpenLibrary(lib, 36);
    if (!GfxBase) {
	PrintError(ErrorOpenLib, 36, lib);
	CleanUp();	
	exit(10);
    }

    lib="utility.library";
    UtilityBase=OpenLibrary(lib, 36);
    if (!UtilityBase) {
	PrintError(ErrorOpenLib, 36, lib);
	CleanUp();
	exit(10);
    }

    lib="diskfont.library";
    DiskfontBase=OpenLibrary(lib, 36);
    if (!DiskfontBase) {
	PrintError(ErrorOpenLib, 36, lib);
	CleanUp();
	exit(10);
    }

    lib="icon.library";
    IconBase = (struct IconBase *)OpenLibrary(lib, 36);
    if (!IconBase) {
	PrintError(ErrorOpenLib, 36, lib);
	CleanUp();
	exit(10);
    }

    lib="workbench.library";
    /* Prefer version 45+ for OpenWorkbenchObjectA (launch tools/projects from View command). */
    WorkbenchBase = OpenLibrary(lib, 45);
    if (WorkbenchBase) {
	HaveOpenWorkbenchObjectA = TRUE;
    } else {
	WorkbenchBase = OpenLibrary(lib, 36);
	HaveOpenWorkbenchObjectA = FALSE;
    }
    if (!WorkbenchBase) {
	PrintError(ErrorOpenLib, 36, lib);
	CleanUp();
	exit(10);
    }

	/* Replaced by static linking with rtasl.lib
    lib="reqtools.library";
    ReqToolsBase=(struct ReqToolsBase *)OpenLibrary(lib, 38);
    if (!ReqToolsBase) {
	PrintError(ErrorOpenLib, 38, lib);
	CleanUp();
	exit(10);
    }
	*/

    lib="asl.library";
    AslBase = OpenLibrary(lib, 36);
    if (!AslBase) {
	PrintError(ErrorOpenLib, 36, lib);
	CleanUp();
	exit(10);
    }

    lib="iffparse.library";
    IFFParseBase = OpenLibrary(lib, 36);
    if (!IFFParseBase) {
	PrintError(ErrorOpenLib, 36, lib);
	CleanUp();
	exit(10);
    }

    lib="rexxsyslib.library";
    RexxSysBase = (struct RexxLib *)OpenLibrary(lib, 0L);
    if (!RexxSysBase) {
	PrintError(ErrorOpenLib, 0, lib);
	CleanUp();
	exit(10);
    }

    AmigaGuideBase = (struct Library *)OpenLibrary("amigaguide.library", 36);

    AppPort = (struct MsgPort *)CreateMsgPort();
    if (!AppPort) {
	PrintError(ErrorNoPort);
	CleanUp();
	exit(10);
    }

    TimerPort = (struct MsgPort *)CreateMsgPort();
    if (!TimerPort) {
	PrintError(ErrorNoPort);
	CleanUp();
	exit(10);
    }
    if (!(TimeRequest=(struct timerequest *)CreateIORequest(TimerPort,
							    sizeof(struct timerequest)))) {
	PrintError("Couldn't allocate timerreq");
	CleanUp();
	exit(10);
    }

    if (OpenDevice("timer.device", UNIT_VBLANK, TimeRequest, 0)) {
	PrintError("Couldn't open timer.device");
	CleanUp();
	exit(10);
    }

    TimerBase=&TimeRequest->tr_node.io_Device->dd_Library;

    OpenAmiFTPCatalog(NULL, NULL);

    SetupLocaleStrings();
}

void CleanUp()
{
    struct Message *msg;

    /* Be defensive: free dir lists before the window goes away (some paths
     * skip quit_ftp(), and sort_filelist can leave a list outside the cache). */
    ReleaseAllFileLists();

    CloseTransferWindow();
    CloseConnectWindow();
    CloseSiteListWindow();
    CloseMainPrefsWindow();

    /* Be defensive: make sure main window is disposed before tearing down
     * ports/libraries (some exit paths call CleanUp() directly). */
    CloseMainWindow();

    free_dirlist(&DropUploadList);

    FreeSiteList(&SiteList);

    CloseAmiSsh();
    CloseTCP();

    if (defaultanonymouspw && defaultanonymouspw != MainPrefs.mp_AnonymousPW) {
	free(defaultanonymouspw);
	defaultanonymouspw = NULL;
    }

#define FREE(x) if (x) free(x)
    FREE(MainPrefs.mp_LocalDir);
    FREE(MainPrefs.mp_AnonymousPW);
    FREE(MainPrefs.mp_LoginName);
    FREE(MainPrefs.mp_DefaultSite);
    FREE(MainPrefs.mp_ProxyServer);
    FREE(MainPrefs.mp_ViewCommand);
    FREE(MainPrefs.mp_HideADTPattern);
    FREE(MainPrefs.mp_FontName);
    FREE(MainPrefs.mp_ListFontName);
    FREE(MainPrefs.mp_PubScreen);
    FREE(ConfigName);

#undef FREE

    if (TimeRequest) {
	if (TimeRequest->tr_node.io_Device)
	  CloseDevice(TimeRequest);

	DeleteIORequest(TimeRequest);
	TimeRequest=NULL;
    }
    if (TimerPort) {
	DeleteMsgPort(TimerPort);
	TimerPort=NULL;
    }

    if (AmigaGuideBase) {
	if (ag.ag_AmigaGuide)
	  CloseAmigaGuide(ag.ag_AmigaGuide);
	CloseLibrary(AmigaGuideBase);
    }

    CloseAmiFTPCatalog();

    if (LocaleBase)
      CloseLibrary(LocaleBase);

    if (ARexx_Object)
      DisposeObject(ARexx_Object);

    if (AppPort) {
	while ((msg = GetMsg(AppPort)) != NULL) {
	    ReplyMsg(msg);
	}
	DeleteMsgPort(AppPort);
	AppPort = NULL;
    }

    if (RexxSysBase)
      CloseLibrary((struct Library *)RexxSysBase);

    if (argsptr) {
      FreeArgs(argsptr);
    }

    if (WorkbenchBase)
      CloseLibrary((struct Library *)WorkbenchBase);

    CloseReqClass();

    if (IntuitionBase)
      CloseLibrary((struct Library *)IntuitionBase);

    if (GfxBase)
      CloseLibrary((struct Library *)GfxBase);

    if (UtilityBase)
      CloseLibrary((struct Library *)UtilityBase);

    if (DiskfontBase)
      CloseLibrary((struct Library *)DiskfontBase);

    /* ReqToolsBase commented out
    if (ReqToolsBase)
      CloseLibrary((struct Library *)ReqToolsBase);
    */

    if (AslBase)
      CloseLibrary((struct Library *)AslBase);

    if (IFFParseBase)
      CloseLibrary((struct Library *)IFFParseBase);

    if (IconBase)
      CloseLibrary((struct Library *)IconBase);
}

void PrintSiteList()
{
    struct SiteNode *sn;
    struct Node *lbn;

    for(lbn=ListHead(&SiteList);ListEnd(lbn);lbn=ListNext(lbn)) {
	GetListBrowserNodeAttrs(lbn,
				LBNA_UserData, &sn,
				TAG_DONE);
	if (sn) {
	    DebugLog("Site: %s\n", sn->sn_Node.ln_Name ? sn->sn_Node.ln_Name : "");
	    DebugLog("  RemoteDir: %s\n", sn->sn_RemoteDir ? sn->sn_RemoteDir : "");
	    DebugLog("  LocalDir: %s\n", sn->sn_LocalDir ? sn->sn_LocalDir : "");
	    DebugLog("  Loginname: %s\n",
		     sn->sn_LoginName ? sn->sn_LoginName : "");
	    DebugLog("  DirString: %s\n",
		     sn->sn_DirString ? sn->sn_DirString : "");
	}
    }
}

void GetToolTypes(struct WBStartup *msg)
{
    char *key;

    if(msg->sm_NumArgs!=0) {
	BPTR olddir;
	struct DiskObject *infoobj;
	olddir=CurrentDir(msg->sm_ArgList->wa_Lock);
	if(infoobj=GetDiskObject(msg->sm_ArgList->wa_Name)) {
	    if(key=FindToolType(infoobj->do_ToolTypes, "PUBSCREEN")) {
		strncpy(CurrentState.ScreenName, key, 255);
	    }
	    if (key=FindToolType(infoobj->do_ToolTypes, "ICONIFIED")) {
		CurrentState.Iconified=1;
	    }
	    if (key=FindToolType(infoobj->do_ToolTypes, "PORTNAME")) {
		strncpy(CurrentState.RexxPort, key, 50);
	    }
	    if (key=FindToolType(infoobj->do_ToolTypes, "SETTINGS")) {
		ConfigName=strdup(key);
	    }
	    /* Same URL forms as CLI SITE / site bar (parse_url in ftpWindow). */
	    if (key=FindToolType(infoobj->do_ToolTypes, "SITE")) {
		strncpy(wb_site, key, sizeof(wb_site) - 1);
		wb_site[sizeof(wb_site) - 1] = '\0';
		memset(&wb_cliargs, 0, sizeof(wb_cliargs));
		wb_cliargs.site = wb_site;
		cliargs = &wb_cliargs;
	    }
	    /* AS225 tooltype removed; if (key=FindToolType(..., "AS225")) UseAS225=TRUE; */
	    FreeDiskObject(infoobj);
	}
	CurrentDir(olddir);
    }
}

void ConvertFontName(char *dest, int *size, char *source)
{
    char *ptr;
    if ((ptr=strstr(source, "/"))) {
	*ptr=0;
	ptr++;
	if (*ptr) {
	    if (isdigit(*ptr)) {
		*size=atol(ptr);
		strcpy(dest, source);
	    }
	}
    }
}

/* EOF */
