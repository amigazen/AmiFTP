/* RCS Id: $Id: ConnectWindow.c 1.795 1996/09/28 13:32:58 lilja Exp $
   Locked version: $Revision: 1.795 $
*/

#include "AmiFTP.h"
#include "gui.h"

struct Window *ConnectWindow;
Object *ConnectLayout;
Object *ConnectWin_Object;

struct Window *OpenConnectWindow(void);
void CloseConnectWindow(void);

enum {
    CG_Host=0, CG_Status, CG_Abort,
    NumGadgets_CG};

struct Gadget *CG_List[NumGadgets_CG];

int ConnectSite(struct SiteNode *sn, const BOOL noscan)
{
    BOOL Continue=TRUE;
    ULONG wmask,signal,done=FALSE;
    struct List *head;
    int retcode, result;
    extern BOOL SilentMode;
    extern ULONG MOTDDate;

    if (MainWindow)
      if (!OpenConnectWindow())
	return CONN_GUI;

    if (DEBUG) {
	DebugLog("ConnectSite: name='%s' host='%s' port=%ld user='%s' anon=%ld proxy=%ld remdir='%s' noscan=%ld\n",
	       sn && sn->sn_Node.ln_Name ? sn->sn_Node.ln_Name : "",
	       sn && sn->sn_SiteAddress ? sn->sn_SiteAddress : "",
	       sn ? (long)sn->sn_Port : 0L,
	       sn && sn->sn_LoginName ? sn->sn_LoginName : "",
	       sn ? (long)sn->sn_Anonymous : 0L,
	       sn ? (long)sn->sn_Proxy : 0L,
	       sn && sn->sn_RemoteDir ? sn->sn_RemoteDir : "",
	       (long)noscan);
    }

    LockWindow(MainWin_Object);
    if (ConnectWindow) {
	if (SetGadgetAttrs(CG_List[CG_Status], ConnectWindow, NULL,
			   GA_Text,GetAmiFTPString(CW_Connecting),
			   TAG_END))
	  RefreshGList(CG_List[CG_Status],ConnectWindow,NULL,1);
	if (SetGadgetAttrs(CG_List[CG_Host],ConnectWindow, NULL,
			   GA_Text,sn->sn_Node.ln_Name?sn->sn_Node.ln_Name:sn->sn_SiteAddress,
			   TAG_END))
	  RefreshGList(CG_List[CG_Host],ConnectWindow,NULL,1);
    }

    if ((result=doconnect(sn))==CONN_OK) {
	if (DEBUG)
	    DebugLog("ConnectSite: doconnect OK\n");
	strncpy(CurrentState.CurrentSite, sn->sn_SiteAddress, 50);
	CurrentState.CurrentSite[sizeof(CurrentState.CurrentSite) - 1] = '\0';
	UpdateSiteName(CurrentState.CurrentSite);
	remote_os_type=sn->sn_VMSDIR;

	/* Remember session for Add to sitelist and ARexx getattr. */
	if (sn->sn_Anonymous || sn->sn_LoginName == NULL ||
	    sn->sn_LoginName[0] == '\0') {
	    CurrentState.LoginName[0] = '\0';
	    CurrentState.Password[0] = '\0';
	}
	else {
	    strncpy(CurrentState.LoginName, sn->sn_LoginName,
		    sizeof(CurrentState.LoginName) - 1);
	    CurrentState.LoginName[sizeof(CurrentState.LoginName) - 1] = '\0';
	    if (sn->sn_Password && sn->sn_Password[0]) {
		strncpy(CurrentState.Password, sn->sn_Password,
			sizeof(CurrentState.Password) - 1);
		CurrentState.Password[sizeof(CurrentState.Password) - 1] = '\0';
	    }
	    else
		CurrentState.Password[0] = '\0';
	}
	if (sn->sn_Protocol == PROTO_SFTP)
	    CurrentState.Proxy = 0;
	else
	    CurrentState.Proxy = sn->sn_Proxy;
	if (sn->sn_Port)
	    CurrentState.Port = sn->sn_Port;

	if (sn->sn_RemoteDir) {
	    PrintConnectStatus(GetAmiFTPString(CW_ChangingDirectory));
	    if (DEBUG)
		DebugLog("ConnectSite: CWD '%s'\n", sn->sn_RemoteDir);
	    change_remote_dir(sn->sn_RemoteDir, 0);
	    if (DEBUG)
		DebugLog("ConnectSite: change_remote_dir done\n");
	}

	ClearCache(TRUE);
	InitCache();
	if (!noscan) {
	    if (ConnectWindow)
	      if (SetGadgetAttrs(CG_List[CG_Status], ConnectWindow, NULL,
				 GA_Text, GetAmiFTPString(CW_ReadingDir),
				 TAG_END))
		RefreshGList(CG_List[CG_Status], ConnectWindow, NULL, 1);
	    if (DEBUG)
		DebugLog("ConnectSite: read_remote_dir / ReadRecentList\n");
	    /* Aminet ADT mode is FTP-only. */
	    if (head=(sn->sn_ADT && sn->sn_Protocol!=PROTO_SFTP)
		     ?ReadRecentList():read_remote_dir()) {
		if (DEBUG)
	DebugLog("ConnectSite: loaded dirlist (ADT=%ld)\n", (long)sn->sn_ADT);
		if (MainWindow)
		  SetGadgetAttrs(MG_List[MG_ListView], MainWindow, NULL,
				 LISTBROWSER_Labels, ~0, TAG_DONE);
		else
		  SetAttrs(MG_List[MG_ListView], LISTBROWSER_Labels, ~0, TAG_DONE);
		{
		    int adtmode = (sn->sn_Protocol == PROTO_SFTP) ? 0 : sn->sn_ADT;
		    if (CurrentState.ADTMode!=adtmode) {
			CurrentState.ADTMode=adtmode;
			ChangeAmiFTPMode();
		    }
		}
		AddCacheEntry(head, CurrentState.CurrentRemoteDir);
		FileList=head;
		if (MainWindow)
		  if (SetGadgetAttrs(MG_List[MG_ListView], MainWindow, NULL,
				     LISTBROWSER_Labels, FileList,
				     LISTBROWSER_AutoFit, TRUE,
				     LISTBROWSER_ColumnInfo, &columninfo,
				     LISTBROWSER_MakeVisible, 0,
				     LISTBROWSER_Selected, -1,
				     TAG_DONE))
		    RefreshGList(MG_List[MG_ListView], MainWindow, NULL, 1);
		else
		  SetAttrs(MG_List[MG_ListView],
			   LISTBROWSER_Labels, FileList,
			   LISTBROWSER_AutoFit, TRUE,
			   LISTBROWSER_ColumnInfo, &columninfo,
			   LISTBROWSER_MakeVisible, 0,
			   LISTBROWSER_Selected, -1,
			   TAG_DONE);
		Continue=FALSE;
    }
	    else Continue=TRUE;
    }
	else Continue=FALSE;
	if (sn->sn_LocalDir)
	  UpdateLocalDir(sn->sn_LocalDir);
	else if (MainPrefs.mp_LocalDir)
	  UpdateLocalDir(MainPrefs.mp_LocalDir);
	UpdateMainButtons(MB_NONESELECTED);
    }
    else if (DEBUG) {
	DebugLog("ConnectSite: doconnect failed (%ld)\n", (long)result);
    }

    if (result==CONN_ABORTED) {
	CloseConnectWindow();
	if (MainWindow && MainWindow->UserPort) {
	    struct IntuiMessage *im;
	    while ((im = (struct IntuiMessage *)GetMsg(MainWindow->UserPort)))
		ReplyMsg((struct Message *)im);
	}
	UnlockWindow(MainWin_Object);
	UpdateMainButtons(MB_DISCONNECTED);
	return CONN_ERROR;
    }

    if (Continue) {
	char *text=NULL;

	if (timedout)
	  text=GetAmiFTPString(Str_ConnectionTimedOut);
	if (text && ConnectWindow)
	  if (SetGadgetAttrs(CG_List[CG_Status], ConnectWindow, NULL,
			     GA_Text, text,
			     TAG_DONE))
	    RefreshGList(CG_List[CG_Status], ConnectWindow, NULL, 1);
	retcode=CONN_ERROR;
    }
    else retcode=CONN_OK;

    if (ConnectWindow) {
	if  (SetGadgetAttrs(CG_List[CG_Abort], ConnectWindow, NULL,
			    GA_Disabled, TRUE,
			    TAG_DONE))
	  RefreshGList(CG_List[CG_Abort], ConnectWindow, NULL, 1);
	done=Continue?FALSE:TRUE;
	GetAttr(WINDOW_SigMask, ConnectWin_Object, &signal);

	if (!SilentMode) {
	    while (!done) {
		/* Do not Wait() the main window: it is LockWindow'd and
		 * listbrowser IDCMP here Enforcer-crashes. */
		wmask=Wait(signal|AG_Signal);
		if (wmask&AG_Signal)
		  HandleAmigaGuide();
		if (wmask&signal)
		  done=HandleConnectIDCMP();
    }
	}
	CloseConnectWindow();
    }
    if (retcode==CONN_OK && CurrentState.ADTMode && MainPrefs.mp_ShowMOTD) {
	if (MOTDDate>MainPrefs.mp_LastAMOTD) {
	    struct List flist;
	    struct Node *node;
	    struct dirlist file;

	    NewList(&flist);
	    memset(&file, 0, sizeof (file));
	    file.name="info/adt/aminet-motd";
	    file.size=0;
	    file.mode=S_IFREG;
	    if (node=AllocListBrowserNode(1,
					  LBNA_Selected, TRUE,
					  LBNA_Column, 0,
					  LBNCA_Text, file.name,
					  TAG_DONE)) {
		node->ln_Name=(void *)&file;
		AddTail(&flist, node);
		if (DownloadFile(&flist, "T:", ASCII, 0)==TRANS_OK) {
		    ViewFile("T:aminet-motd");
		    MainPrefs.mp_LastAMOTD=MOTDDate;
		    ConfigChanged=TRUE;
    }
		FreeListBrowserNode(node);
    }
	}
    }
    if (MainWindow && MainWindow->UserPort) {
	struct IntuiMessage *im;
	while ((im = (struct IntuiMessage *)GetMsg(MainWindow->UserPort)))
	    ReplyMsg((struct Message *)im);
    }
    UnlockWindow(MainWin_Object);
    UpdateMainButtons(connected?MB_NONESELECTED:MB_DISCONNECTED);
    return retcode;
    }

ULONG HandleConnectIDCMP()
{
    ULONG result,done=FALSE;
    UWORD code=NULL;

    while ((result=RA_HandleInput(ConnectWin_Object, &code))!=WMHI_LASTMSG) {
	switch (result & WMHI_CLASSMASK) {
	  case WMHI_CLOSEWINDOW:
	    done=TRUE;
	    break;
	  case WMHI_GADGETUP:
	    done=TRUE;
	    break;
	  case WMHI_RAWKEY:
	    if (code==95)
	      SendAGMessage(AG_CONNECTWIN);
	    break;
    }
    }
    return done;
    }

struct Window *OpenConnectWindow()
{
    struct LayoutLimits limits;

    if (ConnectWindow)
      return ConnectWindow;

    ConnectLayout=LayoutObject,
                     GA_DrawInfo, DrawInfo,
                     GA_TextAttr, AmiFTPAttrF,
                     LAYOUT_DeferLayout, TRUE,
                     LAYOUT_SpaceOuter, TRUE,
                     LAYOUT_Orientation, LAYOUT_ORIENT_VERT,
                     LAYOUT_HorizAlignment, LALIGN_CENTRE,

                     StartMember, CG_List[CG_Host]=ButtonObject,
                       GA_ID, CG_Host,
                       GA_RelVerify, TRUE,
                       GA_ReadOnly, TRUE,
                       GA_Text, " ",
                       BUTTON_Justification, BCJ_LEFT,
                       StringEnd,
                       CHILD_MinWidth, PropFont->tf_XSize*30,
                       Label(GetAmiFTPString(CW_Site)),

                     StartMember, CG_List[CG_Status]=ButtonObject,
                       GA_ID, CG_Status,
                       GA_RelVerify, TRUE,
                       GA_ReadOnly, TRUE,
                       GA_Text, " ",
                       BUTTON_Justification, BCJ_LEFT,
                       StringEnd,
                       CHILD_MinWidth, PropFont->tf_XSize*30,
                       Label(GetAmiFTPString(CW_Status)),

                     StartMember, CG_List[CG_Abort]=ButtonObject,
                       GA_ID, CG_Abort,
                       GA_RelVerify, TRUE,
                       GA_Text, GetAmiFTPString(CW_Abort),
                       ButtonEnd,
                       CHILD_WeightedWidth, 0,
                       CHILD_NominalSize, TRUE,
                   LayoutEnd;

    if (!ConnectLayout)
      return NULL;

    LayoutLimits((struct Gadget *)ConnectLayout, &limits, PropFont,Screen);

    limits.MinWidth+=Screen->WBorLeft+Screen->WBorRight;
    limits.MinHeight+=Screen->WBorTop+Screen->WBorBottom;
    
    ConnectWin_Object = WindowObject,
                          WA_Title, GetAmiFTPString(CW_WinTitle),
                          WA_PubScreen, Screen,
                          WA_DepthGadget, TRUE,
                          WA_DragBar, TRUE,
                          WA_CloseGadget, TRUE,
                          WA_Activate, TRUE,
                          WA_SmartRefresh, TRUE,
                          WA_Top, MainWindow->TopEdge+(MainWindow->Height-limits.MinHeight)/2,
                          WA_Left, MainWindow->LeftEdge+(MainWindow->Width-limits.MinWidth)/2,
                          WINDOW_ParentGroup, ConnectLayout,
                          WA_IDCMP, IDCMP_RAWKEY,
                        EndWindow;

    if (!ConnectWin_Object)
      return NULL;

    if (ConnectWindow=RA_OpenWindow(ConnectWin_Object)) {
	return ConnectWindow;
    }
    DisposeObject(ConnectLayout);
    ConnectLayout=NULL;

    return NULL;
    }

void CloseConnectWindow(void)
{
    if (ConnectWin_Object) {
	DisposeObject(ConnectWin_Object);
	ConnectWindow=NULL;
	ConnectWin_Object=NULL;
	ConnectLayout=NULL;
    }
}

void PrintConnectStatus(char *text)
{
    char *s=text;
    
    if (CurrentState.Iconified)
      return;
    while(*s++)
      if (*s=='\n'||*s=='\r')
	*s=' ';
    
    if (ConnectWindow) {
	if (SetGadgetAttrs(CG_List[CG_Status], ConnectWindow, NULL,
			   GA_Text, text,
			   TAG_END))
	  RefreshGList(CG_List[CG_Status], ConnectWindow, NULL, 1);
    }
    else if (!SilentMode)
      ShowErrorReq(text);
    }
